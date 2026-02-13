#include "CTViewer.h"
#include "SliceViewer.h"
#include "VolumeViewer.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QApplication>
#include <QFileInfo>

#include <vtkMetaImageReader.h>
#include <vtkImageCast.h>

CTViewer::CTViewer(QWidget* parent)
    : QWidget(parent)
    , m_expandedView(-1)
{
    setupUI();
}

void CTViewer::setupUI()
{
    auto* mainLayout = new QVBoxLayout(this);

    // Controls panel
    auto* controlsWidget = new QWidget();
    auto* controlsLayout = new QHBoxLayout(controlsWidget);
    controlsLayout->setContentsMargins(5, 5, 5, 5);

    // Window presets
    controlsLayout->addWidget(new QLabel("Window Preset:"));
    m_windowPresetCombo = new QComboBox();
    m_windowPresetCombo->addItem("Soft Tissue (W:400 L:40)");
    m_windowPresetCombo->addItem("Lung (W:1500 L:-600)");
    m_windowPresetCombo->addItem("Bone (W:2000 L:300)");
    m_windowPresetCombo->addItem("Brain (W:80 L:40)");
    m_windowPresetCombo->addItem("Liver (W:150 L:30)");
    m_windowPresetCombo->addItem("Mediastinum (W:350 L:50)");
    controlsLayout->addWidget(m_windowPresetCombo);

    auto* helpBtn = new QPushButton("?");
    helpBtn->setFixedSize(24, 24);
    helpBtn->setToolTip(
        "Controls:\n"
        "2D Views:\n"
        "  - Mouse wheel: Scroll slices\n"
        "  - Left drag: Window/Level\n"
        "  - Right drag: Zoom\n"
        "  - Middle drag: Pan\n"
        "\n"
        "3D Volume:\n"
        "  - Left drag: Rotate\n"
        "  - Right drag: Zoom\n"
        "  - Middle drag: Pan"
    );
    controlsLayout->addWidget(helpBtn);
    controlsLayout->addStretch();

    mainLayout->addWidget(controlsWidget);

    // Viewer grid
    auto* viewerWidget = new QWidget();
    m_viewerLayout = new QGridLayout(viewerWidget);
    m_viewerLayout->setSpacing(5);

    // Create slice viewers
    m_axialViewer = new SliceViewer(SliceViewer::Axial);
    m_coronalViewer = new SliceViewer(SliceViewer::Coronal);
    m_sagittalViewer = new SliceViewer(SliceViewer::Sagittal);

    // Axial view with slider (top-left)
    m_axialGroup = new QGroupBox("Axial");
    auto* axialLayout = new QVBoxLayout(m_axialGroup);
    axialLayout->setContentsMargins(2, 2, 2, 2);

    auto* axialHeaderLayout = new QHBoxLayout();
    axialHeaderLayout->addStretch();
    m_axialExpandBtn = new QPushButton("Expand");
    m_axialExpandBtn->setFixedWidth(60);
    axialHeaderLayout->addWidget(m_axialExpandBtn);
    axialLayout->addLayout(axialHeaderLayout);

    axialLayout->addWidget(m_axialViewer, 1);

    auto* axialSliderLayout = new QHBoxLayout();
    m_axialSlider = new QSlider(Qt::Horizontal);
    m_axialLabel = new QLabel("0/0");
    m_axialLabel->setMinimumWidth(60);
    axialSliderLayout->addWidget(m_axialSlider);
    axialSliderLayout->addWidget(m_axialLabel);
    axialLayout->addLayout(axialSliderLayout);

    // Coronal view with slider (top-right)
    m_coronalGroup = new QGroupBox("Coronal");
    auto* coronalLayout = new QVBoxLayout(m_coronalGroup);
    coronalLayout->setContentsMargins(2, 2, 2, 2);

    auto* coronalHeaderLayout = new QHBoxLayout();
    coronalHeaderLayout->addStretch();
    m_coronalExpandBtn = new QPushButton("Expand");
    m_coronalExpandBtn->setFixedWidth(60);
    coronalHeaderLayout->addWidget(m_coronalExpandBtn);
    coronalLayout->addLayout(coronalHeaderLayout);

    coronalLayout->addWidget(m_coronalViewer, 1);

    auto* coronalSliderLayout = new QHBoxLayout();
    m_coronalSlider = new QSlider(Qt::Horizontal);
    m_coronalLabel = new QLabel("0/0");
    m_coronalLabel->setMinimumWidth(60);
    coronalSliderLayout->addWidget(m_coronalSlider);
    coronalSliderLayout->addWidget(m_coronalLabel);
    coronalLayout->addLayout(coronalSliderLayout);

    // Sagittal view with slider (bottom-left)
    m_sagittalGroup = new QGroupBox("Sagittal");
    auto* sagittalLayout = new QVBoxLayout(m_sagittalGroup);
    sagittalLayout->setContentsMargins(2, 2, 2, 2);

    auto* sagittalHeaderLayout = new QHBoxLayout();
    sagittalHeaderLayout->addStretch();
    m_sagittalExpandBtn = new QPushButton("Expand");
    m_sagittalExpandBtn->setFixedWidth(60);
    sagittalHeaderLayout->addWidget(m_sagittalExpandBtn);
    sagittalLayout->addLayout(sagittalHeaderLayout);

    sagittalLayout->addWidget(m_sagittalViewer, 1);

    auto* sagittalSliderLayout = new QHBoxLayout();
    m_sagittalSlider = new QSlider(Qt::Horizontal);
    m_sagittalLabel = new QLabel("0/0");
    m_sagittalLabel->setMinimumWidth(60);
    sagittalSliderLayout->addWidget(m_sagittalSlider);
    sagittalSliderLayout->addWidget(m_sagittalLabel);
    sagittalLayout->addLayout(sagittalSliderLayout);

    // Add to grid
    m_viewerLayout->addWidget(m_axialGroup, 0, 0);
    m_viewerLayout->addWidget(m_coronalGroup, 0, 1);
    m_viewerLayout->addWidget(m_sagittalGroup, 1, 0);

    // Set equal stretch for rows and columns
    m_viewerLayout->setRowStretch(0, 1);
    m_viewerLayout->setRowStretch(1, 1);
    m_viewerLayout->setColumnStretch(0, 1);
    m_viewerLayout->setColumnStretch(1, 1);

    // 3D Volume view (bottom-right)
    m_volumeViewer = new VolumeViewer();

    m_volumeGroup = new QGroupBox("3D Volume");
    auto* volumeLayout = new QVBoxLayout(m_volumeGroup);
    volumeLayout->setContentsMargins(2, 2, 2, 2);

    auto* volumeHeaderLayout = new QHBoxLayout();
    volumeHeaderLayout->addStretch();
    m_volumeExpandBtn = new QPushButton("Expand");
    m_volumeExpandBtn->setFixedWidth(60);
    volumeHeaderLayout->addWidget(m_volumeExpandBtn);
    volumeLayout->addLayout(volumeHeaderLayout);

    volumeLayout->addWidget(m_volumeViewer, 1);

    m_viewerLayout->addWidget(m_volumeGroup, 1, 1);

    mainLayout->addWidget(viewerWidget, 1);

    // Slider connections
    connect(m_axialSlider, &QSlider::valueChanged, this, [this](int value) {
        m_axialViewer->setSlice(value);
        m_axialLabel->setText(QString("%1/%2").arg(value + 1).arg(m_axialSlider->maximum() + 1));
    });

    connect(m_coronalSlider, &QSlider::valueChanged, this, [this](int value) {
        m_coronalViewer->setSlice(value);
        m_coronalLabel->setText(QString("%1/%2").arg(value + 1).arg(m_coronalSlider->maximum() + 1));
    });

    connect(m_sagittalSlider, &QSlider::valueChanged, this, [this](int value) {
        m_sagittalViewer->setSlice(value);
        m_sagittalLabel->setText(QString("%1/%2").arg(value + 1).arg(m_sagittalSlider->maximum() + 1));
    });

    connect(m_axialViewer, &SliceViewer::sliceChanged, this, [this](int slice) {
        m_axialSlider->blockSignals(true);
        m_axialSlider->setValue(slice);
        m_axialSlider->blockSignals(false);
        m_axialLabel->setText(QString("%1/%2").arg(slice + 1).arg(m_axialSlider->maximum() + 1));
    });

    connect(m_coronalViewer, &SliceViewer::sliceChanged, this, [this](int slice) {
        m_coronalSlider->blockSignals(true);
        m_coronalSlider->setValue(slice);
        m_coronalSlider->blockSignals(false);
        m_coronalLabel->setText(QString("%1/%2").arg(slice + 1).arg(m_coronalSlider->maximum() + 1));
    });

    connect(m_sagittalViewer, &SliceViewer::sliceChanged, this, [this](int slice) {
        m_sagittalSlider->blockSignals(true);
        m_sagittalSlider->setValue(slice);
        m_sagittalSlider->blockSignals(false);
        m_sagittalLabel->setText(QString("%1/%2").arg(slice + 1).arg(m_sagittalSlider->maximum() + 1));
    });

    connect(m_windowPresetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &CTViewer::onWindowPresetChanged);

    // Expand button connections
    connect(m_axialExpandBtn, &QPushButton::clicked, this, &CTViewer::onExpandAxial);
    connect(m_coronalExpandBtn, &QPushButton::clicked, this, &CTViewer::onExpandCoronal);
    connect(m_sagittalExpandBtn, &QPushButton::clicked, this, &CTViewer::onExpandSagittal);
    connect(m_volumeExpandBtn, &QPushButton::clicked, this, &CTViewer::onExpandVolume);
}

