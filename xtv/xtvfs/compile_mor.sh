# 
echo =======================================================
echo  COMMAND=$0 $1 $2 $3 $4 $5 
ERR=0
INIT=0
DEST_NUM=0

if [ $# -lt 2 ]
	then
		ERR=1
fi

if [ $# -gt 2 ]
	then
	case "$3" in
		clean)
		   ;;
		BE)
		   ;;
		init)
			ERR=1
		   ;;
		*)
			DEST_NUM=1
	esac
fi

if [ $# -gt 3 ]
	then
	case "$4" in
		init)
			if [ $DEST_NUM -eq 0 ]
				then
				ERR=1
			fi
		   ;;
		*)
			DEST_NUM=1
	esac
fi

if [ $# -gt 4 ]
	then
	case "$5" in
		init)
			INIT=1
		   ;;
		*)
			ERR=1
	esac
fi


if [ $ERR -eq 1 ]
then
	echo Usage: "$0 <Build_type> <Platform> [clean | BE] [destination] [init]"
	echo "<Build_type> = debug | release | release_dbg"
	echo "<Platform> = build platform, i.e. vtppb1"
	echo "clean: adding clean will clean previous build"
	echo "Destination: copy xtvfs_process to sub-folder destination in //homenet/mnt/ms/stb_storage/7401_fs/build/"
	echo "init: adding init at end will cause copy of groups and suites to destination"
	echo "If hda or 512 disk compilation needed please use explicit cunit and format compilation scripts."
	echo Examples:
	echo	$0 debug vtppb1
	echo	$0 release gtpkb1
	echo	$0 debug vtppb1 clean
	echo	$0 debug vtppb1 dshavit
	echo	$0 debug vtppb1 dshavit init
	echo	$0 debug vtppb1 BE dshavit
	echo =======================================================
	exit
fi
echo "----------- Compile xtvfs cunit ------------------"
./compile_mor_cunit.sh $1 $2 $3 $4 $5
if [ $? != 0 ]
then
	echo "!!!!!!!!!!!!!!!  Cunit compilation failed, abort  !!!!!!!!!!!!!!!"
	echo =======================================================
	exit 1
fi
echo "----------- Compile xtvfs cunit succeded ------------------"

echo "---------- Compile xtvfs_format ------------------"
./compile_mor_xtvfs_format.sh $1 $2 $3 $4
if [ $? != 0 ]
then
	echo "!!!!!!!!!!!!!!!  xtvfs_format compilation failed  !!!!!!!!!!!!!!!"
	exit 1
fi
echo "----------- Compile xtvfs_format succeded ------------------"
echo =======================================================
