#!/bin/sh

VERSION=`cleartool catcs | grep KERN_UPCH_SAM | sed 's/.*_01_\(.*\) -nocheckout/\1/g'`
BASEPATH=/mnt/nfs/ms_groveland/RootFSAndBzImage
BASEPATH_TFTP=/tftpboot/ird-kernels/MediaStreamer/groveland/bzImageByVersion

if [ ! -f "${BASEPATH}/${VERSION}/RootFs/version" ] ; then 
    echo "Extracting version ${VERSION} to ${BASEPATH}/"
    mkdir ~/temp_rootfs
    mkdir -p ${BASEPATH}/${VERSION}/RootFs
    fakeroot -- tar xfz /view/`cleartool lsview -short -cview`/vobs/FUSIONOS_OUTPUT_DEL_5/KERN_UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/debug/BootImage/NFS_Full_RootFS.tar.gz -C ~/temp_rootfs
    cp -r ~/temp_rootfs/* ${BASEPATH}/${VERSION}/RootFs/.
    rm -rf ~/temp_rootfs
else
    echo "RootFS Version ${VERSION} already exists in ${BASEPATH}/${VERSION}/RootFs/"
fi

if [ ! -f "${BASEPATH_TFTP}/${VERSION}/bzImage" ] ; then 
    echo "Copying bzImage to ${BASEPATH_TFTP}/${VERSION}/bzImage" 
    cp /view/`cleartool lsview -short -cview`/vobs/FUSIONOS_OUTPUT_DEL_5/KERN_UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/debug/BootImage/bzImage  ${BASEPATH}/${VERSION}/.
    chmod 777 ${BASEPATH}/${VERSION}/bzImage
    
    mkdir -p ${BASEPATH_TFTP}/${VERSION}
    cp /view/`cleartool lsview -short -cview`/vobs/FUSIONOS_OUTPUT_DEL_5/KERN_UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/debug/BootImage/bzImage  ${BASEPATH_TFTP}/${VERSION}/.
    chmod 777 ${BASEPATH_TFTP}/${VERSION}/bzImage
else
    echo "bzImage version ${VERSION} already exists in ${BASEPATH_TFTP}/${VERSION}/bzImage" 
fi
 