void CTViewer::onExpandAxial()
{
    if (m_expandedView == 0) {
        expandView(-1);  // Collapse
    } else {
        expandView(0);   // Expand axial
    }
}

void CTViewer::onExpandCoronal()
{
    if (m_expandedView == 1) {
        expandView(-1);  // Collapse
    } else {
        expandView(1);   // Expand coronal
    }
}

void CTViewer::onExpandSagittal()
{
    if (m_expandedView == 2) {
        expandView(-1);  // Collapse
    } else {
        expandView(2);   // Expand sagittal
    }
}

void CTViewer::onExpandVolume()
{
    if (m_expandedView == 3) {
        expandView(-1);  // Collapse
    } else {
        expandView(3);   // Expand volume
    }
}

void CTViewer::expandView(int viewIndex)
{
    m_expandedView = viewIndex;

    // Remove all widgets from grid (but don't delete them)
    m_viewerLayout->removeWidget(m_axialGroup);
    m_viewerLayout->removeWidget(m_coronalGroup);
    m_viewerLayout->removeWidget(m_sagittalGroup);
    m_viewerLayout->removeWidget(m_volumeGroup);

    if (viewIndex == -1) {
        // Show all views in original positions
        m_axialGroup->show();
        m_coronalGroup->show();
        m_sagittalGroup->show();
        m_volumeGroup->show();

        m_viewerLayout->addWidget(m_axialGroup, 0, 0);
        m_viewerLayout->addWidget(m_coronalGroup, 0, 1);
        m_viewerLayout->addWidget(m_sagittalGroup, 1, 0);
        m_viewerLayout->addWidget(m_volumeGroup, 1, 1);

        m_axialExpandBtn->setText("Expand");
        m_coronalExpandBtn->setText("Expand");
        m_sagittalExpandBtn->setText("Expand");
        m_volumeExpandBtn->setText("Expand");
    } else {
        // Hide all except selected, make selected span 2x2
        m_axialGroup->setVisible(viewIndex == 0);
        m_coronalGroup->setVisible(viewIndex == 1);
        m_sagittalGroup->setVisible(viewIndex == 2);
        m_volumeGroup->setVisible(viewIndex == 3);

        if (viewIndex == 0) {
            m_viewerLayout->addWidget(m_axialGroup, 0, 0, 2, 2);
            m_axialExpandBtn->setText("Collapse");
        } else if (viewIndex == 1) {
            m_viewerLayout->addWidget(m_coronalGroup, 0, 0, 2, 2);
            m_coronalExpandBtn->setText("Collapse");
        } else if (viewIndex == 2) {
            m_viewerLayout->addWidget(m_sagittalGroup, 0, 0, 2, 2);
            m_sagittalExpandBtn->setText("Collapse");
        } else if (viewIndex == 3) {
            m_viewerLayout->addWidget(m_volumeGroup, 0, 0, 2, 2);
            m_volumeExpandBtn->setText("Collapse");
        }
    }

    // Force re-render of visible views
    if (m_axialGroup->isVisible()) m_axialViewer->render();
    if (m_coronalGroup->isVisible()) m_coronalViewer->render();
    if (m_sagittalGroup->isVisible()) m_sagittalViewer->render();
    if (m_volumeGroup->isVisible()) m_volumeViewer->render();
}

