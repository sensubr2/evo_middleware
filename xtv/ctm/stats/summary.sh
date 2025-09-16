#!/bin/sh

./listfiles.sh $1 f.txt
./tests.sh f.txt tests.txt
./fit.sh f.txt fit.txt
./code.sh f.txt tests.txt fit.txt code.txt

echo Code: `./loc.sh code.txt`
echo Tests: `./loc.sh tests.txt`
echo FIT: `./loc.sh fit.txt`
echo Total: `./loc.sh f.txt`
echo Unit tests: `cat tests.txt | xargs cat | grep BMOCK_TEST | wc -l`