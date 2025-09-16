#####################################################
# compile.sh uses some parameters for internal use, 
# first paramter will be the destination directory
# second and third parameters are optional 
# the rest of the parameters are passed on to cunit.sh
#####################################################

if [ $# -eq 0  ]
then
	echo "Usage: $0 <build type> <destination> [clean | [ [init] [2disks] [VS=_vs8] ]" 
	echo "build type: debug or release"
	echo "Destination: xtvfs_process.exe will be copied to this path."
	echo "init: copy suites, groups and all needed files to destination."
	echo "2disks: Compile with 2 disks support. (Using XTVSER_FEATURE_HDD_EXTENDER & XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY definitions) "
	echo "usafe: unsafe remove feature.(Using XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT  definitions) "
	echo "VS=_vs8: Use this when you compile with Win7 machine"
	echo "You can add in the end another parameters that will be passed directly to ./scripts/cunit.sh"
	exit
fi

#need to save paramters needed for compile.sh before using "shift" command
dest=$2
init=""
two_disks=""
unsafe=""

case "$1" in
    debug)
	   BUILD_TYPE=debug
	   ;;
    release)
	   BUILD_TYPE=nondebug
	   ;;
    *)
    echo "Unknown build type: $1"
    exit
esac

if [ $2 = "clean" ]
then
	rm -r ./build_artifacts/orchid/$BUILD_TYPE/nwnp/*
	exit
fi

#shift the build type & destination
shift 2

if [ $1 = "init" ]
	then
	init="init"
	shift 1
fi
if [ $1 = "2disks" ]
	then
	#Here we turn on the external disk definition in order to support 2 disks and also the Foxtel
	#definition in order to compile connection managaer (this is the only opportunity to check foxtel).
	two_disks=":XTVSER_FEATURE_HDD_EXTENDER:XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY"
	shift 1
fi
if [ $1 = "unsafe" ]
        then
	#unsafe remove support
	unsafe=":XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT"
	shift 1
fi
echo "./scripts/cunit.sh $BUILD_TYPE nwnp xtvfs orchid CODE_DEF=XTVSER_FEATURE_SUPPORT_4K_DRIVE:XTVSER_CONFIG_MW_OPENTV:XTVSER_FEATURE_XTVFS_TEST_SUPPORT:XTVSER_FEATURE_XTVFS_REAL_DISK_ENABLE:XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH:GMS_IN_COMPONENT_MODE:XDEBUG_STANDALONE$two_disks DT=_d2s_only XDEBUG_STA=on $*"
./scripts/cunit.sh $BUILD_TYPE nwnp xtvfs orchid CODE_DEF=XTVSER_FEATURE_SUPPORT_4K_DRIVE:XTVSER_CONFIG_MW_OPENTV:XTVSER_FEATURE_XTVFS_TEST_SUPPORT:XTVSER_FEATURE_XTVFS_REAL_DISK_ENABLE:XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH:GMS_IN_COMPONENT_MODE:XDEBUG_STANDALONE$two_disks DT=_d2s_only XDEBUG_STA=on $*

if [ $# -ge 0 ] 
	then
	cp ./build_artifacts/orchid/$BUILD_TYPE/nwnp/fs/NDS/bin/xtvfs_process.exe $dest/.
	if [ x$init = "xinit" ] 
		then
			mkdir $dest/groups
			mkdir $dest/suites
			cp ./NWNP/nds/tools/CUnit-2.1-0/share/CUnit-Run.* $dest/.
			cp ./NWNP/nds/tools/CUnit-2.1-0/share/CUnit-List.* $dest/.
			cp ./NWNP/nds/xtvser/xtvfs/test/cunit/groups/*.grp $dest/groups/.
			cp ./NWNP/nds/xtvser/xtvfs/test/cunit/suites/*.sut $dest/suites/.
			cp ./NWNP/nds/xtvser/xtvfs/test/cunit/scripts/*.* $dest/.
		fi
fi
