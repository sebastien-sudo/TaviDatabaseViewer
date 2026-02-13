#pragma once

#include <QWidget>
#include <QVTKOpenGLNativeWidget.h>

#include <vtkSmartPointer.h>
#include <vtkImageData.h>
#include <vtkRenderer.h>
#include <vtkGPUVolumeRayCastMapper.h>
#include <vtkVolume.h>
#include <vtkVolumeProperty.h>
#include <vtkPiecewiseFunction.h>
#include <vtkColorTransferFunction.h>
#include <vtkTextActor.h>

class VolumeViewer : public QWidget
{
    Q_OBJECT

public:
    explicit VolumeViewer(QWidget* parent = nullptr);

    void setImageData(vtkImageData* imageData);
    void setVolumePreset(int index);
    void resetCamera();
    void render();

private:
    void setupUI();
    void setupPipeline();
    void updateOverlay();
    void applyPreset(int index);

    QVTKOpenGLNativeWidget* m_vtkWidget;

    vtkSmartPointer<vtkRenderer> m_renderer;
    vtkSmartPointer<vtkGPUVolumeRayCastMapper> m_mapper;
    vtkSmartPointer<vtkVolume> m_volume;
    vtkSmartPointer<vtkVolumeProperty> m_volumeProperty;
    vtkSmartPointer<vtkPiecewiseFunction> m_opacityFunction;
    vtkSmartPointer<vtkColorTransferFunction> m_colorFunction;
    vtkSmartPointer<vtkPiecewiseFunction> m_gradientOpacity;
    vtkSmartPointer<vtkTextActor> m_textActor;

    vtkSmartPointer<vtkImageData> m_imageData;

    int m_currentPreset;
};
