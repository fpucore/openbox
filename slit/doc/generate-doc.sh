#!/bin/bash

# You can install md2man with gem install md2man. You need gem and ruby-dev.

set -e
set -x

md2man-roff bb-slit.md > bb-slit.1

cat header.html > manual.html
cat bb-slit.md | sed 's/^# BB-SLIT .*$/# BB-SLIT/g' | md2man-html >> manual.html
cat footer.html >> manual.html

cat header.html > readme.html
cat ../README.md | sed 's|doc/bb-slit.md|manual.html|g' | md2man-html >> readme.html
cat footer.html >> readme.html
