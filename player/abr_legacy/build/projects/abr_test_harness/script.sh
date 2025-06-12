#!/bin/sh
# Script to build ABR library tests from ClearCase
#

set -u # Exit on use of uninitialised variables
set -e # Exit on any error return codes

#############################################################################################################
# Get the command line parameters
#############################################################################################################
HELP_INVOKED=
GCOV_INVOKED=""
KWORK_INVOKED=""

while [ $# -gt 0 ]; do
    case "$1" in
    "-g" | "--gcov")
        export GCOV_INVOKED="yes"
        echo "GCOV option invoked"
    ;;
    "-k" | "--klockwork")
        KWORK_INVOKED="yes"
    ;;
    "-h" | "--help")
        HELP_INVOKED="yes"
        echo "script.sh - build component script"
        echo ""
        echo "Parameters :-"
        echo "    --buildroot (-b) <buildroot>: Specify buildroot (default to $NDS_BUILD_ROOT)"
        echo "    --clean (-c) : running a clean build (removing the NDS_BUILD_ROOT directory AND building)"
        echo "    --help (-h) :  show this help"
        echo ""
        break
    ;;
    esac
    shift
done


# check if we invoked the help - if so then don't do any building
if [ "$HELP_INVOKED" == "yes" ] ; then
    # help invoked should return ok
    exit 0
