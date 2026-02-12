#include "SliceViewer.h"

#include <QVBoxLayout>
#include <QWheelEvent>
#include <QSizePolicy>
#include <QEvent>
#include <algorithm>

#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleImage.h>
#include <vtkTextProperty.h>
#include <vtkCamera.h>

SliceViewer::SliceViewer(Orientation orientation, QWidget* parent)
    : QWidget(parent)
    , m_orientation(orientation)
    , m_currentSlice(0)
    , m_minSlice(0)
    , m_maxSlice(0)
    , m_window(400)
    , m_level(40)
{
    setupUI();
    setupPipeline();
}

void SliceViewer::setupUI()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_vtkWidget = new QVTKOpenGLNativeWidget(this);
    m_vtkWidget->setMinimumSize(200, 200);
    layout->addWidget(m_vtkWidget);

    // Install event filter to capture wheel events
    m_vtkWidget->installEventFilter(this);

    // Set size policy to expand
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(200, 200);
}

void SliceViewer::setupPipeline()
{
    // Create renderer
    m_renderer = vtkSmartPointer<vtkRenderer>::New();
    m_renderer->SetBackground(0.1, 0.1, 0.1);

    // Add renderer to render window
    m_vtkWidget->renderWindow()->AddRenderer(m_renderer);

    // Set up interactor style for image viewing
    auto style = vtkSmartPointer<vtkInteractorStyleImage>::New();
    m_vtkWidget->interactor()->SetInteractorStyle(style);

    // Create image slice mapper (orientation set later in setImageData)
    m_mapper = vtkSmartPointer<vtkImageSliceMapper>::New();

    // Create image slice actor
    m_imageSlice = vtkSmartPointer<vtkImageSlice>::New();
    m_imageSlice->SetMapper(m_mapper);

    // Set up window/level
    vtkImageProperty* property = m_imageSlice->GetProperty();
    property->SetColorWindow(m_window);
    property->SetColorLevel(m_level);
    property->SetInterpolationTypeToLinear();

    m_renderer->AddViewProp(m_imageSlice);

    // Create text overlay
    m_textActor = vtkSmartPointer<vtkTextActor>::New();
    m_textActor->SetInput(getOrientationName().toStdString().c_str());
    m_textActor->GetTextProperty()->SetFontSize(16);
    m_textActor->GetTextProperty()->SetColor(1.0, 1.0, 0.0);
    m_textActor->GetTextProperty()->SetBold(true);
    m_textActor->SetPosition(10, 10);
    m_renderer->AddActor2D(m_textActor);
}

QString SliceViewer::getOrientationName() const
{
    switch (m_orientation) {
        case Axial: return "Axial";
        case Coronal: return "Coronal";
        case Sagittal: return "Sagittal";
    }
    return "";
}

void SliceViewer::setImageData(vtkImageData* imageData)
{
    m_imageData = imageData;

    if (!imageData) {
        m_mapper->SetInputData(nullptr);
        updateOverlay();
        render();
        return;
    }

    // Get image extent [xmin, xmax, ymin, ymax, zmin, zmax]
    int extent[6];
    imageData->GetExtent(extent);

    // Calculate slice range from extent based on orientation
    switch (m_orientation) {
        case Axial:
            m_minSlice = extent[4];  // zmin
            m_maxSlice = extent[5];  // zmax
            break;
        case Coronal:
            m_minSlice = extent[2];  // ymin
            m_maxSlice = extent[3];  // ymax
            break;
        case Sagittal:
            m_minSlice = extent[0];  // xmin
            m_maxSlice = extent[1];  // xmax
            break;
    }

    // Set input
    m_mapper->SetInputData(imageData);

    // Set orientation
    switch (m_orientation) {
        case Axial:
            m_mapper->SetOrientationToZ();
            break;
        case Coronal:
            m_mapper->SetOrientationToY();
            break;
        case Sagittal:
            m_mapper->SetOrientationToX();
            break;
    }

    // Set initial slice to middle
    m_currentSlice = (m_minSlice + m_maxSlice) / 2;
    m_mapper->SetSliceNumber(m_currentSlice);
    m_mapper->Update();

    // Update camera for proper viewing
    updateCamera();

    updateOverlay();
    render();
}

void SliceViewer::updateCamera()
{
    if (!m_imageData) return;

    double bounds[6];
    m_imageData->GetBounds(bounds);

    double center[3];
    center[0] = (bounds[0] + bounds[1]) / 2.0;
    center[1] = (bounds[2] + bounds[3]) / 2.0;
    center[2] = (bounds[4] + bounds[5]) / 2.0;

    double maxDim = std::max({bounds[1] - bounds[0], bounds[3] - bounds[2], bounds[5] - bounds[4]});
    double distance = maxDim * 2.0;

    vtkCamera* camera = m_renderer->GetActiveCamera();
    camera->ParallelProjectionOn();

    switch (m_orientation) {
        case Axial:
            camera->SetFocalPoint(center[0], center[1], center[2]);
            camera->SetPosition(center[0], center[1], center[2] + distance);
            camera->SetViewUp(0, -1, 0);
            break;
        case Coronal:
            camera->SetFocalPoint(center[0], center[1], center[2]);
            camera->SetPosition(center[0], center[1] - distance, center[2]);
            camera->SetViewUp(0, 0, 1);
            break;
        case Sagittal:
            camera->SetFocalPoint(center[0], center[1], center[2]);
            camera->SetPosition(center[0] + distance, center[1], center[2]);
            camera->SetViewUp(0, 0, 1);
            break;
    }

    m_renderer->ResetCamera();
    m_renderer->ResetCameraClippingRange();
}

