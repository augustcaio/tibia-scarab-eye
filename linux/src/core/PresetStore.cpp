#include "PresetStore.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

namespace {

constexpr qint64 MaxFileBytes = 5 * 1024 * 1024;
constexpr qint64 MaxLayoutBytes = 1024 * 1024;

QString newId() { return QUuid::createUuid().toString(QUuid::Id128); }

QString clean(QString name) {
    name = name.trimmed();
    if (name.isEmpty()) name = "Preset";
    if (name.size() > 80) name = name.left(80).trimmed();
    return name;
}

QString normalizedCharacter(const QString &c) { return c.trimmed(); }

QJsonValue characterJson(const QString &c) { return c.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(c); }

QJsonObject presetJson(const Preset &p) {
    QJsonArray regions;
    for (const RegionSpec &r : p.regions) regions.append(r.toJson());
    return QJsonObject{{"Id", p.id}, {"Name", p.name}, {"Character", characterJson(p.character)}, {"Regions", regions}};
}

// Le e valida uma lista de areas do disco ou de fora; nullopt se alguma for invalida ou houver areas demais.
std::optional<QList<RegionSpec>> readRegions(const QJsonValue &v, int maxRegions) {
    QList<RegionSpec> out;
    if (v.isNull() || v.isUndefined()) return out;
    if (!v.isArray()) return std::nullopt;
    const QJsonArray arr = v.toArray();
    if (arr.size() > maxRegions) return std::nullopt;
    for (const QJsonValue &item : arr) {
        auto spec = item.isObject() ? RegionSpec::fromJson(item.toObject()) : std::nullopt;
        if (!spec) return std::nullopt;
        out.append(*spec);
    }
    return out;
}

bool writeJson(const QString &file, const QJsonObject &root, QString *error) {
    QDir().mkpath(QFileInfo(file).absolutePath());
    QSaveFile f(file); // escrita atomica: grava ao lado e troca
    if (!f.open(QIODevice::WriteOnly)) { if (error) *error = f.errorString(); return false; }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    if (!f.commit()) { if (error) *error = f.errorString(); return false; }
    return true;
}

void fail(QString *error, const QString &msg) { if (error) *error = msg; }

} // namespace

QString PresetStore::defaultPath() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/presets.json";
}

PresetStore PresetStore::open(const QString &path) {
    PresetStore store(path);
    if (!QFile::exists(path)) return store;
    QFile f(path);
    bool ok = false;
    if (f.size() <= MaxFileBytes && f.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        const QJsonObject root = doc.object();
        const QJsonValue list = root["Presets"];
        if (doc.isObject() && root["Version"].toInt() == 1 && list.isArray() && list.toArray().size() <= MaxPresets) {
            PresetStore loaded(path);
            ok = true;
            for (const QJsonValue &pv : list.toArray()) {
                if (!pv.isObject()) { ok = false; break; }
                const QJsonObject po = pv.toObject();
                auto regions = readRegions(po["Regions"], MaxRegionsPerPreset);
                if (!regions) { ok = false; break; }
                auto p = std::make_unique<Preset>();
                p->id = po["Id"].toString();
                if (p->id.isEmpty()) p->id = newId();
                p->name = clean(po["Name"].toString());
                p->character = normalizedCharacter(po["Character"].toString());
                p->regions = *regions;
                loaded.presets_.push_back(std::move(p));
            }
            if (ok)
                for (const QJsonValue &lv : root["LastUsed"].toArray()) {
                    const QJsonObject lo = lv.toObject();
                    if (lo["PresetId"].isString()) loaded.lastUsed_.append({lo["Character"].toString(), lo["PresetId"].toString()});
                }
            if (ok) return loaded;
        }
    }
    f.close();
    QFile::remove(path + ".corrompido");
    QFile::copy(path, path + ".corrompido");
    return store;
}

bool PresetStore::save(QString *error) const {
    QJsonArray list, last;
    for (const auto &p : presets_) list.append(presetJson(*p));
    for (const LastUsed &l : lastUsed_) last.append(QJsonObject{{"Character", l.character}, {"PresetId", l.presetId}});
    return writeJson(path_, QJsonObject{{"Version", 1}, {"Presets", list}, {"LastUsed", last}}, error);
}

Preset *PresetStore::find(const QString &id) const {
    for (const auto &p : presets_) if (p->id == id) return p.get();
    return nullptr;
}

RegionSpec PresetStore::fresh(RegionSpec region) {
    region.obsId.clear();
    region.obsTitle.clear();
    return region;
}

QString PresetStore::safeFileName(QString name) {
    for (QChar &c : name) if (QString("/\\:*?\"<>|").contains(c) || c.unicode() < 32) c = '_';
    name = name.trimmed();
    return name.isEmpty() ? QString("preset") : name;
}

Preset *PresetStore::duplicate(const Preset &source, QString *error) {
    QList<RegionSpec> copies;
    for (const RegionSpec &r : source.regions) copies.append(fresh(r));
    return add(source.name + QString::fromUtf8(" cópia"), source.character, copies, error);
}

