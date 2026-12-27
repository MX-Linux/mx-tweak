#pragma once

#include <QObject>

namespace Ui {
class Tweak;
}

class TweakDisplay : public QObject
{
    Q_OBJECT
public:
    TweakDisplay() = delete;
    TweakDisplay(Ui::Tweak *ui, bool verbose, QObject *parent = nullptr) noexcept;
    void setup() noexcept;

private:
    Ui::Tweak *ui;

    bool verbose;

    QString strGamma1;
    QString strGamma2;
    QString strGamma3;

    struct {
        bool brightness;
    } flags = {};

    void setMissingXfconfVariables(const QString &activeProfile, const QString &display, const QString &resolution) noexcept;
    void setupResolutions() noexcept;
    void setResolution() noexcept;
    void setupScale() noexcept;
    void setScale() noexcept;
    void setRefreshRate(const QString &display, const QString &resolution, const QString &activeProfile) const noexcept;
    void setupBacklight() noexcept;
    void setBacklight() noexcept;
    void setGTKScaling() noexcept;
    void setupBrightness() noexcept;
    void setBrightness() noexcept;
    void saveBrightness() noexcept;
    void setupGamma() noexcept;

    void comboDisplay_currentIndexChanged(int  /*index*/) noexcept;
    void sliderDisplayBrightness_valueChanged(int value) noexcept;
};
