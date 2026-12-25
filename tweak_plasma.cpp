#include <QDir>
#include <QThread>
#include <QEventLoop>
#include "ui_tweak.h"
#include "cmd.h"
#include "tweak_plasma.h"

using namespace Qt::Literals::StringLiterals;

namespace PanelIndex { // location combo index - 0=bottom, 1=left, 2=top, 3=right
enum PanelIndex {Bottom, Left, Top, Right};
}
namespace PanelLocation { // location plasma settings - 4=bottom, 3 top, 5 left, 6 right
enum {Top = 3, Bottom, Left, Right};
}

TweakPlasma::TweakPlasma(Ui::Tweak *ui, bool verbose, QObject *parent) noexcept
    : QObject{parent}, ui{ui}, verbose{verbose}
{
    connect(ui->pushApplyPlasma, &QPushButton::clicked, this, &TweakPlasma::pushApplyPlasma_clicked);
    setup();
}

void TweakPlasma::setup() noexcept
{
    QString home_path = QDir::homePath();
    // get panel ID
    panelID = runCmd(u"grep --max-count 1 -B 8 panel $HOME/.config/plasma-org.kde.plasma.desktop-appletsrc |grep Containment"_s).output;
    QString panellocation = readPlasmaPanelConfig(u"location"_s);

    switch(panellocation.toInt()) {
    case PanelLocation::Top:
        ui->comboPlasmaPanelLocation->setCurrentIndex(PanelIndex::Top);
        break;
    case PanelLocation::Bottom:
        ui->comboPlasmaPanelLocation->setCurrentIndex(PanelIndex::Bottom);
        break;
    case PanelLocation::Left:
        ui->comboPlasmaPanelLocation->setCurrentIndex(PanelIndex::Left);
        break;
    case PanelLocation::Right:
        ui->comboPlasmaPanelLocation->setCurrentIndex(PanelIndex::Right);
        break;
    default: ui->comboPlasmaPanelLocation->setCurrentIndex(PanelIndex::Bottom);
    }

    // setup plasma-discover autostart
    if (QFile::exists(u"/usr/lib/x86_64-linux-gnu/libexec/DiscoverNotifier"_s)){
        QString plasmadiscoverautostart = home_path + "/.config/autostart/org.kde.discover.notifier.desktop"_L1;
        if (runCmd("grep Hidden=true "_L1 + plasmadiscoverautostart).exitCode == 0){
            ui->checkPlasmaDiscoverUpdater->setChecked(false);
        } else {
            ui->checkPlasmaDiscoverUpdater->setChecked(true);
        }
    } else {
        ui->checkPlasmaDiscoverUpdater->hide();
    }

    // setup singleclick
    QString singleclick = runCmd(u"kreadconfig6 --group KDE --key SingleClick"_s).output;
    ui->checkPlasmaSingleClick->setChecked(singleclick != "false");

    // get taskmanager ID and setup showOnlyCurrentDesktop
    taskManagerID = runCmd(u"grep --max-count 1 -B 2 taskmanager $HOME/.config/plasma-org.kde.plasma.desktop-appletsrc |grep Containment"_s).output;
    QString showOnlyCurrentDesktop = readTaskmanagerConfig(u"showOnlyCurrentDesktop"_s);
    if (showOnlyCurrentDesktop == "true"_L1) {
        ui->checkPlasmaShowAllWorkspaces->setChecked(false);
    } else {
        ui->checkPlasmaShowAllWorkspaces->setChecked(true);
    }

    ui->pushApplyPlasma->setDisabled(true);

    ui->checkPlasmaResetDock->setChecked(false);

    connect(ui->pushApplyPlasma, &QPushButton::clicked, this, &TweakPlasma::pushApplyPlasma_clicked);
    connect(ui->comboPlasmaPanelLocation, &QComboBox::currentIndexChanged, this, &TweakPlasma::comboPlasmaPanelLocation_currentIndexChanged);
    connect(ui->checkPlasmaSingleClick, &QCheckBox::clicked, this, &TweakPlasma::checkPlasmaSingleClick_clicked);
    connect(ui->checkPlasmaShowAllWorkspaces, &QCheckBox::clicked, this, &TweakPlasma::checkPlasmaShowAllWorkspaces_clicked);
    connect(ui->checkPlasmaResetDock, &QCheckBox::clicked, this, &TweakPlasma::checkPlasmaResetDock_clicked);
    connect(ui->checkPlasmaDiscoverUpdater, &QCheckBox::clicked, this, &TweakPlasma::checkPlasmaDiscoverUpdater_clicked);
}