void CTViewer::loadCT(const QString& filePath)
{
    emit loadingStarted();
    QApplication::processEvents();

    m_currentFile = filePath;

    // Read the MHD file
    auto reader = vtkSmartPointer<vtkMetaImageReader>::New();
    reader->SetFileName(filePath.toStdString().c_str());

    if (!reader->CanReadFile(filePath.toStdString().c_str())) {
        emit loadingFinished(false, "Cannot read file: " + filePath);
        return;
    }

    reader->Update();
    m_imageData = reader->GetOutput();

    if (!m_imageData || m_imageData->GetNumberOfPoints() == 0) {
        emit loadingFinished(false, "Failed to load CT data");
        return;
    }

    // Set image data to viewers
    m_axialViewer->setImageData(m_imageData);
    m_coronalViewer->setImageData(m_imageData);
    m_sagittalViewer->setImageData(m_imageData);
    m_volumeViewer->setImageData(m_imageData);

    // Update sliders
    updateSliceSliders();

    // Apply current window preset
    applyWindowPreset(m_windowPresetCombo->currentIndex());

    // Get dimensions for status
    int* dims = m_imageData->GetDimensions();
    QString message = QString("Loaded: %1 (%2 x %3 x %4)")
        .arg(QFileInfo(filePath).fileName())
        .arg(dims[0]).arg(dims[1]).arg(dims[2]);

    emit loadingFinished(true, message);
}

