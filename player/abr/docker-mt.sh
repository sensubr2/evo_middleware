#!/bin/bash

if [ -z ${BUILD_FLAVOUR+x} ]; then
    export BUILD_FLAVOUR="default_opts"
fi
# Helper script that runs MockTests inside a container 
exec ./docker-enter.sh "cd test/MockTests && ../../buildroot/$BUILD_FLAVOUR/test/MockTests/MockTests $@"
