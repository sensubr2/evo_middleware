#!/bin/sh

echo compiling...
mkdir -p decoder-c-robust/bin
cd decoder-c-robust/gccLinux
make clean
make all
cd ../..
echo ... done

unset _CLASSPATH
