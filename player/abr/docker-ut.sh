#!/bin/bash

if [ -z ${BUILD_FLAVOUR+x} ]; then
    export BUILD_FLAVOUR="default_opts"
fi
# Helper script that runs Unit Tests inside a container 
exec ./docker-enter.sh "cd test/UnitTests && ../../buildroot/$BUILD_FLAVOUR/test/UnitTests/UnitTests $@"
