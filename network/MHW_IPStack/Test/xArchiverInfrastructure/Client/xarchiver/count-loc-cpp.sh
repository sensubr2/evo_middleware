#!/bin/bash

for f in $(find -type d); do cd $f; echo -n $f " ";  find . -name \*.h -o -name \*.cpp -o -name \*.c | xargs cat | wc -l; cd - ; done | grep -v " 0$"