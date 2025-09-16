BUILD_ROOT=/mnt/ms/stb_storage/7401_fs/build/`whoami`/$1
MOUNT_BUILD_ROOT=10.63.7.58:/ms/stb_storage/7401_fs/build/`whoami`/$1
PLATFROM=VIDEOGW-BCM7425-01
PLATFROM_N_ENDIAN="REF_BCM97425_BCM7425_LNUX_01/LittleEndian"
AUTO_SCRIPTS=automation/scripts/
CERBERUS_BUILD_DIR=automation/cerberus/CerberusClient/
FUSIONOS_KERNEL_PATH=/view/`cleartool lsview -short -cview`/vobs/FUSIONOS_7/BLD_REF_BCM97425_BCM7425_LNUX_01/platform_cfg/linux/LittleEndian/debug/BootImage/vmlinuz-initrd-7425b0
LOGNUM=
EXTRA_LOG=""
CLIENT_LOG="gw"

# default STB and Test params
# MSL_0240P_WP2554_DLNA_Live.ini
TEST=MSL_0241P_WP2555_DLNA_Playback.ini
GW_IP="10.63.116.66"
STB_KERNEL_PATH=/tftpboot/ird-kernels/mtanami/DLNA/vmlinuz

usage()
{
    echo "Usage: $0 <build_result_folder> [-test <wanted_test> -ip <stb_ip> -stb_kernel_path <stb_kernel_path>]"
    echo "defualt test is $TEST. default ip is $GW_IP, default stb_kernel_path is $STB_KERNEL_PATH"
    exit 0
}

reboot_stb () 
{
    echo "******* Reboot STB ***********"
    host=$1
    port=$2
    set +e
    ( echo open ${host} ${port}
    sleep 1
    echo "root"
    echo -e "\r"
    sleep 1
    echo "reboot -f"
    echo -e "\r"
    sleep 1
    echo exit) | telnet
    set -e
}

mount_stb ()
{
    host=$1
    port=$2
    CMD_LINE=$3
    lognum=$4

   cmd=$(cat<<EOF
mkdir /host; 
mount -t nfs -o nolock,rw \
${MOUNT_BUILD_ROOT}/${PLATFROM_N_ENDIAN} \
/host;
echo /host/core.%p > /proc/sys/kernel/core_pattern;
export LD_LIBRARY_PATH=/host/drivers/nds/lib/:/host/drivers/cdi/lib/:/host/drivers/cdi/xwifi/lib/ ;
export FUSION_SGW_SERVER_ADDRESS="10.63.116.122";
export FUSION_SGW_SERVER_PORT="5004";
/host/fs/NDS/bin/nohup /host/scripts/start.sh $CMD_LINE > /host/gw_${CLIENT_LOG}_`date "+%Y-%m-%d_%H-%M-%S"`_${lognum}.log;
    EOF
    )
    set +e
    ( echo open ${host} ${port}
    sleep 1
    echo "root"
    echo -e "\r"
    sleep 1
    echo ${cmd}
    sleep 5
    echo -e "\r"
    sleep 1
    echo exit) | telnet
    set -e
}


restart_stbs() {

   # gateway
   reboot_stb ${GW_IP} "23"

   echo "wait for 20 seconds"
   sleep 20

   mount_stb ${GW_IP} "23" "FORMAT FORMAT_FLASH ANNEX_B CDI_TRACKER" $LOGNUM
}

#MAIN 

if [[ $1 == "" ]] ; then
    usage
fi
# skip build_result_folder
shift
# get optional parameters
while [ $# -gt 0 ] ; do
    case $1 in
	-test)
	    shift
	    TEST=$1
	    shift
	    ;;
	-ip)
	    shift
	    IP=$1
	    shift
	    ;;
	-stb_kernel_path)
	    shift
	    STB_KERNEL_PATH=$1
	    shift
	    ;;
	*)
	    usage
    esac
done
echo "Test is $TEST, IP is $GW_IP, STB_KERNEL_PATH is $STB_KERNEL_PATH"

echo "copy the kernel in the current view to the STB kernel path"
echo "rm ${STB_KERNEL_PATH}"
rm -f ${STB_KERNEL_PATH}
echo "cp ${FUSIONOS_KERNEL_PATH} ${STB_KERNEL_PATH}"
cp ${FUSIONOS_KERNEL_PATH} ${STB_KERNEL_PATH}

sed -i 's#CLEANUP_STREAMING_FILES=.*#CLEANUP_STREAMING_FILES=FALSE#' ${BUILD_ROOT}/${CERBERUS_BUILD_DIR}cerberus.ini

#reboot & mounting the version
restart_stbs

echo "sed -i 's/drm_no_encryption_flag=.*/drm_no_encryption_flag=true/' ${BUILD_ROOT}/${PLATFROM_N_ENDIAN}/fs/NDS/config/systemcommon.cfg"
sed -i 's/drm_no_encryption_flag=.*/drm_no_encryption_flag=true/' ${BUILD_ROOT}/${PLATFROM_N_ENDIAN}/fs/NDS/config/systemcommon.cfg

echo "Rmoving transcoding cfg and exit_requested.testdone.txt files"
rm -f ${BUILD_ROOT}/${PLATFROM_N_ENDIAN}/exit_requested.testdone.txt
echo "Transcoding cfg and exit_requested.testdone.txt files removed"

echo "running test"
echo ""
cd ${BUILD_ROOT}/${AUTO_SCRIPTS}
rm -f TRANSCODING_CLIENT.*
./run_test2.sh -p ${PLATFROM} -l `pwd` -m ${BUILD_ROOT}/${PLATFROM_N_ENDIAN}/ -i ${TEST} -g ${GW_IP}
cd -

