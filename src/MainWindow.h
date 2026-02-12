#pragma once

#include <QMainWindow>
#include <QSplitter>
#include <QStatusBar>
#include <QLabel>

class PatientBrowser;
class CTViewer;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onPatientSelected(const QString& ctFilePath);
    void onLoadingStarted();
    void onLoadingFinished(bool success, const QString& message);

private:
    void setupUI();
    void setupMenuBar();

    PatientBrowser* m_patientBrowser;
    CTViewer* m_ctViewer;
    QLabel* m_statusLabel;
};