bool TweakPlasma::checkPlasma() const noexcept
{
    QString test = runCmd(u"pgrep plasma"_s).output;
    if (verbose) qDebug() << test;
    return (!test.isEmpty());
}

QString TweakPlasma::readTaskmanagerConfig(const QString &key) const noexcept
{
    const QString &panID = taskManagerID.section('[',2,2).section(']',0,0);
    const QString &applet = taskManagerID.section('[',6,6).section(']',0,0);
    if (verbose) {
        qDebug() << "plasma taskmanager ID is " << panID;
        qDebug() << "plasma taskmanger Applet ID is " << applet;
    }
    // read key
    QString value = runCmd("kreadconfig6 --file plasma-org.kde.plasma.desktop-appletsrc --group Containments --group "_L1 + panID + " --group Applets --group "_L1 + applet + " --key "_L1 + key).output;
    if (value.isEmpty()) {
        value = u"false"_s;
    }
    if (verbose) qDebug() << "key is " << value;
    return value;
}

QString TweakPlasma::readPlasmaPanelConfig(const QString &key) const noexcept
{
    const QString &panID = panelID.section('[',2,2).section(']',0,0);
    if (verbose) qDebug() << "plasma panel ID" << panID;
    // read key
    QString value = runCmd("kreadconfig6 --file plasma-org.kde.plasma.desktop-appletsrc --group Containments --group "_L1 + panID + " --key "_L1 + key).output;
    if (verbose) qDebug() << "key is " << value;
    return value;
}

void TweakPlasma::writePlasmaPanelConfig(const QString &key, const QString &value) const noexcept
{
    const QString &panID = panelID.section('[',2,2).section(']',0,0);
    runCmd("kwriteconfig6 --file plasma-org.kde.plasma.desktop-appletsrc --group Containments --group "_L1 + panID + " --key "_L1 + key + ' ' + value);
}

void TweakPlasma::writeTaskmanagerConfig(const QString &key, const QString &value) const noexcept
{
    const QString &panID = taskManagerID.section('[',2,2).section(']',0,0);
    const QString &applet = taskManagerID.section('[',6,6).section(']',0,0);
    runCmd("kwriteconfig6 --file plasma-org.kde.plasma.desktop-appletsrc --group Containments --group "_L1 + panID + " --group Applets --group "_L1 + applet + " --key "_L1 + key + ' ' + value);
}

void TweakPlasma::comboPlasmaPanelLocation_currentIndexChanged(int  /*index*/) noexcept
{
    ui->pushApplyPlasma->setEnabled(true);
    flags.placement = true;
}
void TweakPlasma::checkPlasmaDiscoverUpdater_clicked() noexcept
{
    ui->pushApplyPlasma->setEnabled(true);
    flags.autoStartDiscover = true;
}
void TweakPlasma::checkPlasmaSingleClick_clicked() noexcept
{
    ui->pushApplyPlasma->setEnabled(true);
    flags.singleClick = true;
}
void TweakPlasma::checkPlasmaShowAllWorkspaces_clicked() noexcept
{
    ui->pushApplyPlasma->setEnabled(true);
    flags.workspaces = true;
}
void TweakPlasma::checkPlasmaResetDock_clicked() noexcept
{
    ui->pushApplyPlasma->setEnabled(true);
}

