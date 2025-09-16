#!/bin/sh

find $1 \( -name *.[hc] -o -name *.[hc]pp -o -name *.java \) | \
grep -v stdafx.cpp | grep -v PTH | grep -v opentv.h | grep -v opentvx.h | grep -v xporting.h > $2