# TAVI Database Viewer

A VTK/Qt application for viewing CT scans from medical imaging databases.

## Features

- **Patient Browser**: Navigate CoroScan and FullBodyContrast datasets with filtering
- **Three Orthogonal Views**: Axial, Coronal, and Sagittal slice views
- **Slice Navigation**: Mouse wheel scrolling and slider controls
- **Window/Level Presets**: Soft Tissue, Lung, Bone, Brain, Liver, Mediastinum
- **Expand/Collapse Views**: Focus on a single view or see all three
- **Reset View**: Fit slices to viewport with one click

## Requirements

- CMake 3.16+
- Qt 6.x (Core, Widgets)
- VTK 9.x with Qt support
- C++17 compiler

## Building

### Using vcpkg

```bash
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=<vcpkg-root>/scripts/buildsystems/vcpkg.cmake
cmake --build . --config Release
```

### Manual Configuration

```bash
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH="<path-to-Qt>;<path-to-VTK>"
cmake --build . --config Release
```

## Usage

1. Launch `TaviDatabaseViewer.exe`
2. Double-click a patient in the left panel to load their CT scan
3. Use mouse wheel to scroll through slices
4. Select window presets from the dropdown for different tissue visualization
5. Click "Expand" to maximize a single view

### Controls

| Action | Control |
|--------|---------|
| Scroll slices | Mouse wheel |
| Window/Level | Left mouse drag |
| Zoom | Right mouse drag |
| Pan | Middle mouse drag |
| Reset View | View menu or R key |

## Project Structure

```
TaviDatabaseViewer/
├── CMakeLists.txt
└── src/
    ├── main.cpp           # Application entry point
    ├── MainWindow.h/cpp   # Main application window
    ├── PatientBrowser.h/cpp # Patient tree navigation
    ├── CTViewer.h/cpp     # Container for slice viewers
    └── SliceViewer.h/cpp  # VTK-based 2D slice viewer
```

## License

MIT License
