import os

from conan import ConanFile
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain
from conan.tools.files import copy

required_conan_version = ">=2.0"


class ToolbasView(ConanFile):
    name = "toolbasview"
    settings = "os", "compiler", "build_type", "arch"

    options = {"unit_test": [True, False]}
    default_options = {"unit_test": False}

    # Same versions and options as ToolMap: these are the configurations for
    # which conancenter and the terranum-conan GitLab registry publish binaries
    # (static libraries, Release).

    def requirements(self):
        self.requires("wxwidgets/3.3.4")
        self.requires("mariadb-embedded/11.4.14@terranum-conan/stable")
        self.requires("gdal/3.13.3")
        # GEOS is also used directly, PROJ for its data files: same versions as
        # gdal/3.13.3.
        self.requires("geos/3.12.0")
        self.requires("proj/9.3.1")
        # libcurl is used directly (about box) and must be the one GDAL and
        # wxWidgets use. Pinned to the version of the conancenter binaries.
        self.requires("libcurl/8.23.0", force=True)
        # wxWidgets (and glib on Linux) from conancenter are built with
        # pcre2/10.42 while mariadb-embedded asks for pcre2/10.49.
        self.requires("pcre2/10.42", override=True)

        if self.settings.os == "Linux":
            # Versions (and gtk recipe revision) used by the conancenter
            # binaries of wxwidgets/3.3.4: newer ones would rebuild gtk and wx.
            self.requires("gtk/3.24.51#aeb1ddb4060af7179dd61c5070d829a4", override=True)
            self.requires("pango/1.57.0", override=True)
            self.requires("wayland/1.24.0", override=True)
        if self.options.unit_test:
            self.requires("gtest/1.18.0")

    def configure(self):
        # Boost.Cobalt is enabled by default with C++20, but the conancenter
        # binaries of boost (needed by arrow, needed by gdal) are built without.
        self.options["boost"].without_cobalt = True
        if self.settings.os == "Linux":
            # gdal and libblkid (from libmount, used by glib) both define a
            # global `crc32c` symbol: linking both as static libraries fails.
            self.options["libmount"].shared = True

    def layout(self):
        # One build folder per configuration (CLion convention):
        # cmake-build-release, cmake-build-debug, cmake-build-relwithdebinfo...
        # The executables and runtime files end up in <build folder>/bin.
        build = f"cmake-build-{str(self.settings.build_type).lower()}"
        self.folders.build = build
        self.folders.generators = os.path.join(build, "conan")

    def generate(self):
        tc = CMakeToolchain(self)
        tc.cache_variables["USE_UNITTEST"] = bool(self.options.unit_test)
        tc.generate()
        CMakeDeps(self).generate()
        self._copy_runtime_files()

    def _copy_runtime_files(self):
        """Replaces the Conan 1 imports(): copies the files needed at runtime
        into the build folder (shared libraries, MariaDB error messages and
        PROJ data)."""
        bin_dir = os.path.join(self.build_folder, "bin")
        is_macos = self.settings.os == "Macos"
        bundle = os.path.join(bin_dir, "ToolBasView.app", "Contents")

        # shared libraries (only if some dependencies are built as shared)
        for dep in self.dependencies.host.values():
            if not dep.options.get_safe("shared"):
                continue
            for bindir in dep.cpp_info.bindirs:
                copy(self, "*.dll", bindir, bin_dir, keep_path=False)
            for libdir in dep.cpp_info.libdirs:
                copy(self, "*.dylib", libdir, bin_dir, keep_path=False)
                if self.settings.os == "Linux":
                    copy(self, "*.so*", libdir, bin_dir, keep_path=False)

        # MariaDB error messages (path used by DataBase::DBLibraryInit())
        mariadb = self.dependencies["mariadb-embedded"].package_folder
        copy(self, "errmsg.sys", os.path.join(mariadb, "share", "english"),
             os.path.join(bundle if is_macos else bin_dir, "mysql"))

        # PROJ data (proj.db, ...)
        proj_res = os.path.join(self.dependencies["proj"].package_folder, "res")
        copy(self, "*", proj_res, os.path.join(bundle, "share", "proj") if is_macos else bin_dir)

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        if self.settings.os == "Macos":
            # fixup_bundle(): copies the dylibs into the application bundle. Not
            # cmake.install(), whose --prefix would be the source folder: the
            # prefix is set to the build folder in CMakeLists.txt.
            self.run(f'cmake --install "{self.build_folder}"')
