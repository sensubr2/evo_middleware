#!/bin/bash
# script that creates baseline

VIEWNAME=`cleartool lsview -s -cview`
if [[ $VIEWNAME == "" ]] ; then
    echo "This script Should run from a view."
    exit 0
fi

source /view/$VIEWNAME/vobs/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/cunit/test_projects/scripts/common.sh

echo "This script will clean ms .o files from the compilation directory"
echo "currently it works only for GPVR and UPC test projects"

project_name=$1



#select the correct path
if [[ "$project_name" == *GPVR* ]] ; then
    ms_dir_path="debug/SKYD_PACE866S_BCM7335_LNUX_01/LittleEndian/debug/components/media_services/msm/src/mediastreamer"
elif [[ "$project_name" == *UPC* ]] ; then
    ms_dir_path="UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/components/media_services/msm/src/mediastreamer"
else 
    echo "invalid project"
    exit 1
fi

username=`whoami`

full_path="/mnt/ms/stb_storage/7401_fs/build/$username/cunit/$project_name/$ms_dir_path"
echo "------------------------------------------------------------------------------------------------------------------"
echo "about to remove the folowing directory:"
echo "$full_path"
echo "------------------------------------------------------------------------------------------------------------------"

ReadYOrN "Do you wish to continue? (y/n) " "y"
ans=$?

if [ $ans -eq 1 ] ; then
    echo "rm -rf $full_path"
    rm -rf $full_path
fi




