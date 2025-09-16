# !/bin/bash

# Author : Shrinivas kamath M
# Date   : 8th Feb 2013

# This file overrides the compiler, and defaults to gcc
# I would have preferred to use BUILD_TARGET_TYPE and HOST_TYPE
# unfortunately no :( NDS makefiles doenot work that way

UT_BUILD_TYPE=debug
TARGET=$2
OPERATION=$3
SHIFT_PARAMS=2
export UT_OUT_DIR=build_test_ppm
THIS_DIR=`pwd`
UT_ROOT=${THIS_DIR%/components/*}

# Usage to be called in case of bad parameters to the shell
Usage()
{
echo "Usage:"
echo "./make_test_ppm <build-type> <target> [<extra parameters>]"
echo "./make_test_ppm help   "
echo "            "
echo "  build-type :"
echo "          debug           full debug of all components (XTV trace-2)"
echo "          debug_selected  selective debug according to debug_defines.mk file"
echo "          release         no debug"
echo "             "
echo "  target :"
echo "             "
echo "  PVR Targets:"
echo "             "
echo "          mrpbb1          MOR             PVR     Broadcom(ref box)               Broadcom 7401"
echo "          vtppb1          Viasat          PVR     Pace                            Broadcom 7401"
echo "          gtpkb1          Get             PVR     Kaon                            Broadcom 7401"
echo "          arpkb1          Aster           PVR     Kaon                            Broadcom 7401"
echo "          aoppb1          AstroDMG        PVR     Pace                            Broadcom 7407"
echo "          bmpbk1          BoomTv          PVR     Kaon                            Broadcom 7401"
echo "          dspab1          DBS             PVR     ADB                             Broadcom 7401"
echo "                   "
echo "  Zapper Targets:"
echo "             "
echo "          dszab2          DBS             Zapper  ADB                             Broadcom 7402"
echo "          vtzsb1          Viasat          Zapper  Samsung                         Broadcom 7402"
echo "          dnzhb1          Dogan           Zapper  Humax                           Broadcom 7402"
echo "          gtzkb2          Get             Zapper  Kaon                            Broadcom 7402"
echo "          arzkb2          Aster           Zapper  Kaon                            Broadcom 7402"
echo "          cczkb2          Comcor          Zapper  Kaon                            Broadcom 7402"
echo "          vtzpb1          Viasat          Zapper  Pace                            Broadcom 7325"
echo "                   "
echo "----------------------------------------------------------------------------------"
}

if [ $UT_BUILD_TYPE = "help" ]
     then
      Usage
     exit 0;
fi

case "$OPERATION" in
    clean)
           echo "cleaning objects under  $UT_ROOT/$UT_OUT_DIR/$TARGET"
       rm -f -R $UT_ROOT/$UT_OUT_DIR/$TARGET/*
       exit 0
           break ;;
    "")
           break ;;
    *)
       shift $SHIFT_PARAMS
           ARGS=$*
       echo "$ARGS BUILDING ..."
esac


get_fpath() {
    echo `find $UT_OUT_DIR/ -name $1`
}

del_fpath() {
    if [ -n "$1" ]; then
    rm -v "$1"
    fi
}

# delete older executable, if altready exists
del_fpath $(get_fpath "ppm")
del_fpath $(get_fpath "libppm.a")

# create "/tmp/fifo" directopry
mkdir -p /tmp/fifo

# Compiler override
export LOCAL_PLATFORM_AS=as
export LOCAL_PLATFORM_CC=gcc
export LOCAL_PLATFORM_CPP=g++
export LOCAL_PLATFORM_AR=ar
export LOCAL_PLATFORM_LD=gcc
export LOCAL_PLATFORM_LPP=g++
export LOCAL_PLATFORM_STRIP=strip
export CUNIT_FRAME_WORK=used
export DRIVERS_API=cdi
export BUILD_UNIT_TEST=yes

UT_COMPILER_CFG="LOCAL_PLATFORM_AS=as "
UT_COMPILER_CFG+="LOCAL_PLATFORM_CC=gcc "
UT_COMPILER_CFG+="LOCAL_PLATFORM_CPP=g++ "
UT_COMPILER_CFG+="LOCAL_PLATFORM_AR=ar "
UT_COMPILER_CFG+="LOCAL_PLATFORM_LD=gcc "
UT_COMPILER_CFG+="LOCAL_PLATFORM_LPP=g++ "
UT_COMPILER_CFG+="LOCAL_PLATFORM_STRIP=strip "

# Add all the components required for PPM unit testing here
UT_COMPONENTS="LOCAL_COMPONENTS=PPM "
#UT_COMPONENTS+="LOCAL_COMPONENTS+=cmcf_evolution "
#UT_COMPONENTS+="LOCAL_COMPONENTS+=ucos_wrap/src "
UT_COMPONENTS+="LOCAL_COMPONENTS+=core_4_0/content_util/code/src "

#Add all prebuilt libs for PPM unit testing here
UT_PREBUILT_LIBS="$UT_ROOT/components/PPM/test/libs/libcmcf.a "
UT_PREBUILT_LIBS+="$UT_ROOT/components/PPM/test/libs/libcunit.a "
UT_PREBUILT_LIBS+="$UT_ROOT/components/PPM/test/libs/libucos_wrap.a "

cd $UT_ROOT

./make_mor $UT_BUILD_TYPE $TARGET NDS_USE_PARALLEL_BUILD=NO NDS_MEM_MAP=NO $UT_COMPONENTS FEATURE_UNIFIED_PLANNER_SUPPORT:=used $UT_COMPILER_CFG BUILD_UNIT_TEST=yes CUNIT_FRAME_WORK=used NDS_GCOV=YES VALG_MEM_TEST=yes $ARGS

if [ $? -eq 0 ]; then
BLD_COMPONENTS_DIR=$UT_ROOT/$UT_OUT_DIR/$TARGET/epg/$UT_BUILD_TYPE/components
# copy CUnit report style sheets
cp $UT_ROOT/components/PPM/test/scripts/CUnit-Run.dtd $BLD_COMPONENTS_DIR/
cp $UT_ROOT/components/PPM/test/scripts/CUnit-Run.xsl $BLD_COMPONENTS_DIR/
# do ppm exec build
cd $BLD_COMPONENTS_DIR
g++  -Xlinker -Map -Xlinker evo_ppm.map -Xlinker --start-group ./PPM/libppm.a ./core_4_0/content_util/code/libcontent_util.a $UT_PREBUILT_LIBS -lpthread -lrt -lgcov -Xlinker --end-group -o ppm_test.bin

# enable core file generation
ulimit -c unlimited

# run unit tests
./ppm_test.bin

if [ $? -eq 0 ]; then

# create coverage report
lcov -q -t "PPM CODE COVERAGE REPORT" -o ppm_gcov.info -c -d PPM/src/ -b ../../../../../components/PPM/ 2>/dev/null
genhtml -q --legend --highlight -o code_coverage ppm_gcov.info 2>/dev/null
fi

else
echo "PPM BUILD FAILED.."
fi

rm -rf /tmp/fifo
