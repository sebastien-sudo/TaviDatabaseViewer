#include "VolumeViewer.h"

#include <QVBoxLayout>
#include <QSizePolicy>

#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkTextProperty.h>
#include <vtkCamera.h>

VolumeViewer::VolumeViewer(QWidget* parent)
    : QWidget(parent)
    , m_currentPreset(0)
{
    setupUI();
    setupPipeline();
}

void VolumeViewer::setupUI()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_vtkWidget = new QVTKOpenGLNativeWidget(this);
    m_vtkWidget->setMinimumSize(200, 200);
    layout->addWidget(m_vtkWidget);

    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(200, 200);
}

void VolumeViewer::setupPipeline()
{
    // Create renderer
    m_renderer = vtkSmartPointer<vtkRenderer>::New();
    m_renderer->SetBackground(0.1, 0.1, 0.1);

    m_vtkWidget->renderWindow()->AddRenderer(m_renderer);

    // Trackball camera interaction for 3D rotation/zoom/pan
    auto style = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
    m_vtkWidget->interactor()->SetInteractorStyle(style);

    // Create volume mapper
    m_mapper = vtkSmartPointer<vtkGPUVolumeRayCastMapper>::New();
    m_mapper->SetAutoAdjustSampleDistances(1);

    // Create transfer functions
    m_opacityFunction = vtkSmartPointer<vtkPiecewiseFunction>::New();
    m_colorFunction = vtkSmartPointer<vtkColorTransferFunction>::New();
    m_gradientOpacity = vtkSmartPointer<vtkPiecewiseFunction>::New();

    // Create volume property with shading
    m_volumeProperty = vtkSmartPointer<vtkVolumeProperty>::New();
    m_volumeProperty->SetScalarOpacity(m_opacityFunction);
    m_volumeProperty->SetColor(m_colorFunction);
    m_volumeProperty->SetGradientOpacity(m_gradientOpacity);
    m_volumeProperty->ShadeOn();
    m_volumeProperty->SetAmbient(0.1);
    m_volumeProperty->SetDiffuse(0.9);
    m_volumeProperty->SetSpecular(0.2);
    m_volumeProperty->SetInterpolationTypeToLinear();

    // Create volume actor
    m_volume = vtkSmartPointer<vtkVolume>::New();
    m_volume->SetMapper(m_mapper);
    m_volume->SetProperty(m_volumeProperty);

    m_renderer->AddVolume(m_volume);

    // Create text overlay (same style as SliceViewer)
    m_textActor = vtkSmartPointer<vtkTextActor>::New();
    m_textActor->SetInput("3D Volume");
    m_textActor->GetTextProperty()->SetFontSize(16);
    m_textActor->GetTextProperty()->SetColor(1.0, 1.0, 0.0);
    m_textActor->GetTextProperty()->SetBold(true);
    m_textActor->SetPosition(10, 10);
    m_renderer->AddActor2D(m_textActor);

    // Apply default preset
    applyPreset(0);
}

void VolumeViewer::setImageData(vtkImageData* imageData)
{
    m_imageData = imageData;

    if (!imageData) {
        m_mapper->SetInputData(static_cast<vtkDataSet*>(nullptr));
        updateOverlay();
        render();
        return;
    }

    m_mapper->SetInputData(static_cast<vtkDataSet*>(imageData));

    // Set up camera for oblique viewing angle
    resetCamera();

    updateOverlay();
    render();
}

void VolumeViewer::setVolumePreset(int index)
{
    m_currentPreset = index;
    applyPreset(index);
    updateOverlay();
    render();
}

void VolumeViewer::resetCamera()
{
    if (!m_imageData) return;

    double bounds[6];
    m_imageData->GetBounds(bounds);

    double center[3];
    center[0] = (bounds[0] + bounds[1]) / 2.0;
    center[1] = (bounds[2] + bounds[3]) / 2.0;
    center[2] = (bounds[4] + bounds[5]) / 2.0;

    double maxDim = std::max({bounds[1] - bounds[0],
                              bounds[3] - bounds[2],
                              bounds[5] - bounds[4]});
    double distance = maxDim * 2.0;

    vtkCamera* camera = m_renderer->GetActiveCamera();
    camera->ParallelProjectionOff();  // Perspective projection for 3D

    // Oblique viewing angle: slightly from front-right-above
    camera->SetFocalPoint(center[0], center[1], center[2]);
    camera->SetPosition(center[0] + distance * 0.7,
                        center[1] - distance * 0.5,
                        center[2] + distance * 0.5);
    camera->SetViewUp(0, 0, 1);

    m_renderer->ResetCamera();
    m_renderer->ResetCameraClippingRange();
}

