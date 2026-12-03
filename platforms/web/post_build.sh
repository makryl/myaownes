#!/bin/bash

set -e

CUR_DIR="$(dirname "$0")"
ROOT_DIR=$CUR_DIR/../..
BUILD_DIR=$1

ICON=$ROOT_DIR/res/icon.png
PAGES_DIR=$BUILD_DIR/pages

# Embed resources
(base64 -w 0 $BUILD_DIR/index.html; echo; \
  base64 -w 0 $ROOT_DIR/res/ui_default.png; echo; \
  base64 -w 0 $ROOT_DIR/res/ui_sans.png; echo; \
  base64 -w 0 $ROOT_DIR/res/ui_fantasy.png; echo; \
  base64 -w 0 $ROOT_DIR/res/ui_scifi.png) | \
  awk 'NR==1{b1=$0;next} NR==2{b2=$0;next} NR==3{b3=$0;next} NR==4{b4=$0;next} NR==5{b5=$0;next} {gsub(/%%HTML%%/,b1); gsub(/%%ATLAS0%%/,b2); gsub(/%%ATLAS1%%/,b3); gsub(/%%ATLAS2%%/,b4); gsub(/%%ATLAS3%%/,b5); print}' - $CUR_DIR/embed.html > $BUILD_DIR/embed.html

# Additional files
cp $ROOT_DIR/LICENSE.txt $BUILD_DIR/
cp $ROOT_DIR/README.md $BUILD_DIR/
cp $CUR_DIR/embed.js $BUILD_DIR/

# Pages
mkdir -p $PAGES_DIR
cp $BUILD_DIR/index.html $PAGES_DIR/
cp $BUILD_DIR/embed.html $PAGES_DIR/
cp $CUR_DIR/manifest.json $PAGES_DIR/

# Icons
convert $ICON -filter Lanczos -define icon:auto-resize=48,32,16 $PAGES_DIR/favicon.ico
convert $ICON -filter Lanczos -resize 180x180 -strip $PAGES_DIR/apple-touch-icon.png
convert $ICON -filter Lanczos -resize 192x192 -strip $PAGES_DIR/icon-192.png
convert $ICON -filter Lanczos -resize 512x512 -strip $PAGES_DIR/icon-512.png
