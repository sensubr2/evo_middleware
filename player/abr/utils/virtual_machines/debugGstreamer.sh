#!/bin/bash

URL=${1:-http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8}
OUTPUTLOG=${2:-output.log}

make buildGstreamer || exit 1

export G_DEBUG=fatal-criticals
export GST_DEBUG_NO_COLOR=1
export GST_PLUGIN_PATH=${PWD}/buildroot/player_opts/test/GStreamerClient/ndsabrsrc1_0
export LD_LIBRARY_PATH=/${PWD}/buildroot/player_opts/test/GStreamerClient 
gdb --args ${PWD}/buildroot/player_opts/test/GStreamerClient/GstApplication/NdsAbrPlayer -d ${URL} 2> ${OUTPUTLOG}

