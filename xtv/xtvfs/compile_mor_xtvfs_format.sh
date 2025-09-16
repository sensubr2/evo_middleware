echo COMMAND=$0 $1 $2 $3 $4
TARGET=$2
ERR=0
BIG=
DEST_NUM=0
DEST=

if [ $# -gt 4 ]
	then
		ERR=1
fi
if [ $# -le 1 ]
	then
		ERR=1
fi

if [ $# -eq 3 ]
then
	case "$3" in
		clean)
			CLEAN=clean
	   break ;;
	   BE)
			BIG="PLATFORM_ENDIAN=BIG"
	   break ;;
		init)
				ERR=1
		   ;;
		*)
			DEST=$3
			DEST_NUM=1 
	esac
fi

if [ $# -eq 4 ]
then
	if [ $DEST_NUM -eq 0 ]
	then
		DEST=$4
		DEST_NUM=1 
	fi
fi


case "$1" in
    debug)
	   BUILD_TYPE=debug
	   ;;
    release)
	   BUILD_TYPE=release
	   ;;
    release_dbg)
	   BUILD_TYPE=release_dbg
	   ;;
    *)
		ERR=1
esac

if [ $ERR -eq 1 ]
then
	echo
	echo
	echo Usage: "$0 <Build_type> <Platform> [clean | BE] [destination]"
	echo "<Build_type> = debug | release | release_dbg"
	echo "<Platform> = build platform, i.e. vtppb1"
	echo "Adding clean will clean previous build"
	echo "Adding BE will set big endian compilation"
	echo "Destination: copy xtvfs_process to sub-folder destination in //homenet/mnt/ms/stb_storage/7401_fs/build/"
	echo Examples:
	echo	$0 debug vtppb1
	echo	$0 release gtpkb1 BE
	echo	$0 release_dbg vtppb1 clean
	echo	$0 debug vtppb1 szak
	echo	$0 release gtpkb1 BE dshavit
	exit 1
fi

COMP=xtvfs
ARGS="NDS_DEFINES+=XTVSER_FEATURE_SUPPORT_4K_DRIVE NDS_PROJECT=xtvfs_format PLATFORM=lnx $BIG "

cd ../../MHC_BUILD/MHC_BuildTree

# The script will craete results in: view>/MHC_BUILD/MHC_BuildTree/build/<platform>/xtvfs_format
# the second "xtv/xtvser/$COMP/XtvfsFormat/src" is needed in order for the MOR make system not to create the epg folder under <view>/MHC_BUILD/MHC_BuildTree/build/<platform>/
./make_mor $BUILD_TYPE $TARGET $CLEAN $ARGS CUNIT=FALSE BUILD_SYSTEM=MOR COMPONENTS_TO_BUILD=xtv/xtvser/$COMP/XtvfsFormat/src xtv/xtvser/$COMP/XtvfsFormat/src APP=xtvfs_format

 if [ $? != 0 ]
then
	echo "!!!!!!!!!!!!!!!  xtvfs_format compilation failed  !!!!!!!!!!!!!!!"
	exit 1
fi
echo "----------- Compile xtvfs_format succeded ------------------"

targ="/mnt/ms/stb_storage/7401_fs/build/$DEST"
build_fmt="../../MHC_BUILD/MHC_BuildTree/build/$2/xtvfs_format/$1"

if [ $DEST_NUM -eq 1 ]
then
	echo "----------- Copy binary file to $targ ------------------"
	cp -u $build_fmt/components/processes/xtvfs_format  $targ
	chmod 777 $targ/xtvfs_format
fi
