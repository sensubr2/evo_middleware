# !/bin/bash

COMPONENT=$1
CUR_DIR=`pwd`
SHIFT_PARAMS=2
export TARGET=$2


####Exit with help if target and buildtype is not defined.
if [[ -z $COMPONENT ]] && [[ -z $TARGET ]]
then
        echo "--- ./run-CunitTest.sh  <COMPONENT> <TARGET> <ARGS> ---"
        exit
fi

####Take the arguments from command line
shift $SHIFT_PARAMS
export ARGS=$*

TARGET_SH=$(find $(pwd)/projects -name $TARGET -type d -print -quit -follow)
if [ -f $TARGET_SH/target.sh ]; then
echo "executing $TARGET_SH/target.sh........."
. $TARGET_SH/target.sh
else
echo "$TARGET_SH/target.sh.........not found executing default $NDS_ROOT/projects/targets.sh"
. $NDS_ROOT/projects/targets.sh
fi

export TARGET_FOLDER=$TARGET_SH
export PLATFORM_REF=`echo $NDS_PLATFORM| cut -d'=' -f 2`

case "$COMPONENT" in

vws)
    cd ./components/MH_VWS/src/platform/test
    ./make_test_vws.sh $CUR_DIR
    ;;

cloud_sync)
    cd ./components/cloud_sync/test
    ./make_test_cloud_sync.sh $CUR_DIR
    ;;

data_provider)
    cd ./components/data_provider/test
    ./make_test_dp.sh $CUR_DIR
    ;;

ns)
    cd ./components/notification_services/test/
    ./make_test_ns.sh $CUR_DIR
    ;;

mhc_sdlm_client)
    cd ./components/mhc_sdlm_client/test/
    ./make_test_mhc_sdlm_client.sh $CUR_DIR
    ;;

Captrans)
    cd ./components/Captrans/test/
    ./make_test_Captrans.sh $CUR_DIR
    ;;

pvr)
    cd ./components/data_provider/db/pvr/test
    ./make_test_pvr.sh $CUR_DIR
    ;;

*)
    echo C-Unit for "$1" component is not supported

esac

EXIT_STATUS=$?
####Check for exit status of the command. Exit IF the command Fails.
if [[ $EXIT_STATUS != 0 ]]
then
 echo "$COMPONENT CUNIT FAILED.."
 exit $EXIT_STATUS
fi
