#pragma once

#include <QString>

class QDir;
class QTemporaryDir;

namespace PanelRestore {
inline const QString panelXml = QStringLiteral("xfconf/xfce-perchannel-xml/xfce4-panel.xml");

bool stagePanel(const QString &archive, const QDir &stage);
bool installPanel(const QDir &config, QTemporaryDir &stage);
} // namespace PanelRestore
