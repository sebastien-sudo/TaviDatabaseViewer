#include <QApplication>
#include <QSurfaceFormat>
#include <QVTKOpenGLNativeWidget.h>
#include "MainWindow.h"

int main(int argc, char* argv[])
{
    // IMPORTANT: Set OpenGL format before QApplication
    QSurfaceFormat format = QVTKOpenGLNativeWidget::defaultFormat();
    format.setSamples(0);  // Disable multisampling for better compatibility
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);
    app.setApplicationName("CT Database Viewer");
    app.setStyle("Fusion");

    MainWindow window;
    window.setWindowTitle("TAVI Database Viewer");
    window.resize(1400, 900);
    window.show();

    return app.exec();
}
