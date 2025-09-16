#!/bin/sh

grep -i "test\|mock" $1 | grep -v PdlConsoleClient > $2