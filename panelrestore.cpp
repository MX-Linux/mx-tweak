#include "panelrestore.h"

#include <utility>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryDir>
#include <QXmlStreamReader>

using namespace Qt::Literals::StringLiterals;

namespace PanelRestore {

bool stagePanel(const QString &archive, const QDir &stage)
{
    if (QProcess::execute(u"tar"_s, {u"--extract"_s, u"--xz"_s, u"--file"_s, archive,
                                    u"--directory"_s, stage.path(), u"panel"_s, panelXml}) != 0) {
        return false;
    }
    const QFileInfo panel(stage.filePath(u"panel"_s));
    QFile file(stage.filePath(panelXml));
    const QFileInfo xml(file);
    if (!panel.isDir() || panel.isSymLink() || !xml.isFile() || xml.isSymLink()
        || !file.open(QIODevice::ReadOnly)) {
        return false;
    }
    // Newer xfconf releases declare XML 1.1, which QXmlStreamReader rejects outright.
    // Validate an in-memory copy declared as 1.0; the staged file is left untouched.
    QByteArray contents = file.readAll();
    if (contents.startsWith("<?xml")) {
        const qsizetype end = contents.indexOf("?>");
        const qsizetype version = contents.indexOf("1.1");
        if (version >= 0 && version < end) {
            contents.replace(version, 3, "1.0");
        }
    }
    QXmlStreamReader reader(contents);
    if (!reader.readNextStartElement() || reader.name() != "channel"_L1
        || reader.attributes().value(u"name"_s) != "xfce4-panel"_L1) {
        return false;
    }
    while (!reader.atEnd()) {
        reader.readNext();
    }
    return !reader.hasError();
}

bool installPanel(const QDir &config, QTemporaryDir &stage)
{
    // Undo successful moves in reverse order if either replacement fails.
    QList<QPair<QString, QString>> moves;
    auto move = [&](const QString &from, const QString &to) {
        if (!QDir().rename(from, to)) {
            return false;
        }
        moves.prepend({to, from});
        return true;
    };
    for (const QString &name : {u"panel"_s, panelXml}) {
        const QString live = config.filePath(name);
        const QFileInfo old(live);
        if (((old.exists() || old.isSymLink()) && !move(live, stage.filePath("old-"_L1 + old.fileName())))
            || !move(stage.filePath(name), live)) {
            for (const auto &[from, to] : std::as_const(moves)) {
                if (!QDir().rename(from, to)) {
                    stage.setAutoRemove(false);
                    qWarning() << "Panel recovery files retained in" << stage.path();
                }
            }
            return false;
        }
    }
    return true;
}

} // namespace PanelRestore