else
    VOBS_DIR="$( cd "$( dirname "$0" )"/../../../../.. && pwd )"
    MIPS_BIN=$VOBS_DIR/SYSTEM_BIN/mips4k_gcc_x86_linux_03/bin

    CURL_PATH=$NDS_BUILD_ROOT/libcurl/output
    LIBCURL_BUILD_DIR=$NDS_BUILD_ROOT/libcurl

    ZLIB_SRC_DIR=$VOBS_DIR/CMS_SYSTEM_INFRASTRUCTURE/ZLIB
    export ZLIB_DIR=$NDS_BUILD_ROOT/zlib
    ZLIB_PATH=$ZLIB_DIR/src

    ABR_BUILD_DIR=$NDS_BUILD_ROOT/ABR

    TARGET=mipsel
    TOOLCHAIN=$TARGET-linux-uclibc
    CXX=g++
    # Hardcoded to Pace product box for now
    KERNEL_IMAGE=$VOBS_DIR/FUSIONOS_OUTPUT_DEL_4/KERN_FUSION_PACE865_BCM7335_LNUX_01/LittleEndian/release/BootImage/vmlinuz

	# Check we can find the C++ compiler
	if [ ! -x $MIPS_BIN/$TOOLCHAIN-$CXX ]
	then
	echo "Couldn't find executable $MIPS_BIN/$TOOLCHAIN-$CXX"
	exit 1
	fi
	export PATH=$PATH:$MIPS_BIN
    
    if [ "$KWORK_INVOKED" == "yes" ] ; then
        echo "Creating a symbolic link to $LIBCURL_DIR in $NDS_BUILD_ROOT"
        cd $NDS_BUILD_ROOT
        #if [ ! -d "libcurl" ]; then
        ln -s $LIBCURL_DIR
        #fi

        echo "Building libcurl"
        cd $LIBCURL_BUILD_DIR
        # Building updates hugehelp.c, so make sure it's writable
        chmod a+w src/hugehelp.c || true
        ./configure \
        --host=$TOOLCHAIN \
        --prefix=$CURL_PATH && \
        make && \
        make install
        if [ $? -ne 0 ]
        then
        echo "Problem encountered while building libcurl"
        exit 1
        fi

        echo "Creating a symbolic link to $ZLIB_SRC_DIR in $NDS_BUILD_ROOT"
        cd $NDS_BUILD_ROOT
        #if [ ! -d "zlib" ]; then
        ln -s $VOBS_DIR/CMS_SYSTEM_INFRASTRUCTURE/ZLIB zlib
        #fi

        echo "Building zlib"
        cd $ZLIB_DIR/src
        echo "COMPONENT_C_FILES := adler32.c compress.c crc32.c deflate.c infblock.c infcodes.c inffast.c inflate.c inftrees.c infutil.c trees.c uncompr.c zutil.c gzio.c minizip/zip.c minizip/iofusion.c minizip/unzip.c" > build.mk
        echo "OBJS = \$(COMPONENT_C_FILES:.c=.o)" >> build.mk
        echo "INCLUDES=-I../inc -Iinc -Iinc/minizip" >> build.mk
        echo "zlib.a: \$(OBJS)" >> build.mk
        echo -e "\t$TOOLCHAIN-ar rcs zlib.a \$(OBJS)" >> build.mk
        echo "%.o: %.c" >> build.mk
        echo -e "\t$TOOLCHAIN-gcc \$(CFLAGS) \$(INCLUDES) -c \$*.c -o \$*.o" >> build.mk
        make -f build.mk

        echo "Creating a symbolic link to ABR source in $NDS_BUILD_ROOT"  
        cd $NDS_BUILD_ROOT
        if [ ! -d "ABR" ]; then
            ln -s $ABR_TEST_DIR ABR
        fi
               
        echo "Creating symbolic links to build.opts and modifying build.mk"
        if [ ! -f $BUILD_DIR/../src/build.opts ]; then            
            ln -s $BUILD_DIR/../test/build.opts $BUILD_DIR/../src/build.opts
            echo "Created symbolic link to build.opts: ln -s $BUILD_DIR/../test/build.opts $BUILD_DIR/../src/build.opts"
        fi
        
        sed -i 's,BUILD_OPTS ?= ../../build.opts,BUILD_OPTS ?= build.opts,' $BUILD_DIR/../test/ABR/src/build.mk
        
        if [ ! -f $BUILD_DIR/../src/SSPK_Wrapper/src/build.opts ]; then
            ln -s $BUILD_DIR/../test/build.opts $BUILD_DIR/../src/SSPK_Wrapper/src/build.opts
        fi
        
        sed -i 's,BUILD_OPTS ?= ../../../build.opts,BUILD_OPTS ?= build.opts,' $BUILD_DIR/../src/SSPK_Wrapper/src/build.mk
        
        if [ ! -f $BUILD_DIR/../src/inc/ABR.h ]; then
            ln -s $BUILD_DIR/../inc/ABR.h $BUILD_DIR/../src/inc/ABR.h
        fi
        
        if [ ! -f $BUILD_DIR/../src/inc/HttpContentDownload.h ]; then
            ln -s $BUILD_DIR/../inc/HttpContentDownload.h $BUILD_DIR/../src/inc/HttpContentDownload.h
        fi
    else
        echo "Copying $LIBCURL_DIR to $NDS_BUILD_ROOT"
        mkdir -p  $LIBCURL_BUILD_DIR
        cp -af $LIBCURL_DIR/ $NDS_BUILD_ROOT

        echo "Building libcurl"
        cd $LIBCURL_BUILD_DIR
        # Building updates hugehelp.c, so make sure it's writable
        chmod a+w src/hugehelp.c || true
        ./configure \
        --host=$TOOLCHAIN \
        --prefix=$CURL_PATH && \
        make && \
        make install
        if [ $? -ne 0 ]
        then
        echo "Problem encountered while building libcurl"
        exit 1
        fi

        echo "Copying $ZLIB_SRC_DIR to $NDS_BUILD_ROOT"
        mkdir -p $ZLIB_DIR
        cp -arf $ZLIB_SRC_DIR/* $ZLIB_DIR

        echo "Building zlib"
        cd $ZLIB_DIR/src
        echo "COMPONENT_C_FILES := adler32.c compress.c crc32.c deflate.c infblock.c infcodes.c inffast.c inflate.c inftrees.c infutil.c trees.c uncompr.c zutil.c gzio.c minizip/zip.c minizip/iofusion.c minizip/unzip.c" > build.mk
        echo "OBJS = \$(COMPONENT_C_FILES:.c=.o)" >> build.mk
        echo "INCLUDES=-I../inc -Iinc -Iinc/minizip" >> build.mk
        echo "zlib.a: \$(OBJS)" >> build.mk
        echo -e "\t$TOOLCHAIN-ar rcs zlib.a \$(OBJS)" >> build.mk
        echo "%.o: %.c" >> build.mk
        echo -e "\t$TOOLCHAIN-gcc \$(CFLAGS) \$(INCLUDES) -c \$*.c -o \$*.o" >> build.mk
        make -f build.mk
        
        if [ "$GCOV_INVOKED" == "yes" ] ; then
            #Add GCOV build instructions to build.opts
            echo "modifying build.opts to build with GCOV"
            sed -i '/CFLAG_LD_OPTS /s/$/ -lgcov/g' $BUILD_DIR/../test/build.opts
            sed -i 's/CFLAG_BUILD_OPTS_LIB ?= -fno-exceptions -fno-rtti $(CFLAG_BUILD_OPTS)/CFLAG_BUILD_OPTS_LIB ?= --coverage -fno-exceptions -fno-rtti $(CFLAG_BUILD_OPTS)/' $BUILD_DIR/../test/build.opts
        fi	

        echo "Copying ABR source to $NDS_BUILD_ROOT"
        mkdir -p $ABR_BUILD_DIR
        cp -afL $BUILD_DIR/../test/* $ABR_BUILD_DIR
        echo "Removing .deps and .o files"
        cd $ABR_BUILD_DIR/ABR/src        
        count=`ls -1 *.deps 2>/dev/null | wc -l`
        if [ $count != 0 ]; then 
            rm *.deps
        fi
        count=`ls -1 *.o 2>/dev/null | wc -l`
        if [ $count != 0 ]; then 
            rm *.o
        fi

        cd $ABR_BUILD_DIR/ABR/SSPK_Wrapper/src
        count=`ls -1 *.deps 2>/dev/null | wc -l`
        if [ $count != 0 ]; then 
            rm *.deps
        fi
        count=`ls -1 *.o 2>/dev/null | wc -l`
        if [ $count != 0 ]; then 
            rm *.o
        fi
    fi
    
    echo "Building ABR & test tools"
	cd $ABR_BUILD_DIR
	mkdir -p $NDS_BUILD_ROOT/components/common_middleware/abr/src/SSPK_Wrapper/src
	make TARGET=mips MIPSBITS=$VOBS_DIR/SYSTEM_BIN CURL_PATH=$CURL_PATH ZLIB_PATH=$ZLIB_PATH TOOLCHAIN=$TOOLCHAIN OBJ_DIR=$NDS_BUILD_ROOT/components/common_middleware/abr
	if [ $? -ne 0 ]
	then
	echo "Problem encountered while building ABR & tools"
	exit 1
	fi
	cd -

	echo "Copying output to $NDS_BUILD_ROOT"
	# Copy files around so that CI can calculate API coverage
	mkdir -p $NDS_BUILD_ROOT/components/common_middleware/abr/src/SSPK_Wrapper/src
	cp -r $ABR_BUILD_DIR/ABR/src/*.deps $NDS_BUILD_ROOT/components/common_middleware/abr/src
	cp -r $ABR_BUILD_DIR/ABR/SSPK_Wrapper/src/*.deps $NDS_BUILD_ROOT/components/common_middleware/abr/src/SSPK_Wrapper/src
    
    mkdir -p $NDS_BUILD_ROOT/FUSION_PACE865_BCM7335_LNUX_01/LittleEndian
    cd $NDS_BUILD_ROOT/FUSION_PACE865_BCM7335_LNUX_01/LittleEndian
    mkdir -p UnitTests Tester BRLimiterTestTool ComponentTests MockTests
    cp -f $ABR_BUILD_DIR/ABR/UnitTests/UnitTests UnitTests
    cp -fr $ABR_BUILD_DIR/ABR/UnitTests/TestData UnitTests
    cp -f $ABR_BUILD_DIR/ABR/UnitTests/*.ts UnitTests
    cp -f $ABR_BUILD_DIR/ABR/UnitTests/*.bpr UnitTests
    cp -f $ABR_BUILD_DIR/ABR/UnitTests/SystemCounterTests UnitTests
    cp -f $ABR_BUILD_DIR/ABR/Tester/Tester Tester
    cp -f $ABR_BUILD_DIR/ABR/ComponentTests/ComponentTests ComponentTests
    if [ -d $ABR_BUILD_DIR/ABR/ComponentTests/TestSource ]; then
        cp -rf $ABR_BUILD_DIR/ABR/ComponentTests/TestSource ComponentTests
    fi
    cp -f $ABR_BUILD_DIR/ABR/MockTests/MockTests MockTests
    cp -f $ABR_BUILD_DIR/ABR/BRLimiterTestTool/BRLimiter BRLimiterTestTool

	cp -f $RUN_TESTS_DIR/run_tests.sh .
	ln -sf run_tests.sh component_startup.sh

	mkdir -p drivers
	mkdir -p drivers
	cp -f $KERNEL_IMAGE drivers/kernel
	cp -f $KERNEL_IMAGE drivers/vmlinuz-console-initrd-7401c0-nand
	cp -f $KERNEL_IMAGE drivers/vmlinuz

	# CI expects this dir to be available so that it can copy the results into it
	mkdir -p fs/NDS/results
	cd -

	echo "NDS_BUILD_PROJECT = 'fusion2_abr'"
	echo "'fusion2_abr' MAKE COMPLETED"
fi
