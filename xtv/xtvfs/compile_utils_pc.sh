#####################################################
# compile_utils.sh uses some parameters for internal use, 
# first paramter will be the destination directory
# second parameter is optional 
#####################################################

Usage()
{
	echo Usage:
	echo "./compile_utils.sh <target_folder> <debug|nondebug> <VS=_vs8>"
	echo or
	echo "./compile_utils.sh clean <debug|nondebug>"
}

if [ $# -ge 4 ] 
	then
	Usage
	exit 1
fi

if [ $2 = "debug" ]
then
	XDEBUG_VAR="DT=_d2s_only"
elif [ $2 = "nondebug" ]
then 
	XDEBUG_VAR="DT="
else
	Usage
	exit 1
fi

case "$1" in
    clean)
		echo CLEANING ./build_artifacts/orchid/$2/nwnp/* .....
       rm -f -R ./build_artifacts/orchid/$2/nwnp/*
       exit 0
	   ;;
    *)
	dest=$1 
esac

debug_type=$2

#shift will move the paramter list down by 2 elements
#if there is third element - it will be moved to build_orchid.sh by $* 
shift 2

./scripts/build_orchid.sh $debug_type nwnp $CLEAN LOCAL_COMPONENTS=NWNP/nds/xtvser/xtvfs/xtvfs_utilities CODE_DEF=XTVSER_CONFIG_MW_OPENTV:XTVSER_FEATURE_XTVFS_TEST_SUPPORT:XTVSER_FEATURE_XTVFS_REAL_DISK_ENABLE:XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK:XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH:XTVSER_WINDOWS_ENVIRONMENT:GMS_IN_COMPONENT_MODE $XDEBUG_VAR XDEBUG_STA=on $*
# cp ./build_artifacts/orchid/$debug_type/nwnp/fs/NDS/bin/xtvfs_utils.exe $dest/xtvfs_utils.exe
cp ./build_artifacts/orchid/$debug_type/nwnp/processes/xtvfs/xtvfs_utils.exe $dest/xtvfs_utils.exe

