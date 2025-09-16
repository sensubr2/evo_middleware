#####################################################
## compile-NWNP.sh 
##	Module: XTVFS testing on the PC
##  Description: builds xtvfs_process for PC. 
##	Location: xtvfs folder
##	See Usage below for parameters
##	Updated: July 2014 D. Shavit
#####################################################

#need to save parameters needed for compile.sh before using "shift" command
ERR=0
MOREDEFS=
CLEAN=
DEST_EXIST=0
DEST=
DISK3TB=
ARGS=
init=xxxx
CALLING=

if [ $# -gt 8 ]
	then
		ERR=1
fi
if [ $# -le 1 ]
	then
		ERR=1
fi

case "$1" in
    debug)
	   BUILD_TYPE=debug
	   ;;
    release)
	   BUILD_TYPE=nondebug
	   ;;
    release_dbg)
	   ERR=1
	   ;;
    help)
	   ERR=1
		CALLING=$2
	   ;;
    *)
		ERR=1
esac

#Shift the type
shift 1

while (( "$#" )); do
	case "$1" in
		clean)
			CLEAN=clean
		   ;;
		3TB)
			echo "compile > 2 TB"
			DISK3TB=":XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB"
		   ;;
		init)
			init="init"
		   ;;
		VS=_vs8)
			ARGS+=VS=_vs8
			;;
		*)
		if [ x$DEST = "x" ]
		then
			DEST=$1
			DEST_EXIST=1
		else
			echo "ERR: non recognized $1"
			ERR=1
		fi
	esac
	shift 1
done

if [ $ERR -eq 1 ]
then
	echo
	echo
	echo "Usage: $0 <build_type> [clean] [3TB] [init]"
	echo "Examples:"
	echo "      $CALLING debug "
	echo "      $CALLING release "
	echo "      $CALLING release clean"
	echo "      $CALLING release 3TB"
	echo "      $CALLING debug init"
	echo "      $CALLING debug 3 TB init"
	echo
	exit 1
fi

echo COMMAND=$0 $1 $2 $3 $4 $5 $6 $7

if [ "$CLEAN" = "clean" ]
then
	rm -r ./build_artifacts/orchid/$BUILD_TYPE/nwnp/*
	exit
fi

MOREDEFS+=$DISK3TB
if [ $BUILD_TYPE = nondebug ]
then
	MOREDEFS+=":Xrelease_STANDALONE"
	STA="Xrelease_STA=on"
else
	MOREDEFS+=":XDEBUG_STANDALONE"
	STA="XDEBUG_STA=on"
fi
./scripts/mycunit.sh $BUILD_TYPE nwnp xtvfs orchid CODE_DEF=XTVSER_FEATURE_SUPPORT_4K_DRIVE:XTVSER_CONFIG_MW_OPENTV:XTVSER_FEATURE_XTVFS_TEST_SUPPORT:XTVSER_FEATURE_XTVFS_REAL_DISK_ENABLE:XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK:XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH:GMS_IN_COMPONENT_MODE:$MOREDEFS DT=_d2s_only $STA $ARGS
if [ $# -ge 0 ] 
	then
	echo dest=$DEST
	cp ./build_artifacts/orchid/$BUILD_TYPE/nwnp/fs/NDS/bin/xtvfs_process.exe $DEST/.
	if [ $init = "init" ] 
		then
			echo init=$init
			mkdir $DEST/groups
			mkdir $DEST/suites
			mkdir $dest/output
			cp ./NWNP/nds/tools/CUnit-2.1-0/share/CUnit-Run.* $DEST/output/.
			cp ./NWNP/nds/tools/CUnit-2.1-0/share/CUnit-List.* $DEST/.
			cp ./NWNP/nds/xtvser/xtvfs/test/cunit/groups/*.grp $DEST/groups/.
			cp ./NWNP/nds/xtvser/xtvfs/test/cunit/suites/*.sut $DEST/suites/.
			cp ./NWNP/nds/xtvser/xtvfs/test/cunit/scripts/*.bat $DEST/.
		fi
fi