Preset *PresetStore::add(const QString &name, const QString &character, const QList<RegionSpec> &regions, QString *error) {
    if (int(presets_.size()) >= MaxPresets) { fail(error, QString("O limite é de %1 presets.").arg(MaxPresets)); return nullptr; }
    auto p = std::make_unique<Preset>();
    p->id = newId();
    p->character = normalizedCharacter(character);
    p->name = uniqueName(name, p->character, nullptr);
    p->regions = regions;
    presets_.push_back(std::move(p));
    return presets_.back().get();
}

void PresetStore::rename(Preset *preset, const QString &name, const QString &character) {
    const QString who = normalizedCharacter(character);
    preset->name = uniqueName(name, who, preset);
    preset->character = who;
}

void PresetStore::remove(Preset *preset) {
    const QString id = preset->id;
    for (auto it = presets_.begin(); it != presets_.end(); ++it)
        if (it->get() == preset) { presets_.erase(it); break; }
    lastUsed_.removeIf([&](const LastUsed &l) { return l.presetId == id; });
}

QString PresetStore::uniqueName(const QString &wanted, const QString &character, const Preset *except) const {
    const QString name = clean(wanted);
    QString candidate = name;
    for (int n = 2; taken(candidate, character, except); n++) candidate = QString("%1 (%2)").arg(name).arg(n);
    return candidate;
}

bool PresetStore::taken(const QString &name, const QString &character, const Preset *except) const {
    for (const auto &p : presets_)
        if (p.get() != except && p->character.compare(character, Qt::CaseInsensitive) == 0 && p->name.compare(name, Qt::CaseInsensitive) == 0) return true;
    return false;
}

void PresetStore::setLastUsed(const QString &character, const QString &presetId) {
    for (LastUsed &l : lastUsed_)
        if (l.character.compare(character, Qt::CaseInsensitive) == 0) { l.presetId = presetId; return; }
    lastUsed_.append({character, presetId});
}

QString PresetStore::lastUsedFor(const QString &character) const {
    for (const LastUsed &l : lastUsed_) if (l.character.compare(character, Qt::CaseInsensitive) == 0) return l.presetId;
    return {};
}

Preset *PresetStore::pick(const QString &character) const {
    if (Preset *last = find(lastUsedFor(character)); last && last->appliesTo(character)) return last;
    for (const auto &p : presets_) if (!p->isGlobal() && p->appliesTo(character)) return p.get();
    for (const auto &p : presets_) if (p->isGlobal()) return p.get();
    return nullptr;
}

bool PresetStore::exportTo(const QString &file, const QList<const Preset *> &presets, QString *error) const {
    QJsonArray list;
    for (const Preset *p : presets) list.append(presetJson(*p));
    return writeJson(file, QJsonObject{{"Version", 1}, {"Presets", list}, {"LastUsed", QJsonArray()}}, error);
}

std::optional<int> PresetStore::importFrom(const QString &file, QString *error) {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) { fail(error, f.errorString()); return std::nullopt; }
    if (f.size() > MaxFileBytes) { fail(error, "Este arquivo é grande demais para ser de presets."); return std::nullopt; }
    const QByteArray bytes = f.readAll();
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isObject()) { fail(error, "Este arquivo não é de presets nem de layout do Tibia Scarab Eye."); return std::nullopt; }
    const QJsonObject root = doc.object();

    struct Incoming { QString name, character; QList<RegionSpec> regions; };
    QList<Incoming> incoming;
    if (root.contains("Presets")) {
        if (root["Version"].toInt() != 1 || !root["Presets"].isArray()) { fail(error, "Formato de presets não suportado."); return std::nullopt; }
        const QJsonArray arr = root["Presets"].toArray();
        if (arr.size() > MaxPresets) { fail(error, "Presets demais no arquivo."); return std::nullopt; }
        for (const QJsonValue &pv : arr) {
            auto regions = pv.isObject() ? readRegions(pv.toObject()["Regions"], MaxRegionsPerPreset) : std::nullopt;
            if (!regions) { fail(error, "O arquivo contém uma área inválida."); return std::nullopt; }
            incoming.append({clean(pv.toObject()["Name"].toString()), normalizedCharacter(pv.toObject()["Character"].toString()), *regions});
        }
    } else {
        // Sem "Presets": layout salvo pelas versoes antigas, que vira um preset com o nome do arquivo.
        if (f.size() > MaxLayoutBytes) { fail(error, "Este arquivo é grande demais para ser um layout."); return std::nullopt; }
        auto regions = root["Version"].toInt() == 1 ? readRegions(root["Regions"], MaxRegionsPerPreset) : std::nullopt;
        if (!regions) { fail(error, "Formato de layout não suportado."); return std::nullopt; }
        incoming.append({QFileInfo(file).completeBaseName(), QString(), *regions});
    }
    if (int(presets_.size()) + incoming.size() > MaxPresets) {
        fail(error, QString("Importar %1 presets passaria do limite de %2.").arg(incoming.size()).arg(MaxPresets));
        return std::nullopt;
    }
    for (const Incoming &in : incoming) {
        QList<RegionSpec> regions;
        for (const RegionSpec &r : in.regions) regions.append(fresh(r));
        add(in.name, in.character, regions);
    }
    if (!save(error)) return std::nullopt;
    return incoming.size();
}
