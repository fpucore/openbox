#!/bin/bash
VERSION="5.0"

cat > "${PROJECT_SOURCE_DIR:-.}/version.h" <<EOF
#ifndef VERSION_H
#define VERSION_H
#define BB_SLIT_VERSION "$VERSION"
#endif
EOF
