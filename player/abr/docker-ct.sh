#!/bin/bash

if [ -z ${BUILD_FLAVOUR+x} ]; then
    export BUILD_FLAVOUR="default_opts"
fi
# Helper script that runs Component Tests inside container 
exec ./docker-enter.sh "cd test/ComponentTests && ../../buildroot/$BUILD_FLAVOUR/test/ComponentTests/ComponentTests $@"
