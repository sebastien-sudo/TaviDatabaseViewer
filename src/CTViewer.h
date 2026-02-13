#pragma once

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QComboBox>
#include <QGroupBox>
#include <QPushButton>
#include <QGridLayout>

#include <vtkSmartPointer.h>
#include <vtkImageData.h>

class SliceViewer;
class VolumeViewer;

class CTViewer : public QWidget
{
    Q_OBJECT

public:
    explicit CTViewer(QWidget* parent = nullptr);

    void loadCT(const QString& filePath);
    void resetView();

signals:
    void loadingStarted();
    void loadingFinished(bool success, const QString& message);

private slots:
    void onSliceSliderChanged(int value);
    void onWindowPresetChanged(int index);
    void onExpandAxial();
    void onExpandCoronal();
    void onExpandSagittal();
    void onExpandVolume();

private:
    void setupUI();
    void updateSliceSliders();
    void applyWindowPreset(int index);
    void expandView(int viewIndex);  // -1 = show all, 0 = axial, 1 = coronal, 2 = sagittal, 3 = volume

    SliceViewer* m_axialViewer;
    SliceViewer* m_coronalViewer;
    SliceViewer* m_sagittalViewer;
    VolumeViewer* m_volumeViewer;

    QGroupBox* m_axialGroup;
    QGroupBox* m_coronalGroup;
    QGroupBox* m_sagittalGroup;
    QGroupBox* m_volumeGroup;

    QPushButton* m_axialExpandBtn;
    QPushButton* m_coronalExpandBtn;
    QPushButton* m_sagittalExpandBtn;
    QPushButton* m_volumeExpandBtn;

    QSlider* m_axialSlider;
    QSlider* m_coronalSlider;
    QSlider* m_sagittalSlider;

    QLabel* m_axialLabel;
    QLabel* m_coronalLabel;
    QLabel* m_sagittalLabel;

    QComboBox* m_windowPresetCombo;
    QGridLayout* m_viewerLayout;

    vtkSmartPointer<vtkImageData> m_imageData;
    QString m_currentFile;

    int m_expandedView;  // -1 = none expanded (show all)
};
