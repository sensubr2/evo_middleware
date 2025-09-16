
BUILD_ROOT=/mnt/ms/stb_storage/7401_fs/build/`whoami`/$1

if [[ $1 == "" ]] ; then
    echo "you should give a directory name for the build result (under $BUILD_ROOT)"
    exit 0
fi

CURR_DIR=`pwd`
cd /view/`cleartool lsview -cview | awk '{print $2}'`/vobs/CMS_INTEGRATION/msa/build

./makecomponent.sh -b $BUILD_ROOT -p CANALD-KAON7424-01 -e "LOCAL_CONFIG_PROFILE=\"disable_DRM_for_recording\" --cfg_stream=msl_streams_CI_GPVR_TIG_Generated.cfg --cfg_avds=msl_avds_upc.cfg  --python NDS_BUILD_TYPE_DEFAULT=debug DIAG_ENABLE_ALL_LEVELS=YES --copy-automation"

if [ $? -eq 0 ] ; then
echo "BUILD PASSS"
else
echo "BUILD FAILED !!!!!"
exit 1
fi

#patches
cd $BUILD_ROOT/CANALD_KAONCO1200S_BCM7424_LNUX_01/LittleEndian
sed "s/TYPE=4/TYPE=1/" -i fs/NDS/config/spm.cfg

cd $CURR_DIR