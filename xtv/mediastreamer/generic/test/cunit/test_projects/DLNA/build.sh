
BUILD_ROOT=/mnt/ms/stb_storage/7401_fs/build/`whoami`/$1

if [[ $1 == "" ]] ; then
    echo "you should give a directory name for the build result (under $BUILD_ROOT)"
    exit 0
fi

CURR_DIR=`pwd`
cd /view/`cleartool lsview -cview | awk '{print $2}'`/vobs/CMS_INTEGRATION/msa/build

./makecomponent.sh -b $BUILD_ROOT -p VIDEOGW-BCM7425-01 -e "--cfg_stream=msl_streams_CI_Cogeco_TIG_Generated_2.cfg --cfg_avds=msl_avds_upc.cfg NDS_BUILD_TYPE_DEFAULT=debug NDS_OS_BUILD_TYPE=debug NDS_DEFINES:=MSCQ560970 DIAG_ENABLE_ALL_LEVELS=YES --python --copy-automation"

if [ $? -eq 0 ] ; then
echo "BUILD PASSS"
else
echo "BUILD FAILED !!!!!"
exit 1
fi

cd $CURR_DIR