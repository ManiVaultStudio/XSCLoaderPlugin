# XSCLoaderPlugin

A ManiVault loader for cross-species comparison data. It imports tabular CSV data as point or cluster datasets, supports species metadata tables, and reads reference-tree JSON into the custom `XSCTree` data type. The repository includes example metadata, reference trees, and a ManiVault project under [`exampleData/`](exampleData/).

## Import behavior

CSV import inspects the header and values, then presents an import dialog for choosing the intended interpretation and relevant columns. JSON import validates and converts the tree structure before creating an `XSCTree` dataset. The code also contains serialization and dialog support for the CSCBIN representation. Input shape checks and conversion rules are defined in the loader implementation; use the supplied examples as format references.

## Follow the implementation

- [`src/XSCLoaderPlugin.cpp`](src/XSCLoaderPlugin.cpp): file selection, validation, conversion, and dataset creation.
- [`src/InputDialogCSV.cpp`](src/InputDialogCSV.cpp): CSV type and column choices.
- [`src/InputDialogJSON.cpp`](src/InputDialogJSON.cpp): reference-tree import dialog.
- [`src/InputDialogCSCBIN.cpp`](src/InputDialogCSCBIN.cpp): CSCBIN import dialog.
- [`exampleData/`](exampleData/): metadata CSVs, tree JSON, and sample workspace.
- [`CMakeLists.txt`](CMakeLists.txt): build dependencies, including the tree data plugins.

## Build

Build with CMake 3.22+ in a ManiVault development environment with Qt 6 Widgets, WebEngineWidgets, and Concurrent; ManiVault Core, PointData, and ClusterData; `XSCTreeData` and `XSCTreeMetaData`; and QtTooltipKit. The target requests C++17. The two tree library paths can be set with `XSCTREEDATA_LINK_LIBRARY` and `XSCTREEMETADATA_LINK_LIBRARY` if they are outside the default ManiVault install layout.

```powershell
cmake -S . -B build -DManiVault_INSTALL_DIR="C:/Path/To/ManiVault"
cmake --build build --config Release
```
