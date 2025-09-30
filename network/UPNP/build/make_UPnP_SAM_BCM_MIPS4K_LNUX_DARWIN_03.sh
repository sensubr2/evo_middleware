#!/bin/sh

#MODE = debug or release
MODE=$1
path=$(pwd)

function compil_on_platform
{
make  NDS_PROJECT:=fusion2_upnp NDS_BUILD_ROOT:=$path/SAM_BCM_MIPS4K_LNUX_DARWIN_03/$1 NDS_PLATFORM:=SAM_BCM_MIPS4K_LNUX_DARWIN_03 NDS_BUILD_TYPE:=$1 NDS_BOOT_PROCESS:=SCD_Process NDS_PLATFORM_ENDIAN=BigEndian 2>&1 | tee out7401
}

case $MODE in
    debug)
	echo "----debug mode compilation----"
	compil_on_platform debug
	;;
	
    release)
	echo "----release mode compilation----"
	compil_on_platform release
	;;
    *)
	echo "--- please specify 'debug' or 'release' ---"
	;;
esac