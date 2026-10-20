#pragma once
#include "Preset.h"
#include <QList>
#include <QString>
#include <memory>
#include <optional>
#include <vector>

// Porte de PresetStore.cs. Mesmo formato JSON do app Windows (presets.json, exportacao e layouts antigos).
// Os ponteiros de Preset devolvidos valem enquanto o preset estiver na loja.
class PresetStore {
public:
    static constexpr int MaxPresets = 200;
    static constexpr int MaxRegionsPerPreset = 30;

    // Arquivo ausente: comeca vazio. Corrompido: guarda uma copia "<arquivo>.corrompido" e comeca vazio.
    static PresetStore open(const QString &path);
    static QString defaultPath();

    bool save(QString *error = nullptr) const;

    const std::vector<std::unique_ptr<Preset>> &presets() const { return presets_; }
    Preset *find(const QString &id) const;
    // Copia de uma area com identidade nova (id e titulo do OBS), para duplicar ou importar sem dividir posicoes do OBS.
    static RegionSpec fresh(RegionSpec region);
    // Nome de arquivo seguro para exportar (troca / \\ : * ? " < > | por _).
    static QString safeFileName(QString name);
    // Copia do preset com identidade nova nas areas, no mesmo escopo (personagem ou todos); nullptr no limite.
    Preset *duplicate(const Preset &source, QString *error = nullptr);

    // nullptr se o limite de presets foi atingido (error recebe o motivo).
    Preset *add(const QString &name, const QString &character, const QList<RegionSpec> &regions, QString *error = nullptr);
    void rename(Preset *preset, const QString &name, const QString &character);
    void remove(Preset *preset);
    QString uniqueName(const QString &wanted, const QString &character, const Preset *except) const;

    void setLastUsed(const QString &character, const QString &presetId);
    // O ultimo que o personagem usou; senao o primeiro so dele; senao o primeiro global; senao nullptr.
    Preset *pick(const QString &character) const;

    bool exportTo(const QString &file, const QList<const Preset *> &presets, QString *error = nullptr) const;
    // Quantos presets entraram, ou nullopt com o motivo em error (a loja nao muda). Importar ja salva.
    std::optional<int> importFrom(const QString &file, QString *error = nullptr);

private:
    struct LastUsed { QString character, presetId; };
    PresetStore(QString path) : path_(std::move(path)) {}
    bool taken(const QString &name, const QString &character, const Preset *except) const;
    QString lastUsedFor(const QString &character) const;

    QString path_;
    std::vector<std::unique_ptr<Preset>> presets_;
    QList<LastUsed> lastUsed_;
};
