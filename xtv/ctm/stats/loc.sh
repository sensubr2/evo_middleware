#!/bin/sh

cat $1 | xargs cat | wc -l 