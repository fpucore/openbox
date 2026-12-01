#!/bin/bash

export PATH=/usr/local/bin:/usr/bin:/bin:/usr/local/sbin:/usr/sbin:/sbin

set -e
set -x

[ "${FLOCKER}" != "$0" ] && exec env FLOCKER="$0" flock -en "$0" "$0" "$@" || :

exec > ~/bb-slit.runner-test.log
exec 2>&1

cd ~/bb-slit
git reset --hard
git pull
last=$(cat .last-reg-test || true)
curr=$(git rev-parse --verify HEAD)
[ "$last" == "$curr" ] && exit 0

cd ~/bb-slit.wiki
git reset --hard
git pull


cd ~/bb-slit/test
~/bb-slit/test/regression.py > ~/bb-slit.wiki/tests.tmp.md
cat ~/bb-slit.wiki/tests.tmp.md > ~/bb-slit.wiki/tests.md
rm ~/bb-slit.wiki/tests.tmp.md

cd ~/bb-slit.wiki
git add tests.md
git commit -am 'Update test results'
git push origin master

cd ~/bb-slit
echo "$curr" > .last-reg-test
