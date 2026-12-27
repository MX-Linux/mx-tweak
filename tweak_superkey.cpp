#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QStandardPaths>
#include "ui_tweak.h"
#include "cmd.h"
#include "tweak_superkey.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
QString commandFromFile(const QString &path)
{
    if (path.isEmpty()) {
        return {};
    }
    QString program = path;
    QString arguments;
    if (path.endsWith(".desktop"_L1)) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return {};
        }
        // Ignore separate [Desktop Action ...] commands.
        static const QRegularExpression exec(uR"cmd(^Exec\s*=\s*(?:"([^"]+)"|([^\s"]+))(\s+.*)?$)cmd"_s);
        bool inEntry = false;
        program.clear();
        while (!file.atEnd()) {
            const QString line = QString::fromUtf8(file.readLine()).trimmed();
            if (line.startsWith(u'[')) {
                inEntry = line == "[Desktop Entry]"_L1;
            } else if (inEntry) {
                const auto match = exec.match(line);
                if (match.hasMatch()) {
                    program = match.captured(1) + match.captured(2);
                    arguments = match.captured(3);
                    break;
                }
            }
        }
        // A keyboard shortcut has no files or URLs to substitute for field codes.
        arguments.remove(QRegularExpression(uR"(\s+%[fFuUickdDnNvm](?=\s|$))"_s));
        arguments.replace("%%"_L1, "%"_L1);
    }
    const QString executable = QStandardPaths::findExecutable(program);
    if (executable.isEmpty()) {
        return {};
    }
    const QString name = executable.contains(u' ') ? u'"' + executable + u'"' : executable;
    return name + arguments;
}

QString configPath()
{
    return QDir::homePath() + "/.config/xfce-superkey/xfce-superkey.conf"_L1;
}

qsizetype commandLine(const QList<QByteArray> &lines)
{
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QByteArray line = lines.at(i).trimmed();
        if (!line.isEmpty() && !line.startsWith('#')) {
            return i;
        }
    }
    return -1;
}

bool saveCommand(const QString &path, const QString &command)
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        return false;
    }
    QFile file(QFile::exists(path) ? path : u"/usr/share/xfce-superkey/xfce-superkey.conf"_s);
    QByteArray data;
    if (file.exists()) {
        if (!file.open(QIODevice::ReadOnly)) {
            return false;
        }
        data = file.readAll();
        if (file.error() != QFileDevice::NoError) {
            return false;
        }
    }
    // Preserve quotes and arguments literally, including characters special to sed.
    auto lines = data.split('\n');
    const qsizetype index = commandLine(lines);
    if (index >= 0) {
        lines[index] = command.toUtf8();
        data = lines.join('\n');
    } else {
        if (!data.isEmpty() && !data.endsWith('\n')) {
            data.append('\n');
        }
        data.append(command.toUtf8()).append('\n');
    }
    QSaveFile out(path);
    return out.open(QIODevice::WriteOnly) && out.write(data) == data.size() && out.commit();
}
} // namespace

TweakSuperKey::TweakSuperKey(Ui::Tweak *ui, bool verbose, QObject *parent) noexcept
    : QObject{parent}, ui{ui}, verbose{verbose}
{
    setup();
    connect(ui->textSuperKeyCommand, &QLineEdit::textChanged,
        this, &TweakSuperKey::textSuperKeyCommand_textChanged);
    connect(ui->pushSuperKeyBrowseAppFile, &QToolButton::clicked,
        this, &TweakSuperKey::pushSuperKeyBrowseAppFile_clicked);
    connect(ui->pushSuperKeyApply, &QPushButton::clicked,
        this, &TweakSuperKey::pushSuperKeyApply_clicked);
}

void TweakSuperKey::setup() noexcept
{
    ui->pushSuperKeyApply->setEnabled(false);
    QFile file(configPath());
    if (file.open(QIODevice::ReadOnly)) {
        const auto lines = file.readAll().split('\n');
        const qsizetype index = commandLine(lines);
        const QSignalBlocker blocker(ui->textSuperKeyCommand);
        ui->textSuperKeyCommand->setText(index < 0 ? QString() : QString::fromUtf8(lines.at(index)).trimmed());
    }
}

bool TweakSuperKey::checkSuperKey() noexcept
{
    return QFile::exists(u"/usr/bin/xfce-superkey-launcher"_s);
}

void TweakSuperKey::textSuperKeyCommand_textChanged(const QString &) noexcept
{
    ui->pushSuperKeyApply->setEnabled(true);
}

void TweakSuperKey::pushSuperKeyBrowseAppFile_clicked() noexcept
{
    const QString &command = QFileDialog::getOpenFileName(ui->tabWidget, tr("Select application to run",
            "will show in file dialog when selection an application to run"), u"/usr/bin"_s);

    const QString cmd = commandFromFile(command);
    if (cmd.isEmpty()) {
        return;
    }
    if (verbose) {
        qDebug() << "custom command is " << cmd;
    }
    ui->textSuperKeyCommand->setText(cmd);
}

void TweakSuperKey::pushSuperKeyApply_clicked() noexcept
{
    const QString path = configPath();
    if (!saveCommand(path, ui->textSuperKeyCommand->text())) {
        QMessageBox::warning(ui->tabWidget, tr("Error"), tr("Could not save %1.").arg(path));
        return;
    }
    // restart xfce-superkey
    runCmd(u"pkill xfce-superkey"_s);
    runCmd(u"xfce-superkey-launcher"_s);
    setup();
}
