#!/bin/bash
##
# Example install_upnp_test.bash script. This one is built around UPnP.
# (c)2010 NDS Ltd
#
# Authors Sylvain MARTIENNE and Philippe MARTIN
##


VIEW_NAME=`cleartool pwv -s`
#BUILD_DIR=/local/${VIEW_NAME}/${BUILD_TYPE}

NFS_USER=bcm7401
FILE_SERVER=${NFS_USER}@172.21.122.1

NFS_DIR=/vol/stb/${NFS_USER}/users/$(whoami)
TFTP_DIR=/tftpboot/$(whoami)

if [[ "$1" == "skpd-sam0203"  ]]; then
    PLATFORM_SUBDIR=SAM_BCM_MIPS4K_LNUX_DARWIN_03/BigEndian
    KERNEL_PREFIX=hound
elif [[ "$1" == "ams_nxp" ]]; then
    PLATFORM_SUBDIR=AMS_NXP_ARM9_LNUX_DARWIN_03/LittleEndian
    KERNEL_PREFIX=ams_nxp
elif [[ "$1" == "skpd-ams0101" ]]; then
    PLATFORM_SUBDIR=AMS_BCM_MIPS4K_LNUX_DARWIN_01/BigEndian
    KERNEL_PREFIX=ams_bcm
elif [[ "$1" == "pmpv-pac0301" ]]; then
    PLATFORM_SUBDIR=PACE_BCM_MIPS4K_LNUX_GPVR_02/LittleEndian
    KERNEL_PREFIX=gpvr
elif [[ "$1" == "fupd-pac0302" ]]; then
    PLATFORM_SUBDIR=FUSION_PACE865_BCM7335_LNUX_01/LittleEndian
    KERNEL_PREFIX=fupd
elif [[ "$1" == "fupv-pac0302" ]]; then
    PLATFORM_SUBDIR=FUSION_PACE865_BCM7335_LNUX_01/LittleEndian
    KERNEL_PREFIX=fupv
else
    echo "Unkonwn manufacturer: '$1'"
    exit 1
fi

if [ $# -gt 1 ]; then
    BUILD_TYPE=$2
else
    BUILD_TYPE=debug
fi
BUILD_DIR=/local/build/${VIEW_NAME}/${BUILD_TYPE}_$1
PLATFORM_DIR=${BUILD_DIR}/${PLATFORM_SUBDIR}

COMP_TEST_DIR=${NFS_DIR}/UPNP_TEST_${KERNEL_PREFIX}_${BUILD_TYPE}
KERNEL=${COMP_TEST_DIR}/drivers/kernel

BIN_SUBDIR=fs/NDS/bin
REGULAR_BINARY=SCD_Process
set -x
pushd $PLATFORM_DIR

ssh $FILE_SERVER "rm -rf ${COMP_TEST_DIR}"
rsync -r --exclude 'components' * ${FILE_SERVER}:${COMP_TEST_DIR}
ssh $FILE_SERVER "mkdir -p ${TFTP_DIR}"
ssh $FILE_SERVER "cp ${KERNEL} ${TFTP_DIR}/vmlinuz-upnp-${KERNEL_PREFIX}"

popd


