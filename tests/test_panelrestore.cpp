#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

#include "panelrestore.h"

class TestPanelRestore : public QObject
{
    Q_OBJECT

    static void writeFile(const QString &path, const QByteArray &contents)
    {
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(contents), contents.size());
    }

    static void checkFile(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), contents);
    }

private slots:
    void validateArchive_data()
    {
        QTest::addColumn<QByteArray>("xml");
        QTest::addColumn<bool>("panelDirectory");
        QTest::addColumn<bool>("valid");
        const QByteArray complete(R"(<channel name="xfce4-panel"><property/></channel>)");
        QTest::newRow("panel") << complete << true << true;
        // Newer xfconf releases write an XML 1.1 declaration.
        const QByteArray xml11("<?xml version=\"1.1\" encoding=\"UTF-8\"?>\n\n");
        QTest::newRow("XML 1.1") << xml11 + complete << true << true;
        QTest::newRow("XML 1.1 truncated") << xml11 + R"(<channel name="xfce4-panel"><property/>)" << true << false;
        QTest::newRow("panel is a file") << complete << false << false;
        QTest::newRow("wrong channel") << QByteArray(R"(<channel name="xfwm4"/>)") << true << false;
        QTest::newRow("truncated") << QByteArray(R"(<channel name="xfce4-panel"><property/>)") << true << false;
    }

    void validateArchive()
    {
        QFETCH(QByteArray, xml);
        QFETCH(bool, panelDirectory);
        QFETCH(bool, valid);
        QTemporaryDir source;
        QTemporaryDir stage;
        QVERIFY(source.isValid() && stage.isValid());
        const QString archive = source.filePath("backup with spaces.tar.xz");
        writeFile(source.filePath(panelDirectory ? "panel/plugin.rc" : "panel"), "settings");
        writeFile(source.filePath(PanelRestore::panelXml), xml);
        QCOMPARE(QProcess::execute("tar", {"-cJf", archive, "-C", source.path(), "panel", PanelRestore::panelXml}), 0);
        QCOMPARE(PanelRestore::stagePanel(archive, QDir(stage.path())), valid);
        if (valid) {
            checkFile(stage.filePath("panel/plugin.rc"), "settings");
            checkFile(stage.filePath(PanelRestore::panelXml), xml);
        }
    }

    void failedXmlReplacementRollsBackBothMoves()
    {
        QTemporaryDir config;
        QVERIFY(config.isValid());
        QTemporaryDir stage(config.filePath(".panel-XXXXXX"));
        QVERIFY(stage.isValid());
        const QString liveXml = config.filePath(PanelRestore::panelXml);
        writeFile(config.filePath("panel/plugin.rc"), "original plugin");
        writeFile(liveXml, "original channel");
        writeFile(stage.filePath("panel/new.rc"), "new plugin");

        // A missing staged XML file fails only after the new panel has moved into place.
        QVERIFY(!PanelRestore::installPanel(QDir(config.path()), stage));
        checkFile(config.filePath("panel/plugin.rc"), "original plugin");
        checkFile(liveXml, "original channel");
        QVERIFY(!QFileInfo::exists(config.filePath("panel/new.rc")));
        checkFile(stage.filePath("panel/new.rc"), "new plugin");

        writeFile(stage.filePath(PanelRestore::panelXml), "new channel");
        QVERIFY(PanelRestore::installPanel(QDir(config.path()), stage));
        checkFile(config.filePath("panel/new.rc"), "new plugin");
        checkFile(liveXml, "new channel");
        QVERIFY(!QFileInfo::exists(config.filePath("panel/plugin.rc")));
    }
};

QTEST_GUILESS_MAIN(TestPanelRestore)
#include "test_panelrestore.moc"
