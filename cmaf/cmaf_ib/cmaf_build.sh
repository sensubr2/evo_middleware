#!/bin/bash

# exit on error
set -e

CMAF_OBJ_DIR=.

while getopts ":h:p:o:" var; do
	case "${var}" in
		h)
			echo "print usage here.."
			;;
		p)
			echo "provided prefix : ${OPTARG}"
			TEMP_INSTALL_DIR=${OPTARG}
			;;
		o)	echo "build folder : ${OPTARG}"
			CMAF_OBJ_DIR=${OPTARG}/
			;;
		*)
			echo "invalid arg.."
			;;
	esac
done

shift $((OPTIND-1))

CMAF_BUILD_ROOT=$PWD

echo "CMAF_BUILD_ROOT = $CMAF_BUILD_ROOT"

# configurations
QUAZIP_SRC_DIR=$CMAF_BUILD_ROOT/lib/quazip
QUAZIP_OUT_DIR=$CMAF_OBJ_DIR/build_quazip
CMAF_CORE_SRC_DIR=$CMAF_BUILD_ROOT/../cmaf_core
CMAF_CORE_OUT_DIR=$CMAF_OBJ_DIR/build_cmaf_core
CMAF_IB_SRC_DIR=$CMAF_BUILD_ROOT
CMAF_IB_OUT_DIR=$CMAF_OBJ_DIR/build_cmaf_ib

# check if arch is set, if not imply PC build
if [ -z $ARCH ]; then
    QtEnv=$CMAF_BUILD_ROOT/QtEnv.pc
else
    QtEnv=$CMAF_BUILD_ROOT/QtEnv
fi

CMAF_PLATFORM=IB

mkdir -p $QUAZIP_OUT_DIR
echo "building quazip.."
$QtEnv qmake $QUAZIP_SRC_DIR "PREFIX=$TEMP_INSTALL_DIR" "PLATFORM_CONFIG=$CMAF_PLATFORM" -recursive -o $QUAZIP_OUT_DIR/
make -C $QUAZIP_OUT_DIR
make -C $QUAZIP_OUT_DIR install

mkdir -p $CMAF_CORE_OUT_DIR
echo "building cmaf_core.."
$QtEnv qmake $CMAF_CORE_SRC_DIR "PREFIX=$TEMP_INSTALL_DIR" "PLATFORM_CONFIG=$CMAF_PLATFORM" "QUAZIP_INSTALL_PREFIX=$TEMP_INSTALL_DIR" -recursive -o $CMAF_CORE_OUT_DIR/
make -C $CMAF_CORE_OUT_DIR
make -C $CMAF_CORE_OUT_DIR install

mkdir -p $CMAF_IB_OUT_DIR
echo "building cmaf_ib.."
$QtEnv qmake $CMAF_IB_SRC_DIR "PLATFORM_CONFIG=$CMAF_PLATFORM" "CMAF_CONFIG_TARGET=$CMAF_TARGET" "QUAZIP_INSTALL_PREFIX=$TEMP_INSTALL_DIR" "CMAF_INSTALL_PREFIX=$TEMP_INSTALL_DIR" -recursive -o $CMAF_IB_OUT_DIR/
make -C $CMAF_IB_OUT_DIR

