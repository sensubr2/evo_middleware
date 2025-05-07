# !/bin/bash

# Author : Shrinivas kamath M
# Date   : 8th Feb 2013

# This file overrides the compiler, and defaults to gcc
# I would have preferred to use BUILD_TARGET_TYPE and HOST_TYPE
# unfortunately no :( NDS makefiles doenot work that way

UT_COMPONENT=mhc_sdlm_client
UT_BUILD_TYPE=debug
THIS_DIR=`pwd`
UT_ROOT=$THIS_DIR
ROOT_DIR=$1

export LC_ALL=C
export UT_OUT_DIR=build_test_$UT_COMPONENT
export MAKE=/router/bin/make

get_fpath() {
    echo `find $ROOT_DIR/ -name $1`
}

del_fpath() {
    if [ -n "$1" ]; then
    rm -rf "$1"
    fi
}

#del_fpath $(get_fpath "$UT_OUT_DIR")
#rm -rf /tmp/fifo
#rm -rf /tmp/config

# create temp directory
mkdir -p /tmp/fifo
chmod -R 777 /tmp/fifo
mkdir -p /tmp/config/
#This refers simulated ffs path
mkdir -p /tmp/config/sdlm
chmod -R 777 /tmp/config/
#This refers simulated mhc carousel path
mkdir -p /tmp/sdlm/
chmod -R 777 /tmp/sdlm/
#This refers resource files for test
mkdir -p /tmp/config/resources
chmod -R 777 /tmp/config/resources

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

# Add all the components required for mhc_sdlm_client unit testing here
UT_COMPONENTS="LOCAL_COMPONENTS=mhc_sdlm_client "
UT_COMPONENTS+="LOCAL_COMPONENTS+=cmcf_evolution "
UT_COMPONENTS+="LOCAL_COMPONENTS+=core_4_0/cunit/code/ "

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
export CMAF_2_0=ON
export CMCF_CONFIG_DESTINATION_PATH=/tmp/config/
export MULTI_PROCESS=ON
export UT_BUILD_TYPE=debug

# since cebh.cfg file is not there in enphub3 target , copy before compiling and delete after compiling
#cp components/ceb/high/port/evolution/cebh.cfg $TARGET_FOLDER

./make_mor $UT_BUILD_TYPE $TARGET $ARGS $UT_COMPILER_CFG $UT_COMPONENTS

BLD_STATUS=$?

if [ $BLD_STATUS -eq 0 ]; then
BLD_COMPONENTS_DIR=$ROOT_DIR/$UT_OUT_DIR/$TARGET/epg/$UT_BUILD_TYPE/components

LIBS_TO_LINK="./mhc_sdlm_client/libmhc_sdlm_client.a "
LIBS_TO_LINK+="./cmcf_evolution/libcmcf.a "
LIBS_TO_LINK+="./core_4_0/cunit/code/libcunit.a "

cd $BLD_COMPONENTS_DIR
g++  -Xlinker -Map -Xlinker mor_mhc_sdlm_client_CUNIT.map -Xlinker --start-group $LIBS_TO_LINK -lpthread -lrt -lgcov -Xlinker --end-group -o mor_mhc_sdlm_client_CUNIT.bin
LINKER_STATUS=$?

if [ $LINKER_STATUS -eq 0 ]; then
# enable core file generation
ulimit -c unlimited

cp -R $ROOT_DIR/$UT_OUT_DIR/$TARGET/epg/$UT_BUILD_TYPE/$PLATFORM_REF/fs/NDS/config/* /tmp/config
# copy CUnit report style sheets
cp -R $ROOT_DIR/components/tools/CUnit-2.0-2/Share/CUnit-Run.dtd $BLD_COMPONENTS_DIR/
cp -R $ROOT_DIR/components/tools/CUnit-2.0-2/Share/CUnit-Run.xsl $BLD_COMPONENTS_DIR/
cp -R $UT_ROOT/mock/*.xml /tmp/config/sdlm/
cp -R $UT_ROOT/mock/*.zip /tmp/config/sdlm/
cp -R $UT_ROOT/mock/*.crx /tmp/config/sdlm/
cp -R $UT_ROOT/mock/*.der /tmp/config/sdlm/
cp -R $UT_ROOT/mock/pait_ver2.xml /tmp/config/resources/

# run unit tests
./mor_mhc_sdlm_client_CUNIT.bin

rm -rf /tmp/config/sdlm
rm -rf /tmp/config/*
rm -rf /tmp/fifo/*
rm -rf /tmp/config/resources
rm -rf /tmp/sdlm/

else
echo "$UT_COMPONENT C-UNIT LINK FAILED.."
exit $LINKER_STATUS
fi

else
echo "$UT_COMPONENT C-UNIT BUILD FAILED.."
exit $BLD_STATUS
fi

