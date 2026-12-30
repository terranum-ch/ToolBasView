# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

ToolBasView is a wxWidgets desktop app (C++20) to view, query, edit and export **embedded MySQL/MariaDB databases** (MyISAM tables) without a server. It belongs to the ToolMap project (https://github.com/terranum-ch/ToolMap) but is also used on its own. It runs on Windows, macOS and Linux.

## Build

Dependencies come from **Conan 2**: conancenter, plus one GitLab registry for `mariadb-embedded`:

```bash
conan profile detect
conan remote add gitlab-mariadb https://gitlab.com/api/v4/projects/33334856/packages/conan
```

Run from the source folder (use `compiler.cppstd=20` with MSVC):

```bash
conan install . -o "&:unit_test=True" -s compiler.cppstd=gnu20 --build=missing
conan build . -o "&:unit_test=True" -s compiler.cppstd=gnu20      # configure + build (+ bundle fixup on macOS)
cmake --build cmake-build-release --parallel                      # incremental build afterwards
```

- Debug build using the Release binaries of the dependencies: add `-s build_type=Release -s "&:build_type=Debug"` to both `conan` commands.
- `layout()` in `conanfile.py` puts the build in `cmake-build-<build_type>/`, with the Conan generators in its `conan/` subfolder and the executables in `bin/`. Calling CMake directly needs `-DCMAKE_TOOLCHAIN_FILE=cmake-build-release/conan/conan_toolchain.cmake`.
- The versions pinned or overridden in `conanfile.py` (libcurl, pcre2, gtk/pango/wayland on Linux, `boost:without_cobalt`) match the conancenter binaries and follow ToolMap's `conanfile.py`. After changing one, check with `conan graph info .` which binaries become `Missing`.
- `generate()` in `conanfile.py` also copies the runtime files: MariaDB `errmsg.sys` and the PROJ data (into the `.app` bundle on macOS, into `bin/` elsewhere). `DataBase::DBLibraryInit()` expects `errmsg.sys` at that location.
- New source files must be added to `LIB_FILES` in `CMakeLists.txt` (no glob).
- Installers: `cpack -G DragNDrop` (macOS), `-G ZIP` / `-G NSIS` (Windows), `-G DEB` (Linux), from the build folder.

The same tasks exist for Zed in `.zed/tasks.json`.

## Tests

GoogleTest, sources in `test/` (listed in `test/CMakeLists.txt`). Run from `bin/`: on macOS the path to `errmsg.sys` is relative to the working directory.

```bash
cd cmake-build-release/bin && ./UnitTests
./UnitTests --gtest_filter=TestDatabase.DataBaseOpen      # single test
```

The tests use a copy of the sample database `test/data/test_prj`, created again in the build folder (`unit_testing_data`) for each run. They cover `DataBase`, `DataBaseResult`, `QueryListFile`, `GISOgrProvider` `GISDBProvider`, `TableExport`, `ExportXLSX`, `TextImport`, `ChangeColumnType` and `QueryHistoryFile`: the GUI has no tests. Keep logic to be tested out of the wxWidgets controls: the Linux CI has no display.

## Formatting

`.clang-format` (Google-based, 4 spaces, 120 columns) is identical to ToolMap's:

```bash
git ls-files '*.cpp' '*.h' | xargs clang-format -i
```

## Architecture

- **Targets**: `ToolBasView_lib` (static, almost all of `src/`) is linked by both the app and `UnitTests`. Only `toolbasapp.cpp`, `toolbaseframe.cpp` and `toolbarbitmaps.cpp` are compiled into the executable alone, so tests cannot use them, nor library code that needs `Bitmaps` (`querylisttree.cpp`, `frameabout.cpp`).
- **`TBVFrame`** (`toolbaseframe.cpp`) is the main window and the controller. It owns the single `DataBase`, the wxAUI panes (`main` grid, `toc` tables, `query`, `log`, `querylist`) and the menu and button handlers. Dialogs and `Results_DLG` windows receive a pointer to that `DataBase`.
- **`DataBase`** (`database.cpp`) wraps the embedded MariaDB C API. Constraints to keep in mind:
  - A database is a folder; its parent folder is the server `datadir`. The library is initialized once with that `datadir`, so opening a database located in another parent folder fails until the program is restarted.
  - One connection and one current result set (`m_MySQLRes`): a new query is refused until the previous results are cleared. After `DataBaseQuery()`, call `DataBaseClearResults()` once the results are read (`DataBaseGetResults()` already does it). Use `DataBaseQueryNoResults()` for statements without results.
  - A query may contain multiple statements: the first result set is kept and an error in any statement makes the query fail (the previous statements were executed).
  - Use `DataBase::DataBaseQuoteName()` for table and column names in queries.
  - `EMBEDDED_LIBRARY` must be defined, otherwise `mysql.h` renames the C API functions.
- **`DataBaseResult`** gives typed access by row and column (text, number, `OGRGeometry`) to a result set. `DataBase::DataBaseGetResults(DataBaseResult*)` transfers the ownership of the results: they can be kept while other queries run.
- **`gisdataprovider.cpp`**: spatial import and search. `GISOgrProvider` reads shapefiles with GDAL/OGR, `GISDBProvider` reads and writes geometries in the database. Features go from one to the other as WKT, in batches (see `TBVFrame::OnSpatialDataAdd`). MariaDB only accepts the exact geometry type of the `OBJECT_GEOMETRY` column, in 2D (`generic_lines` is LINESTRING, the point tables of ToolMap are POINT, but MULTIPOINT in projects older than 2022): `GISSetOutputType()` makes the reader convert the geometries.
- **Import and export**: `TableExport` (CSV files, SQL dump), `ExportXLSX()` (query results, with the GDAL XLSX driver) and `TextImport` (SQL scripts, tab separated files) contain the logic without any GUI. Use `DataBase::DataBaseQuoteValue()` for text values in queries.
- **User data**: query history and query list are saved as `toolbasview_history.txt` and `toolbasview_querylist.txt` in the user's documents folder.
- **Icons** are SVG strings in `toolbarbitmaps.cpp`, recoloured by the caller for dark mode.
- **UI layouts** were designed in wxFormBuilder (`resources/ui/*.fbp`) and the generated code is pasted into the `.cpp` files: when changing a layout in the code, update the `.fbp` too.

## Versioning

Major and minor versions are set in `CMakeLists.txt`; the patch number is the git commit count (`build/cmake/version.cmake`, which generates `version.h`). `build/custominfo.plist` (macOS) is filled with the version by CMake. Release notes go in `changelog.md`.
