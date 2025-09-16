#!/bin/sh

cat $1 | grep -v -f $2 f.txt | grep -v -f $3 > $4