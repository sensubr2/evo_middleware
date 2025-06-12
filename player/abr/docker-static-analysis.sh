#!/bin/bash

# Helper script that runs ABRE main-build.sh inside a docker container
exec ./docker-enter.sh "cppcheck src -I inc -I src/inc -i src/inc/pugixml.cpp --inline-suppr --platform=unix32 --std=c++03 --inconclusive --enable=style -DABR_NO_BOOST -DABR_ENABLE_HLS_M3U8_SUPPORT -DABR_ENABLE_DASH_MPD_SUPPORT -DABR_USE_PUGI_XML -DABR_USE_STREAM_FLAGS -DIS_LITTLE_ENDIAN -D_GNUC_ 2> cppCheck.out"