void SliceViewer::setSlice(int slice)
{
    if (!m_imageData) return;

    slice = qBound(m_minSlice, slice, m_maxSlice);

    if (slice == m_currentSlice) return;

    m_currentSlice = slice;
    m_mapper->SetSliceNumber(m_currentSlice);
    updateOverlay();
    render();

    emit sliceChanged(slice);
}

int SliceViewer::getSlice() const
{
    return m_currentSlice;
}

int SliceViewer::getMinSlice() const
{
    return m_minSlice;
}

int SliceViewer::getMaxSlice() const
{
    return m_maxSlice;
}

void SliceViewer::setWindowLevel(double window, double level)
{
    m_window = window;
    m_level = level;

    vtkImageProperty* property = m_imageSlice->GetProperty();
    property->SetColorWindow(window);
    property->SetColorLevel(level);

    updateOverlay();
    render();
}

void SliceViewer::resetWindowLevel()
{
    setWindowLevel(400, 40);
}

void SliceViewer::resetCamera()
{
    if (!m_imageData) return;

    double bounds[6];
    m_imageData->GetBounds(bounds);
    double spacing[3];
    m_imageData->GetSpacing(spacing);
    int dims[3];
    m_imageData->GetDimensions(dims);

    double center[3];
    center[0] = (bounds[0] + bounds[1]) / 2.0;
    center[1] = (bounds[2] + bounds[3]) / 2.0;
    center[2] = (bounds[4] + bounds[5]) / 2.0;

    // Calculate view dimensions based on orientation
    double viewWidth, viewHeight;
    double distance = 1000.0;

    vtkCamera* camera = m_renderer->GetActiveCamera();
    camera->ParallelProjectionOn();

    switch (m_orientation) {
        case Axial:
            // XY plane - looking down Z
            viewWidth = dims[0] * spacing[0];
            viewHeight = dims[1] * spacing[1];
            camera->SetFocalPoint(center[0], center[1], center[2]);
            camera->SetPosition(center[0], center[1], center[2] + distance);
            camera->SetViewUp(0, -1, 0);
            break;
        case Coronal:
            // XZ plane - looking down Y
            viewWidth = dims[0] * spacing[0];
            viewHeight = dims[2] * spacing[2];
            camera->SetFocalPoint(center[0], center[1], center[2]);
            camera->SetPosition(center[0], center[1] - distance, center[2]);
            camera->SetViewUp(0, 0, 1);
            break;
        case Sagittal:
            // YZ plane - looking down X
            viewWidth = dims[1] * spacing[1];
            viewHeight = dims[2] * spacing[2];
            camera->SetFocalPoint(center[0], center[1], center[2]);
            camera->SetPosition(center[0] + distance, center[1], center[2]);
            camera->SetViewUp(0, 0, 1);
            break;
    }

    // Get viewport aspect ratio
    int* size = m_vtkWidget->renderWindow()->GetSize();
    double viewportAspect = (size[0] > 0 && size[1] > 0) ?
                            static_cast<double>(size[0]) / size[1] : 1.0;
    double imageAspect = viewWidth / viewHeight;

    // Calculate parallel scale to fit image in viewport
    double parallelScale;
    if (imageAspect > viewportAspect) {
        // Image is wider than viewport - fit width
        parallelScale = viewWidth / (2.0 * viewportAspect);
    } else {
        // Image is taller than viewport - fit height
        parallelScale = viewHeight / 2.0;
    }

    camera->SetParallelScale(parallelScale);
    m_renderer->ResetCameraClippingRange();

    render();
}

void SliceViewer::render()
{
    m_vtkWidget->renderWindow()->Render();
}

void SliceViewer::updateOverlay()
{
    if (!m_imageData) {
        m_textActor->SetInput(getOrientationName().toStdString().c_str());
        return;
    }

    QString text = QString("%1\nSlice: %2/%3\nW/L: %4/%5")
        .arg(getOrientationName())
        .arg(m_currentSlice + 1)
        .arg(m_maxSlice + 1)
        .arg(static_cast<int>(m_window))
        .arg(static_cast<int>(m_level));

    m_textActor->SetInput(text.toStdString().c_str());
}

bool SliceViewer::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == m_vtkWidget && event->type() == QEvent::Wheel) {
        if (!m_imageData) {
            return false;
        }

        QWheelEvent* wheelEvent = static_cast<QWheelEvent*>(event);
        int delta = wheelEvent->angleDelta().y() > 0 ? 1 : -1;
        setSlice(m_currentSlice + delta);
        return true;  // Event handled
    }

    return QWidget::eventFilter(obj, event);
}
