#!/bin/sh 

MEM_ANALYZER="NO"
TIMING_ANALYZER="NO"
OUT_DIR=`pwd`/build_out
PLATFORM_TYPE="linux"
LINK_TYPE="dynamic"
CLEAN_OPT="noclean"
FFMPEG_CLEAN="NO"
ENV_CLEAN="NO"
VERSION_TYPE='debug'
HTTP_LIB='nds'
STANDALONE="NO"
ENABLE_TEST_DECODING="NO"
NDS_PARSERS="nds"
FFMPEG_LIB="new"
PARAMS=

while getopts 'l:v:p:o:c:h:n:f:mtsd' option
do
	case "$option" in
	"p")	PLATFORM_TYPE="$OPTARG"  ;;
	"l")	LINK_TYPE="$OPTARG"  ;;
	"v")	VERSION_TYPE="$OPTARG"  ;;
	"o")	OUT_DIR="$OPTARG" ;;
	"c")	CLEAN_OPT="$OPTARG"  ;;
	"h")	HTTP_LIB="$OPTARG"  ;;
	"n")	NDS_PARSERS="$OPTARG"  ;;
	"m")	MEM_ANALYZER="YES"  ;;
	"t")	TIMING_ANALYZER="YES"  ;;
	"s")	STANDALONE="YES"  ;;
	"d")	ENABLE_TEST_DECODING="YES"  ;;
	"f")    FFMPEG_LIB="$OPTARG"  ;;
	*) 		PARAMS=$option ;;
	?)	echo "Bad option specified! Available parameters are: "
		echo "	-v version_type		- version type may be debug (default), release, release_dbg"
		echo "	-l link_type		- link type of FFMPEG libs dynamic (default), static"
		echo "	-c clean_type		 - clean types: all, ffmpeg (default - ffmpeg), env (only fusion env)"
		echo "	-p platform_type	 - platform type may be linux (default),intel, bcm, pace" 
		echo "	-o output_path  	 - output build directory (default build_out)" 
		echo "	-h http_library  	 - http library to be used by ffmpeg (default nds)" 
		echo "	-n nds_parsers 	 	 - nds parsers to be used by ffmpeg (default nds)" 
		echo "	-f ffmpeg_library	 - ffmpeg library to use (default old ffmpeg)" 
		echo "	-m analyse mem usage - analyze memory usage (default off)" 
		echo "	-t analyse timing    - analyze timing (default off)" 
		echo "	-s build AVCU standalone (not in FUSION env ) (default off)" 
		echo "	-d build ffextract test with decoding option (default off)" 
		exit 1
		
		;;
	esac
done

shift `expr $OPTIND - 1`


case "$NDS_PARSERS" in
	"nds")	
		echo "nds parsers is used by ffmpeg"
		;;
	"ffmpeg")	
		echo "ffmpeg parsers is used by ffmpeg"
		;;
	*)	echo "ERROR: Wrong value for http lib argument"
		echo "Enter one of the following values [nds/ffmpeg]"
		exit 1
		;;
esac

case "$HTTP_LIB" in
	"nds")	
		echo "nds http is used by ffmpeg"
		;;
	"ffmpeg")	
		echo "ffmpeg http is used by ffmpeg"
		;;
	*)	echo "ERROR: Wrong value for http lib argument"
		echo "Enter one of the following values [fusion/ffmpeg]"
		exit 1
		;;
esac

case "$CLEAN_OPT" in
	"all")	
		FFMPEG_CLEAN="YES"
		ENV_CLEAN="YES"
		;;
	"env")	
		FFMPEG_CLEAN="NO"
		ENV_CLEAN="YES"
				;;
	"ffmpeg")	
		FFMPEG_CLEAN="YES"
		ENV_CLEAN="NO"
		;;
	"noclean")	
		FFMPEG_CLEAN="NO"
		ENV_CLEAN="NO"
		;;
	*)	echo "ERROR: Wrong value for clean type argument"
		echo "Enter one of the following values [all/ffmpeg/env]"
		exit 1
		;;
esac

case "$PLATFORM_TYPE" in
	"stbs")	
		NDS_PLATFORM="NDS_INTEL_X86_WIN_STBS_02"
		NDS_BOOT_PROCESS:=labrat_ctrl_process
		;;
	"linux")	
		NDS_PLATFORM="NDS_INTEL_X86_NATIVE"
		OUT_DIR="$PWD/build_out"
		;;
	"intel")	
		NDS_PLATFORM="UPCH_SAMVGW_INTELGRV_LNUX_01"
		OUT_DIR="$PWD/build_out"
		;;
	"bcmgw")
		NDS_PLATFORM="REF_BCM97425_BCM7425_LNUX_01"
		OUT_DIR="$PWD/build_out"
		;;
	"bcm")
		NDS_PLATFORM="FUSION_PACE865_BCM7335_LNUX_01"
		OUT_DIR="$PWD/build_out"
		;;
	*)	echo "ERROR: Wrong value for platform type argument"
		echo "Enter one of the following values [stbs/intel/linux/bcm]"
		exit 1
		;;
esac

case "$LINK_TYPE" in
	"static")	;;
	"dynamic")	;;
	*)	echo "ERROR: Wrong value for link type argument"
		echo "Enter one of the following values [static/dynamic]"
		exit 1
		;;
esac

case "$FFMPEG_LIB" in
	"old")	
		echo "using ffmpeg library"
		FFMPEG_SOURCE_BASE="ffmpeg"
		;;
	"new")	
		echo "using ffmpeg-0.11.1 library"
		FFMPEG_SOURCE_BASE="ffmpeg-0.11.1"
		;;
	*)	echo "ERROR: Wrong value for ffmpeg library argument"
		echo "Enter one of the following values [new/old]"
		exit 1
		;;
esac


NDS_BUILD_ROOT=${OUT_DIR}

mkdir -p ./logs_and_reports/build

if [ "$ENV_CLEAN" = "YES" ] ; then
	rm -rf $OUT_DIR
fi

if [ "$STANDALONE" = "YES" ] ; then
	HTTP_LIB="ffmpeg"
fi

time (make \
NDS_BUILD_ROOT:=${NDS_BUILD_ROOT}					\
NDS_PLATFORM:=${NDS_PLATFORM}						\
NDS_BUILD_PROJECT:=avcu_proj						\
TIMING_ANALYZER:=${TIMING_ANALYZER}				\
STANDALONE:=${STANDALONE}							\
MEM_ANALYZER:=${MEM_ANALYZER}						\
FFMPEG_CLEAN:=${FFMPEG_CLEAN}						\
LINK_TYPE:=${LINK_TYPE}								\
ENV_CLEAN:=${ENV_CLEAN}							\
HTTP_LIB:=${HTTP_LIB}								\
NDS_PARSERS:=${NDS_PARSERS}							\
ENABLE_TEST_DECODING:=${ENABLE_TEST_DECODING}	\
NDS_BUILD_TYPE_DEFAULT:="${VERSION_TYPE}"			\
FFMPEG_SOURCE_BASE:=${FFMPEG_SOURCE_BASE}           \
$PARAMS 2>&1) | tee ./logs_and_reports/build/build_standalone_native_debug.log
echo -ne '\a';sleep 0.1;echo -ne '\a';sleep 0.1;echo -ne '\a'

