# !/bin/bash

# Author : Roshini Hegde
# Date   : 04-07-2017

UT_COMPONENT=Captrans
UT_BUILD_TYPE=debug
THIS_DIR=`pwd`
UT_ROOT=$THIS_DIR
ROOT_DIR=$1

export LC_ALL=C
export UT_OUT_DIR=build_test_$UT_COMPONENT

get_fpath() {
    echo `find $ROOT_DIR/ -name $1`
}

del_fpath() {
    if [ -n "$1" ]; then
    rm -rf "$1"
    fi
}

del_fpath $(get_fpath "$UT_OUT_DIR")
rm -rf /tmp/fifo
rm -rf /tmp/config

# create "/tmp/fifo" directopry
mkdir -p /tmp/fifo
chmod -R 777 /tmp/fifo

# Compiler override
export LOCAL_PLATFORM_AS=as
export LOCAL_PLATFORM_CC=gcc
export LOCAL_PLATFORM_CPP=g++
export LOCAL_PLATFORM_AR=ar
export LOCAL_PLATFORM_LD=gcc
export LOCAL_PLATFORM_LPP=g++
export LOCAL_PLATFORM_STRIP=strip

UT_COMPILER_CFG="LOCAL_PLATFORM_AS=as "
UT_COMPILER_CFG+="LOCAL_PLATFORM_CC=gcc "
UT_COMPILER_CFG+="LOCAL_PLATFORM_CPP=g++ "
UT_COMPILER_CFG+="LOCAL_PLATFORM_AR=ar "
UT_COMPILER_CFG+="LOCAL_PLATFORM_LD=gcc "
UT_COMPILER_CFG+="LOCAL_PLATFORM_LPP=g++ "
UT_COMPILER_CFG+="LOCAL_PLATFORM_STRIP=strip "

# Add all the components required for captrans unit testing here
UT_COMPONENTS="LOCAL_COMPONENTS=Captrans "
UT_COMPONENTS+="LOCAL_COMPONENTS+=cmcf_evolution/ "
UT_COMPONENTS+="LOCAL_COMPONENTS+=core_4_0/content_util/code/src "
UT_COMPONENTS+="LOCAL_COMPONENTS+=core_4_0/cunit/code/ "
UT_COMPONENTS+="LOCAL_COMPONENTS+=core_4_0/zlib/code/ "

cd $ROOT_DIR

export DIAG_DEBUG_LEVEL=10
export NDS_BUILD_TYPE=debug
export CORE_XDEBUG_PATH=XDEBUG
export CONFIG_DESTINATION_PATH=/tmp/config/
export SYSTEM_ITC_DESTINATION_PATH=/tmp/fifo
export CUNIT_FRAME_WORK=used
export DRIVERS_API=cdi
export BUILD_UNIT_TEST=yes
export NDS_BUILD_SYSTEM=EVOLUTION

# Since cebh.cfg file is not included in enphub3 target, it is being copied before compilation
#cp components/ceb/high/port/evolution/cebh.cfg $TARGET_FOLDER

./make_mor $UT_BUILD_TYPE $TARGET $ARGS $UT_COMPILER_CFG $UT_COMPONENTS NDS_GCOV=YES

BLD_STATUS=$?

#chmod 777 $TARGET_FOLDER/cebh.cfg
#rm $TARGET_FOLDER/cebh.cfg

if [ $BLD_STATUS -eq 0 ]; then
BLD_COMPONENTS_DIR=$ROOT_DIR/$UT_OUT_DIR/$TARGET/epg/$UT_BUILD_TYPE/components
echo "Linking components"
LIBS_TO_LINK="./Captrans/libCaptrans.a "
LIBS_TO_LINK+="./cmcf_evolution/libcmcf.a "
LIBS_TO_LINK+="./core_4_0/cunit/code/libcunit.a "
LIBS_TO_LINK+="./core_4_0/zlib/code/libzlib.a "
echo "Linking of all compo is complete"

cd $BLD_COMPONENTS_DIR
g++  -Xlinker -Map -Xlinker mor_Captrans_CUNIT.map -Xlinker --start-group $LIBS_TO_LINK -lpthread -lrt -lgcov -Xlinker --end-group -o mor_Captrans_CUNIT.bin
LINKER_STATUS=$?

if [ $LINKER_STATUS -eq 0 ]; then
# enable core file generation
ulimit -c unlimited

mkdir test_reports
mkdir /tmp/fifo
mkdir /tmp/config/
chmod -R 777 /tmp/config/

cp -R $ROOT_DIR/$UT_OUT_DIR/$TARGET/epg/$UT_BUILD_TYPE/$PLATFORM_REF/fs/NDS/config/* /tmp/config
# copy CUnit report style sheets
cp -R $ROOT_DIR/tools/CUnit-Run.dtd $BLD_COMPONENTS_DIR/
cp -R $ROOT_DIR/tools/CUnit-Run.xsl $BLD_COMPONENTS_DIR/

# run unit tests
./mor_Captrans_CUNIT.bin

else
echo "$UT_COMPONENT C-UNIT LINK FAILED.."
exit $LINKER_STATUS
fi

else
echo "$UT_COMPONENT C-UNIT BUILD IS FAILED.."
exit $BLD_STATUS
fi