void TweakPlasma::pushApplyPlasma_clicked() noexcept
{
    ui->tabWidget->setEnabled(false);
    ui->pushApplyPlasma->setEnabled(false);
    QString home_path = QDir::homePath();
    const bool reset = ui->checkPlasmaResetDock->isChecked();
    if (reset) {
        flags.placement = false;
        flags.singleClick = false;
        flags.workspaces = false;
        // reset plasma script Adrian
        runCmd(u"/usr/lib/mx-tweak/reset-kde-mx"_s);
    }
    if (flags.placement) {
        switch(ui->comboPlasmaPanelLocation->currentIndex()) {
        case PanelIndex::Bottom:
            writePlasmaPanelConfig(u"location"_s, QString::number(PanelLocation::Bottom));
            writePlasmaPanelConfig(u"formfactor"_s, u"2"_s);
            break;
        case PanelIndex::Left:
            writePlasmaPanelConfig(u"location"_s, QString::number(PanelLocation::Left));
            writePlasmaPanelConfig(u"formfactor"_s, u"3"_s);
            break;
        case PanelIndex::Top:
            writePlasmaPanelConfig(u"location"_s, QString::number(PanelLocation::Top));
            writePlasmaPanelConfig(u"formfactor"_s, u"2"_s);
            break;
        case PanelIndex::Right:
            writePlasmaPanelConfig(u"location"_s, QString::number(PanelLocation::Right));
            writePlasmaPanelConfig(u"formfactor"_s, u"3"_s);
            break;
        }
    }

    if (flags.singleClick) {
        QString value = ui->checkPlasmaSingleClick->isChecked() ? u"true"_s : u"false"_s;
        runCmd("kwriteconfig6 --group KDE --key SingleClick "_L1 + value);
        runCmd("pkexec /usr/lib/mx-tweak/mx-tweak-kde-edit.sh "_L1 + value);
    }

    if (flags.workspaces) {
        QString value = ui->checkPlasmaShowAllWorkspaces->isChecked() ? u"false"_s : u"true"_s;
        writeTaskmanagerConfig(u"showOnlyCurrentDesktop"_s, value);
    }

    // plasma-discover autostart
    if (flags.autoStartDiscover){
        QString plasmadiscoverautostart = home_path + "/.config/autostart/org.kde.discover.notifier.desktop"_L1;
        qDebug() << "discover autostart path is " << plasmadiscoverautostart;
        if (ui->checkPlasmaDiscoverUpdater->isChecked()){
            // delete any Hidden=true lines to make sure its processed by xdg autostart
            runCmd("sed -i /Hidden=true/d "_L1 + plasmadiscoverautostart);
        } else {
            // copy if it doesn't exist already
            if (!QFile(plasmadiscoverautostart).exists()){
                if (QFile::exists(u"/etc/xdg/autostart/org.kde.discover.notifier.desktop"_s)){
                    runCmd("cp /etc/xdg/autostart/org.kde.discover.notifier.desktop "_L1 + plasmadiscoverautostart);
                }
            }
            // remove any previous Hidden= attribute, then add Hidden=true to make it not autostart
            runCmd("sed -i /Hidden=*/d "_L1 + plasmadiscoverautostart);
            runCmd("echo Hidden=true >> "_L1 + plasmadiscoverautostart); // this also creates file if the /etc/xdg version is missing
        }
    }

    // time to reset kwin and plasmashell
    if (flags.workspaces || flags.singleClick || flags.placement || reset || flags.sysTrayIconSize) {
        // restart plasma, quit plasmashell, then restart it
        runCmd(u"sleep 1; kquitapp6 plasmashell; sleep 1;"_s);
        runSystem("kstart plasmashell");
    }

    setup();
    flags = {};
    ui->tabWidget->setEnabled(true);
}
