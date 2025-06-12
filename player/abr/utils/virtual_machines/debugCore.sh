#!/bin/bash

CORE=${1:-core}

gdb -c ${CORE} -se buildroot/player_opts/test/GStreamerClient/GstApplication/NdsAbrPlayer -s buildroot/player_opts/test/GStreamerClient/libabr.so -s buildroot/player_opts/test/GStreamerClient/ndsabrsrc1_0/libndsabrsrc.so 

