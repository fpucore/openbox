#!/bin/bash

echo -e '\033kTerminal\033\\'

echo "" > ../../bb-slit.wiki/screenshots.md

for f in ../themes/*bb-slitrc
do
  reset
  echo $f
  name=$(basename -s .bb-slitrc $f)
  ( ( sleep 1 ; import -window bb-slit ../../bb-slit.wiki/screenshots/${name}.png ; echo "Screenshot taken for ${name}!" ) &)
  ../build/bb-slit -c $f
  sleep 1
  echo -e "### [${name}](https://gitlab.com/o9000/bb-slit/blob/master/themes/$(basename $f))\n" >> ../../bb-slit.wiki/screenshots.md
  echo -e "![${name}](https://gitlab.com/o9000/bb-slit/wikis/screenshots/${name}.png)\n" >> ../../bb-slit.wiki/screenshots.md
done
