#!/bin/sh
./mediastreamer_process $* | tee mediastreamer_process.log | grep -i " test \|mscunit\|MS_API-"
