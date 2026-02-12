#pragma once

#include <QWidget>
#include <QVTKOpenGLNativeWidget.h>

#include <vtkSmartPointer.h>
#include <vtkImageData.h>
#include <vtkRenderer.h>
#include <vtkImageSliceMapper.h>
#include <vtkImageSlice.h>
#include <vtkImageProperty.h>
#include <vtkTextActor.h>

class SliceViewer : public QWidget
{
    Q_OBJECT

public:
    enum Orientation {
        Axial = 0,      // XY plane (Z slices)
        Coronal = 1,    // XZ plane (Y slices)
        Sagittal = 2    // YZ plane (X slices)
    };

    explicit SliceViewer(Orientation orientation, QWidget* parent = nullptr);

    void setImageData(vtkImageData* imageData);
    void setSlice(int slice);
    int getSlice() const;
    int getMinSlice() const;
    int getMaxSlice() const;
    void setWindowLevel(double window, double level);
    void resetWindowLevel();
    void resetCamera();
    void render();

signals:
    void sliceChanged(int slice);
    void windowLevelChanged(double window, double level);

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    void setupUI();
    void setupPipeline();
    void updateCamera();
    void updateOverlay();
    QString getOrientationName() const;

    Orientation m_orientation;
    QVTKOpenGLNativeWidget* m_vtkWidget;

    vtkSmartPointer<vtkRenderer> m_renderer;
    vtkSmartPointer<vtkImageSliceMapper> m_mapper;
    vtkSmartPointer<vtkImageSlice> m_imageSlice;
    vtkSmartPointer<vtkTextActor> m_textActor;

    vtkSmartPointer<vtkImageData> m_imageData;

    int m_currentSlice;
    int m_minSlice;
    int m_maxSlice;
    double m_window;
    double m_level;
};
