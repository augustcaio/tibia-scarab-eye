#include "FileAlertSound.h"
#include <QApplication>
#include <QFile>
#include <QUrl>

FileAlertSound::FileAlertSound(QStringList folders) : folders_(std::move(folders)) {}

QString FileAlertSound::find(const QString &fileName) const {
    for (const QString &folder : folders_) {
        const QString path = folder + "/" + fileName;
        if (QFile::exists(path)) return path;
    }
    return {};
}

void FileAlertSound::preload() {
    QStringList names{CombinedSoundFile, SpellReadySoundFile};
    for (PlasmaItem item : PlasmaInfo::All)
        for (AlertKind kind : {AlertKind::Equipped, AlertKind::Warning, AlertKind::Removed}) names << alertSoundFileName(item, kind);
    for (const QString &name : names) {
        const QString path = find(name);
        if (path.isEmpty() || effects_.contains(path)) continue;
        auto effect = std::make_shared<QSoundEffect>();
        effect->setSource(QUrl::fromLocalFile(path));
        effects_.insert(path, effect);
    }
}

void FileAlertSound::playFile(const QString &fileName) {
    const QString path = find(fileName);
    if (path.isEmpty()) { QApplication::beep(); return; }
    auto &slot = effects_[path];
    if (!slot) { slot = std::make_shared<QSoundEffect>(); slot->setSource(QUrl::fromLocalFile(path)); }
    // Parar o anterior (se ainda tocava) e melhor que sobrepor dois alertas.
    if (current_ && current_ != slot.get()) current_->stop();
    current_ = slot.get();
    slot->play();
}

void FileAlertSound::play(PlasmaItem item, AlertKind kind) { playFile(alertSoundFileName(item, kind)); }
void FileAlertSound::playCombinedWarning() { playFile(CombinedSoundFile); }
