#!/bin/bash

if [ "$AFL_HOME" = "" ]; then
  export AFL_HOME=$HOME/ABR/tools/fuzzing/afl-2.52b/
fi

if [ ! -f "${AFL_HOME}/afl-gcc" ]; then
    echo "Can not find afl-gcc"
    echo "Looked in ${AFL_HOME}"
    echo "Set AFL_HOME to change location"
    exit 1
fi
if [ ! -f "${AFL_HOME}/afl-g++" ]; then
    echo "Can not find afl-g++"
    echo "Looked in ${AFL_HOME}"
    echo "Set AFL_HOME to change location"
    exit 1
fi

export CC="${AFL_HOME}/afl-gcc"
export CXX="${AFL_HOME}/afl-g++"
export ENDIAN ?= LITTLE

# build unittests
make buildFuzzingTool
RC=$?
if [ $RC -ne 0 ]; then
  echo "Building fuzzing tools failed"
  exit $RC
fi
echo "Now run afl-fuzz with each fuzzing binary in $PWD/buildroot/fuzzing_opts/tools/fuzzing/src/ to test them"
