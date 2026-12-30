#!/bin/sh
# Installed as /usr/bin/toolbasview by the DEB package (see build/cmake/create_installer.cmake).
APP_DIR=/usr/lib/toolbasview

# PROJ data are beside the program
export PROJ_DATA="$APP_DIR"
# fontconfig is linked statically: its default path is the one of the Conan package
export FONTCONFIG_PATH="${FONTCONFIG_PATH:-/etc/fonts}"

exec "$APP_DIR/ToolBasView" "$@"
