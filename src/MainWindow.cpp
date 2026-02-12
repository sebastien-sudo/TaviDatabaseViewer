#include "MainWindow.h"
#include "PatientBrowser.h"
#include "CTViewer.h"

#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupUI();
    setupMenuBar();
}

void MainWindow::setupUI()
{
    // Create main splitter
    auto* splitter = new QSplitter(Qt::Horizontal, this);

    // Patient browser on the left
    m_patientBrowser = new PatientBrowser(this);
    m_patientBrowser->setMinimumWidth(250);
    m_patientBrowser->setMaximumWidth(400);

    // CT viewer on the right
    m_ctViewer = new CTViewer(this);

    splitter->addWidget(m_patientBrowser);
    splitter->addWidget(m_ctViewer);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    setCentralWidget(splitter);

    // Status bar
    m_statusLabel = new QLabel("Ready");
    statusBar()->addWidget(m_statusLabel);

    // Connections
    connect(m_patientBrowser, &PatientBrowser::patientSelected,
            this, &MainWindow::onPatientSelected);
    connect(m_ctViewer, &CTViewer::loadingStarted,
            this, &MainWindow::onLoadingStarted);
    connect(m_ctViewer, &CTViewer::loadingFinished,
            this, &MainWindow::onLoadingFinished);
}

void MainWindow::setupMenuBar()
{
    // File menu
    auto* fileMenu = menuBar()->addMenu("&File");

    auto* openAction = fileMenu->addAction("&Open CT File...");
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, [this]() {
        QString filePath = QFileDialog::getOpenFileName(
            this, "Open CT File", "F:/Database", "MetaImage Files (*.mhd);;All Files (*)");
        if (!filePath.isEmpty()) {
            m_ctViewer->loadCT(filePath);
        }
    });

    fileMenu->addSeparator();

    auto* exitAction = fileMenu->addAction("E&xit");
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);

    // View menu
    auto* viewMenu = menuBar()->addMenu("&View");

    auto* resetViewAction = viewMenu->addAction("&Reset View");
    resetViewAction->setShortcut(QKeySequence(Qt::Key_R));
    connect(resetViewAction, &QAction::triggered, m_ctViewer, &CTViewer::resetView);

    // Help menu
    auto* helpMenu = menuBar()->addMenu("&Help");

    auto* aboutAction = helpMenu->addAction("&About");
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, "About TAVI Database Viewer",
            "TAVI Database Viewer\n\n"
            "A VTK/Qt application for viewing CT scans.\n\n"
            "Controls:\n"
            "- Mouse wheel: Scroll slices\n"
            "- Left drag: Window/Level\n"
            "- Right drag: Zoom\n"
            "- Middle drag: Pan");
    });
}

void MainWindow::onPatientSelected(const QString& ctFilePath)
{
    m_ctViewer->loadCT(ctFilePath);
}

void MainWindow::onLoadingStarted()
{
    m_statusLabel->setText("Loading CT...");
    setCursor(Qt::WaitCursor);
}

void MainWindow::onLoadingFinished(bool success, const QString& message)
{
    m_statusLabel->setText(message);
    setCursor(Qt::ArrowCursor);
}
