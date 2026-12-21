#ifndef KITSASWIZARD_H
#define KITSASWIZARD_H

#include <QWizard>

class KitsasWizard : public QWizard
{
public:
    explicit KitsasWizard(QWidget *parent = nullptr) : QWizard(parent)
    {
#ifdef Q_OS_MACOS
        // Käytetään koko leveys lomakkeelle ja säilytetään macOS:n natiivit säätimet.
        setWizardStyle(QWizard::ModernStyle);
#else
        setStyleSheet("background-color: palette(base)");
#endif
    }
};

#endif // KITSASWIZARD_H
