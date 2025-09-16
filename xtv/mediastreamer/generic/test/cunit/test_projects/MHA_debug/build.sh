#!/bin/sh

echo "compiling Mediastreamer by using the MSM_MHA component"

cd $PWD/../../../../../../MSM_MHA/build/

echo "./makecomponent.sh -c -t debug -p kddv-sag0101 -e LOCAL_COMPONENTS:=media_services/msm/src/mediastreamer/src  --libs-destination /mnt/ms/MHA_libs"

./makecomponent.sh -c -t debug -p kddv-sag0101 -e "LOCAL_COMPONENTS:=media_services/msm/src/mediastreamer/src " --libs-destination "/mnt/ms/MHA_libs"

