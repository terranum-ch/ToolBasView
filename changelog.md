# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Linux: DEB package (Ubuntu 24.04 or newer) added to the releases.

### Changed

- Building with Conan 2: wxWidgets 3.3.4 and GDAL 3.13.3 from conancenter, MariaDB embedded 11.4.14 from the
  terranum-conan GitLab registry. ToolBasView is now compiled in C++20 (needed by GDAL).
- Query results are exported to XLSX instead of XLS.
- CSV files are exported in Unicode (UTF-8) by default, and lines no longer end with a separator.

### Fixed

- Query list: ToolBasView no longer freezes when loading nested categories and no longer loses the queries containing
  tabs or Windows line endings.
- Query list: moving a category onto a query keeps its content, moving a category into itself is refused.
- Importing spatial data: no more crash when the file can't be opened, paths with accents are supported.
- Reading a NULL value as a number no longer crashes.
- Errors are now reported for all the statements when running multiple statements, not only for the first one.
- Tables can be opened when the results of the last query weren't displayed.
- Creating a database in the directory of the opened database works, and failures are reported.
- Trying to open a missing database no longer prevents opening the other ones.
- Supporting reserved words and special characters in table names, and in the directory name of the opened database.
- Importing spatial data adds the data to the table and reports the errors. Geometries are converted to the type of
  the table: 3D to 2D, multi-part geometries split or single ones converted to multi-part.
- Searching spatial data finds the lines and displays the extent of the map.
- CSV export: values containing separators, quotes or line breaks are quoted, characters not supported by the encoding
  no longer remove the cell.
- Dump to clipboard: all the column types are exported, the result can be imported with the SQL file import.
- Importing SQL files: supporting statements on multiple lines, comments and `;` in texts.
- Changing the type of a column keeps its other attributes: NOT NULL, default value, auto increment, comment, etc.
- Deleting tables or data asks for a confirmation and refreshes the list of tables.
- History: queries on multiple lines are no longer split when restarting.
- macOS: the version of the application is the right one.
- Windows installer: adding the Visual C++ libraries, removing the unit tests and the debug symbols.
- Importing TXT files: supporting more than 21 columns, long texts and quotes. The list of tables is refreshed.


## [1.5.266 - 2025-06-27]

### Added

- Adding support for dark mode on Windows 10 and later

### Changed

- Bumping GDAL to 3.10.3
- Bumping wxWidgets to 3.3.0
- Bumping MariaDB to 10.6.22

## [1.5.260 - 2022-12-20]

### Added

- The software version is now displayed in the statusbar
- New about box displaying embedded libraries versions

### Changed

- Moving from MySQL 5.6.51 to MariaDB 10.6.10
- bumping GDAL to 3.5.2
- bumping gtest to 1.12.1
- Using SVG icons instead of bitmaps for the toolbar
- Export button is now working as expected (see #2)
- Using new application logo (SVG too).

### Removed

- Removing MySQL logo from the main UI


## [1.4.225 - 2022-04-10]

### Added

- Conan-based dependency management (www.conan.io)
- CI/CD using Github actions
- a changelog file
- build instructions 

### Changed

- migration of unit tests in Google Test
- a lot of code cleaning
- Removing old Cmake files
- MySQL updated to version 5.6.51
- updating the readme file

### Fixed