void VolumeViewer::render()
{
    m_vtkWidget->renderWindow()->Render();
}

void VolumeViewer::updateOverlay()
{
    static const char* presetNames[] = {
        "Soft Tissue", "Lung", "Bone", "Brain", "Liver", "Mediastinum"
    };

    const char* name = (m_currentPreset >= 0 && m_currentPreset < 6)
                       ? presetNames[m_currentPreset] : "Custom";

    QString text = QString("3D Volume\n%1").arg(name);
    m_textActor->SetInput(text.toStdString().c_str());
}

void VolumeViewer::applyPreset(int index)
{
    m_opacityFunction->RemoveAllPoints();
    m_colorFunction->RemoveAllPoints();
    m_gradientOpacity->RemoveAllPoints();

    switch (index) {
        case 0:  // Soft Tissue (W:400 L:40) -> range [-160, 240]
            m_opacityFunction->AddPoint(-1000, 0.0);
            m_opacityFunction->AddPoint(-160, 0.0);
            m_opacityFunction->AddPoint(-60, 0.0);
            m_opacityFunction->AddPoint(40, 0.3);
            m_opacityFunction->AddPoint(240, 0.6);
            m_opacityFunction->AddPoint(3000, 0.8);

            m_colorFunction->AddRGBPoint(-1000, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(-160, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(-60, 0.5, 0.2, 0.1);
            m_colorFunction->AddRGBPoint(40, 0.9, 0.6, 0.5);
            m_colorFunction->AddRGBPoint(240, 1.0, 0.9, 0.8);
            m_colorFunction->AddRGBPoint(3000, 1.0, 1.0, 1.0);

            m_gradientOpacity->AddPoint(0, 0.0);
            m_gradientOpacity->AddPoint(20, 0.5);
            m_gradientOpacity->AddPoint(100, 1.0);
            break;

        case 1:  // Lung (W:1500 L:-600) -> range [-1350, 150]
            m_opacityFunction->AddPoint(-1500, 0.0);
            m_opacityFunction->AddPoint(-1350, 0.0);
            m_opacityFunction->AddPoint(-1000, 0.02);
            m_opacityFunction->AddPoint(-600, 0.05);
            m_opacityFunction->AddPoint(-400, 0.1);
            m_opacityFunction->AddPoint(150, 0.4);
            m_opacityFunction->AddPoint(3000, 0.8);

            m_colorFunction->AddRGBPoint(-1500, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(-1000, 0.2, 0.3, 0.5);
            m_colorFunction->AddRGBPoint(-600, 0.3, 0.5, 0.7);
            m_colorFunction->AddRGBPoint(-400, 0.6, 0.6, 0.7);
            m_colorFunction->AddRGBPoint(150, 0.9, 0.8, 0.7);
            m_colorFunction->AddRGBPoint(3000, 1.0, 1.0, 1.0);

            m_gradientOpacity->AddPoint(0, 0.0);
            m_gradientOpacity->AddPoint(10, 0.3);
            m_gradientOpacity->AddPoint(80, 1.0);
            break;

        case 2:  // Bone (W:2000 L:300) -> range [-700, 1300]
            m_opacityFunction->AddPoint(-1000, 0.0);
            m_opacityFunction->AddPoint(-700, 0.0);
            m_opacityFunction->AddPoint(100, 0.0);
            m_opacityFunction->AddPoint(300, 0.2);
            m_opacityFunction->AddPoint(700, 0.6);
            m_opacityFunction->AddPoint(1300, 0.9);
            m_opacityFunction->AddPoint(3000, 1.0);

            m_colorFunction->AddRGBPoint(-1000, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(100, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(300, 0.8, 0.5, 0.3);
            m_colorFunction->AddRGBPoint(700, 1.0, 0.9, 0.7);
            m_colorFunction->AddRGBPoint(1300, 1.0, 1.0, 0.95);
            m_colorFunction->AddRGBPoint(3000, 1.0, 1.0, 1.0);

            m_gradientOpacity->AddPoint(0, 0.0);
            m_gradientOpacity->AddPoint(30, 0.5);
            m_gradientOpacity->AddPoint(120, 1.0);
            break;

        case 3:  // Brain (W:80 L:40) -> range [0, 80]
            m_opacityFunction->AddPoint(-1000, 0.0);
            m_opacityFunction->AddPoint(0, 0.0);
            m_opacityFunction->AddPoint(20, 0.2);
            m_opacityFunction->AddPoint(40, 0.4);
            m_opacityFunction->AddPoint(60, 0.5);
            m_opacityFunction->AddPoint(80, 0.6);
            m_opacityFunction->AddPoint(3000, 0.8);

            m_colorFunction->AddRGBPoint(-1000, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(0, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(20, 0.4, 0.3, 0.3);
            m_colorFunction->AddRGBPoint(40, 0.7, 0.6, 0.6);
            m_colorFunction->AddRGBPoint(60, 0.9, 0.8, 0.8);
            m_colorFunction->AddRGBPoint(80, 1.0, 0.95, 0.9);
            m_colorFunction->AddRGBPoint(3000, 1.0, 1.0, 1.0);

            m_gradientOpacity->AddPoint(0, 0.0);
            m_gradientOpacity->AddPoint(15, 0.5);
            m_gradientOpacity->AddPoint(60, 1.0);
            break;

        case 4:  // Liver (W:150 L:30) -> range [-45, 105]
            m_opacityFunction->AddPoint(-1000, 0.0);
            m_opacityFunction->AddPoint(-45, 0.0);
            m_opacityFunction->AddPoint(0, 0.1);
            m_opacityFunction->AddPoint(30, 0.35);
            m_opacityFunction->AddPoint(80, 0.5);
            m_opacityFunction->AddPoint(105, 0.6);
            m_opacityFunction->AddPoint(3000, 0.8);

            m_colorFunction->AddRGBPoint(-1000, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(-45, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(0, 0.4, 0.2, 0.15);
            m_colorFunction->AddRGBPoint(30, 0.7, 0.4, 0.3);
            m_colorFunction->AddRGBPoint(80, 0.9, 0.7, 0.5);
            m_colorFunction->AddRGBPoint(105, 1.0, 0.85, 0.7);
            m_colorFunction->AddRGBPoint(3000, 1.0, 1.0, 1.0);

            m_gradientOpacity->AddPoint(0, 0.0);
            m_gradientOpacity->AddPoint(15, 0.5);
            m_gradientOpacity->AddPoint(80, 1.0);
            break;

        case 5:  // Mediastinum (W:350 L:50) -> range [-125, 225]
            m_opacityFunction->AddPoint(-1000, 0.0);
            m_opacityFunction->AddPoint(-125, 0.0);
            m_opacityFunction->AddPoint(-25, 0.05);
            m_opacityFunction->AddPoint(50, 0.3);
            m_opacityFunction->AddPoint(150, 0.5);
            m_opacityFunction->AddPoint(225, 0.6);
            m_opacityFunction->AddPoint(3000, 0.8);

            m_colorFunction->AddRGBPoint(-1000, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(-125, 0.0, 0.0, 0.0);
            m_colorFunction->AddRGBPoint(-25, 0.4, 0.2, 0.2);
            m_colorFunction->AddRGBPoint(50, 0.8, 0.5, 0.4);
            m_colorFunction->AddRGBPoint(150, 0.9, 0.7, 0.6);
            m_colorFunction->AddRGBPoint(225, 1.0, 0.9, 0.8);
            m_colorFunction->AddRGBPoint(3000, 1.0, 1.0, 1.0);

            m_gradientOpacity->AddPoint(0, 0.0);
            m_gradientOpacity->AddPoint(20, 0.5);
            m_gradientOpacity->AddPoint(100, 1.0);
            break;

        default:
            applyPreset(0);
            return;
    }

    m_volumeProperty->SetScalarOpacity(m_opacityFunction);
    m_volumeProperty->SetColor(m_colorFunction);
    m_volumeProperty->SetGradientOpacity(m_gradientOpacity);
}
