#!/bin/sh

STB_TYPE=$1
HOST_BIN_PATH=$2
if [ $STB_TYPE == "groveland" ] ; then
    VERSION=`cleartool catcs | grep KERN_UPCH_SAMVGW | sed 's/.*_01_\(.*\) -nocheckout/\1/g'`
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
	
	mkdir -p ${BASEPATH_TFTP}/${VERSION}
	cp /view/`cleartool lsview -short -cview`/vobs/FUSIONOS_OUTPUT_DEL_5/KERN_UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/debug/BootImage/bzImage  ${BASEPATH_TFTP}/${VERSION}/.
	chmod 777 ${BASEPATH_TFTP}/${VERSION}/bzImage
    else
	echo "bzImage version ${VERSION} already exists in ${BASEPATH_TFTP}/${VERSION}/bzImage" 
    fi
     
elif [ $STB_TYPE == "pace7335" ] ; then
    VERSION=`cleartool catcs | grep KERN_SKYD_PACE866S_BCM7335 | sed 's/.*_01_\(.*\) -nocheckout/\1/g'`
    BASEPATH_TFTP=/tftpboot/ird-kernels/MediaStreamer/GPVR/vmlinuzByVersion

    if [ ! -f "${BASEPATH_TFTP}/${VERSION}/vmlinuz" ] ; then 
	echo "Copying vmlinuz to ${BASEPATH_TFTP}/${VERSION}/vmlinuz" 
    
	mkdir -p ${BASEPATH_TFTP}/${VERSION}
	cp /view/`cleartool lsview -short -cview`/vobs/FUSIONOS_OUTPUT_DEL_7/KERN_SKYD_PACE866S_BCM7335_LNUX_01/LittleEndian/debug/BootImage/vmlinuz  ${BASEPATH_TFTP}/${VERSION}/.
	chmod 777 ${BASEPATH_TFTP}/${VERSION}/vmlinuz
    else
	echo "vmlinuz version ${VERSION} already exists in ${BASEPATH_TFTP}/${VERSION}/vmlinuz" 
    fi
elif [ $STB_TYPE == "darwin-ams" ] ; then
    VERSION=`cleartool catcs | grep KERN_AMS_BCM_MIPS4K_LNUX_DARWIN | sed 's/.*_01_\(.*\) -nocheckout/\1/g'`
    BASEPATH_TFTP=/tftpboot/ird-kernels/MediaStreamer/darwin_amstrad/vmlinuzByVersion
    
    if [ ! -f "${BASEPATH_TFTP}/${VERSION}/vmlinuz" ] ; then 
	echo "Copying vmlinuz_console to ${BASEPATH_TFTP}/${VERSION}/vmlinuz_console" 
	
	mkdir -p ${BASEPATH_TFTP}/${VERSION}
	cp /view/`cleartool lsview -short -cview`/vobs/FUSIONOS_OUTPUT_DEL_2/KERN_AMS_BCM_MIPS4K_LNUX_DARWIN_01/BigEndian/debug/debug/BootImage/vmlinuz  ${BASEPATH_TFTP}/${VERSION}/vmlinuz_console
	chmod 777 ${BASEPATH_TFTP}/${VERSION}/vmlinuz_console
    else
	echo "vmlinuz_console version ${VERSION} already exists in ${BASEPATH_TFTP}/${VERSION}/vmlinuz_console" 
    fi
elif [ $STB_TYPE == "canald" ] ; then
    BASEPATH_TFTP=/tftpboot/ird-kernels/MediaStreamer/canald/vmlinuzByVersion
    VERSION=`cleartool catcs | grep "BLD_.*KAONCO1200S_BCM7424" | sed 's/.*_01_\(.*\)\s-nocheckout/\1/g'`

    if [ ! -f "${BASEPATH_TFTP}/${VERSION}/vmlinuz" ] ; then 
	echo "Copying vmlinuz to ${BASEPATH_TFTP}/${VERSION}/vmlinuz" 
	
	mkdir -p ${BASEPATH_TFTP}/${VERSION}
	cp /view/`cleartool lsview -short -cview`/vobs/FUSIONOS_8/BLD_CANALD_KAONCO1200S_BCM7424_LNUX_01/platform_cfg/linux/LittleEndian/debug/BootImage/vmlinuz  ${BASEPATH_TFTP}/${VERSION}/vmlinuz
	chmod 777 ${BASEPATH_TFTP}/${VERSION}/vmlinuz
    else
	echo "vmlinuz_console version ${VERSION} already exists in ${BASEPATH_TFTP}/${VERSION}/vmlinuz_console" 
    fi

fi

echo $VERSION > $HOST_BIN_PATH/kernel_and_drivers_version.txt