void CTViewer::updateSliceSliders()
{
    if (!m_imageData) return;

    // Axial slider
    m_axialSlider->setRange(m_axialViewer->getMinSlice(), m_axialViewer->getMaxSlice());
    m_axialSlider->setValue(m_axialViewer->getSlice());
    m_axialLabel->setText(QString("%1/%2")
        .arg(m_axialViewer->getSlice() + 1)
        .arg(m_axialViewer->getMaxSlice() + 1));

    // Coronal slider
    m_coronalSlider->setRange(m_coronalViewer->getMinSlice(), m_coronalViewer->getMaxSlice());
    m_coronalSlider->setValue(m_coronalViewer->getSlice());
    m_coronalLabel->setText(QString("%1/%2")
        .arg(m_coronalViewer->getSlice() + 1)
        .arg(m_coronalViewer->getMaxSlice() + 1));

    // Sagittal slider
    m_sagittalSlider->setRange(m_sagittalViewer->getMinSlice(), m_sagittalViewer->getMaxSlice());
    m_sagittalSlider->setValue(m_sagittalViewer->getSlice());
    m_sagittalLabel->setText(QString("%1/%2")
        .arg(m_sagittalViewer->getSlice() + 1)
        .arg(m_sagittalViewer->getMaxSlice() + 1));
}

void CTViewer::resetView()
{
    if (!m_imageData) return;

    // Reset to show all views
    expandView(-1);

    // Reset to middle slices
    m_axialViewer->setSlice((m_axialViewer->getMinSlice() + m_axialViewer->getMaxSlice()) / 2);
    m_coronalViewer->setSlice((m_coronalViewer->getMinSlice() + m_coronalViewer->getMaxSlice()) / 2);
    m_sagittalViewer->setSlice((m_sagittalViewer->getMinSlice() + m_sagittalViewer->getMaxSlice()) / 2);

    // Reset cameras to fit slices in viewports
    m_axialViewer->resetCamera();
    m_coronalViewer->resetCamera();
    m_sagittalViewer->resetCamera();
    m_volumeViewer->resetCamera();

    // Reset window/level
    m_windowPresetCombo->setCurrentIndex(0);
    applyWindowPreset(0);
}

void CTViewer::onSliceSliderChanged(int value)
{
    Q_UNUSED(value);
}

void CTViewer::onWindowPresetChanged(int index)
{
    applyWindowPreset(index);
}

void CTViewer::applyWindowPreset(int index)
{
    double window, level;

    switch (index) {
        case 0: // Soft Tissue
            window = 400; level = 40;
            break;
        case 1: // Lung
            window = 1500; level = -600;
            break;
        case 2: // Bone
            window = 2000; level = 300;
            break;
        case 3: // Brain
            window = 80; level = 40;
            break;
        case 4: // Liver
            window = 150; level = 30;
            break;
        case 5: // Mediastinum
            window = 350; level = 50;
            break;
        default:
            window = 400; level = 40;
    }

    m_axialViewer->setWindowLevel(window, level);
    m_coronalViewer->setWindowLevel(window, level);
    m_sagittalViewer->setWindowLevel(window, level);
    m_volumeViewer->setVolumePreset(index);
}
