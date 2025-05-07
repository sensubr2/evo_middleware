#!/bin/sh

echo compiling...
mkdir -p decoder-c/bin
cd decoder-c/gccLinux
make clean
make all
cd ../..
echo ... done

unset _CLASSPATH
