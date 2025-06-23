# !/bin/bash

# Author : Shrinivas kamath M
# Date   : 8th Feb 2013

# This file overrides the compiler, and defaults to gcc
# I would have preferred to use BUILD_TARGET_TYPE and HOST_TYPE
# unfortunately no :( NDS makefiles doenot work that way

UT_BUILD_TYPE=debug
export UT_OUT_DIR=build_test_engine
THIS_DIR=`pwd`
UT_ROOT=${THIS_DIR%/components/*}

# start build from NDS_BUILD_ROOT
cd $UT_ROOT

get_fpath() {
    echo `find $UT_OUT_DIR/ -name $1`
}

del_fpath() {
    if [ -n "$1" ]; then
    rm -v "$1"
    fi
}

set_java_home() {
    javacompiler=`which javac | grep -m 1 'jdk' `
    javadir=${javacompiler%/bin/*}

    if [ -z ${javadir} ]
    then
            echo "JAVA is not installed..!!"
            exit 0
    else
            export JAVA_HOME="$javadir"
    fi
}

# delete older executable, if altready exists
del_fpath $(get_fpath "libengine.so")

# on morbuild2 there is a problem with JAVA_HOME settings, it always points to incorrect location "/usr/lib/jvm/java-1.6.0-openjdk-1.6.0.0.x86_64"
# unset JAVA_HOME and learn the path dynamically..!!
unset JAVA_HOME

if [ -z ${JAVA_HOME} ]
then
       set_java_home
fi

if [ -a ${JAVA_HOME} ]
then
        echo "Using JAVA jdk from this path - $JAVA_HOME"
else
        echo "JAVA_HOME = $JAVA_HOME"
        echo "JAVA install error..!!"
        exit 0
fi

# Compiler override to build on PC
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
export STD_VM=on
export FEATURE_UNIFIED_PLANNER_SUPPORT=used
export FEATURE_UNIFIED_CONFLICT_HANDLING=used

UT_COMPILER_CFG="LOCAL_PLATFORM_AS=as "
UT_COMPILER_CFG+="LOCAL_PLATFORM_CC=gcc "
UT_COMPILER_CFG+="LOCAL_PLATFORM_CPP=g++ "
UT_COMPILER_CFG+="LOCAL_PLATFORM_AR=ar "
UT_COMPILER_CFG+="LOCAL_PLATFORM_LD=gcc "
UT_COMPILER_CFG+="LOCAL_PLATFORM_LPP=g++ "
UT_COMPILER_CFG+="LOCAL_PLATFORM_STRIP=strip "

# Add all the components required for unit testing here
UT_COMPONENTS="LOCAL_COMPONENTS=epgengine/Native "
UT_COMPONENTS+="LOCAL_COMPONENTS+=AppEngine "

#Add all prebuilt libs for conponent unit tests here
#UT_PREBUILT_LIBS =
#UT_PREBUILT_LIBS+=

export VOD=off;export PDL=on;export DEBUG_JEPG=IEX;export CORE_XDEBUG_PATH=IP;export FEATURE_SHIM_2_0=used;export JEPG_FEATURE_TEST_HARNESS=off;

# do NDS build for individual components, this will result in static library
./make_mor $UT_BUILD_TYPE enpab2 DRIVERS_API=cdi VOD=off PDL=on LOOK=evo12 FEATURE_SHIM_2_0=used CDI_ISSUE_10_SUPPORT=true NDS_USE_PARALLEL_BUILD=NO NDS_MEM_MAP=NO $UT_COMPONENTS $UT_COMPILER_CFG BUILD_UNIT_TEST=yes CUNIT_FRAME_WORK=used NDS_GCOV=YES VALG_MEM_TEST=yes STD_VM=on FEATURE_UNIFIED_PLANNER_SUPPORT=used FEATURE_UNIFIED_CONFLICT_HANDLING=used

if [ $? -eq 0 ]; then
    cd $UT_ROOT/$UT_OUT_DIR/enpab2/epg/$UT_BUILD_TYPE/components
    rm libappengine.a libepgengine.a libengine.so
    cp epgengine/Native/libepgengine.a .
    cp AppEngine/libappengine.a .

    # Combine all libraries to from a single shared library
    g++ -shared -Wl,-soname,libengine.so -o libengine.so -L. -Wl,--whole-archive -lappengine -lepgengine -lgcov -Wl,--no-whole-archive

    # run unit tests
    cd $UT_ROOT/components/epgengine/Java/build
    ./run_test.sh
    cd -

    if [ $? -eq 0 ]; then
        echo "Generating code coverage reports..!!"

        # create coverage report only if test run was successfull
        # Approach picked up from this link "http://rachelbythebay.com/w/2011/06/01/coverage/"

        # Step 1 - generate lcov info files for individual modules
        lcov -q -c -o appengine_lcov.info -c -d AppEngine/code/ -b ../../../../../components/AppEngine
        lcov -q -c -o epgengine_lcov.info -c -d epgengine/Native/code -b ../../../../../components/epgengine/Native

        # Step 2 - merge the lcov info
        lcov -q -a appengine_lcov.info -a epgengine_lcov.info -o engine_lcov.info

        # Step 3 - generate html report files
        genhtml -q --legend --highlight -o code_coverage engine_lcov.info
        rm -rf *_lcov.info
    fi
else
    echo "UT BUILD FAILED..........."
fi

