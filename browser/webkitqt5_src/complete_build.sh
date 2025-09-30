#!/bin/bash
# This script builds the complete qt5 library including the dependant libraries.

# This script invokes other scripts to build the complete qt5 libs as below,
# 1. libicu, expat, dbus sources are copied from spvss-evo-bin1 and built.
# 2. extract-sources.sh is invoked to download the qt5 sources.
# 3. evomakecomponent.sh is invoked to build the qt5 libraries.


# TODO (pkarnama)
# deprecate this build script, use evomakecomponent.sh to build Qt along with platfrom libs

function runCmdAndCheck
{
	eval $1
	RETVAL=$?
	if [ $RETVAL -ne $2 ]
	then
		echo -e "$(date +%Y%m%d_at_%H%M%S) : $0 : ERROR => Exit value: $RETVAL whereas $2 is expected. \t [cmd = $1]"
		exit $RETVAL
	else
		echo -e "$(date +%Y%m%d_at_%H%M%S) : $0 : OK    => Exit value: $RETVAL and $2 was expected. \t [cmd = $1]"
	fi
}

function usage {
    echo "Usage"
    echo "====="
    echo "complete_build.sh script to compile platfrom libs required for building Qt."
    echo "                  After building platfrom libs, this script further triggers"
    echo "                  Qt library / SDK cross compilation"
    echo " @args : "
    echo "     --platform <name>           Platfrom to build libs for, example enphub3 / ibbr7252s1"
    echo "     --buildtype <mode>          Build type (release / debug)"
    echo "                                     default = release"
    echo "     --buildroot <path>          Equivalent to --prefix, final libs will be"
    echo "                                 placed at this location"
    echo "     --webkit  <option>          specify 'yes'/'no' to build with/without icu and qtwebkit,"
    echo "                                 defaults to no icu, no qtwebkit"
    exit 1
}

make_args=$@

# arg parsing
while [[ $# -gt 1 ]]
do
key="$1"

case $key in
    -p|--platform)
    PLATFORM="$2"
    shift # past argument
    ;;
    -b|--buildtype)
    BUILDTYPE="$2"
    shift # past argument
    ;;
    -r|--buildroot)
    BR="$2"
    shift # past argument
    ;;
    -wk|--webkit)
    QTWEBKIT="$2"
    shift # past argument
    ;;
    *)
          # unknown option
    ;;
esac
shift # past argument or value
done

# arg validation
if [ -z ${PLATFORM} ]
then
    echo "ERROR : Build platform not set"
    usage
fi

if [ -z ${BR} ]
then
    echo "WARN : Build-Root not set"
fi

if [ -z ${BUILDTYPE} ]
then
    echo "WARN : Build type not set, defaulting to release"
    BUILDTYPE=release
fi

if [ -z ${QTWEBKIT} ]
then
    echo "WARN : Build webkit not set, defaulting to  no icu and no qtwebkit"
    QTWEBKIT="no"
else
    echo "INFO : complete_build.sh, Building with QTWEBKIT as $QTWEBKIT "
fi

BASE_PATH=$PWD
DEPENDENT_SRC=3rdparty
BUILD_DIR=$BASE_PATH/$DEPENDENT_SRC/build
INSTALL_DIR=$BASE_PATH/$DEPENDENT_SRC/install
HOST_INSTALL_DIR=$BASE_PATH/$DEPENDENT_SRC/host_install
SRC_DIR=$BASE_PATH/$DEPENDENT_SRC/source

case $PLATFORM in
     enphub3 )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_REF_BCM7346_LNUX_02/platform_cfg/linux/compiler/stbgcc-4.8-0.5
     XHOST=mipsel-linux-uclibc
     ;;

     enpkb9 )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_SKYNZ_KAONNS1120_BCM7356_LNUX_01/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_22
     XHOST=mipsel-linux-uclibc
     ;;

     sdpkb1_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_KAON_BCM_MIPS4K_LNUX_SKYNZ_01/platform_cfg/linux/compiler/brcm_gcc_x86_linux_06
     XHOST=mipsel-linux-gnu
     ;;

     aophysb2_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_06/platform_cfg/linux/compiler/brcm_gcc_x86_linux_06
     XHOST=mipsel-linux-gnu
     ;;

     enphysb3_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_06/platform_cfg/linux/compiler/brcm_gcc_x86_linux_06
     XHOST=mipsel-linux-gnu
     ;;

     aozhykb1_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_KAON_BCM73571_AARCH64_LNUX_ASTRO_01/platform_cfg/linux/compiler/stbgcc-6.3-1.8
     XHOST=aarch64-linux
     ;;

     aozhysb1_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_SAM_BCM73571_AARCH64_LNUX_ASTRO_01/platform_cfg/linux/compiler/stbgcc-6.3-1.7
     XHOST=aarch64-linux
     ;;

     ibbr7268 )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_REF_IBBR_BCM97268_BCM7268_LNUX_01/platform_cfg/linux/compiler/stbgcc-4.8-1.6
     XHOST=aarch64-linux-gnu
     ;;

     ibbr7271s1 )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_REF_BCM97271_BCM7271_LNUX_01/platform_cfg/linux/compiler/stbgcc-6.3-1.2
     XHOST=aarch64-unknown-linux-gnueabi
     ;;

     aophysb3_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08/platform_cfg/linux/compiler/stbgcc-6.3-1.8
     XHOST=aarch64-linux
     ;;

     enphysb4_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08/platform_cfg/linux/compiler/brcm_gcc_x86_linux_07
     XHOST=aarch64-unknown-linux-gnueabi
     ;;

     biphyskm1_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_SKYWORTH_MTK_K8_AARCH64_LNUX_BHARTI_01/platform_cfg/linux/compiler/mtk_gcc_x86_linux_01
     XHOST=aarch64-linux-gnu
     ;;

     enphysb1_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08/platform_cfg/linux/compiler/brcm_gcc_x86_linux_07
     XHOST=aarch64-unknown-linux-gnueabi
     ;;

     hmgtb1 )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_TCH_HMG_BCM7278_ARM_LNUX_SKYMX_01/platform_cfg/linux/compiler/stbgcc-6.3-1.2
     XHOST=aarch64-unknown-linux-gnueabi
     ;;

     aophysb5_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_SAM_BCM72180_AARCH64_LNUX_ASTRO_09/platform_cfg/linux/compiler/stbgcc-6.3-1.7
     XHOST=aarch64-linux
     ;;

     unozhymtk1_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_MTK_K6_AARCH64_LNUX_UNO_01/platform_cfg/linux/compiler/mtk_gcc_x86_linux_01
     XHOST=aarch64-linux-gnu
     ;;

     unozhymtk2_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_MTK_K8_AARCH64_LNUX_UNO_01/platform_cfg/linux/compiler/mtk_gcc_x86_linux_01
     XHOST=aarch64-linux-gnu
     ;;

     bnphykb1_IVP )
     TOOLCHAIN_PATH=$BASE_PATH/../BLD_KAON_BCM_72180_AARCH64_LINUX_BEIN_01/platform_cfg/linux/compiler/stbgcc-8.3-0.4
     XHOST=aarch64-linux
     ;;

     * )
     echo "ERROR : $PLATFORM platfrom is not supported yet!"
     usage
esac

runCmdAndCheck "mkdir -p $DEPENDENT_SRC" "0"
runCmdAndCheck "mkdir -p $BUILD_DIR" "0"
runCmdAndCheck "mkdir -p $INSTALL_DIR" "0"
runCmdAndCheck "mkdir -p $SRC_DIR" "0"

LIBICU_SRC=/auto/spvss-evo-bin1/Published/code/libicu/57_1/icu4c-57_1-src.tgz
DBUS_SRC=/auto/spvss-evo-bin1/Published/code/libdbus/V1_8/dbus-1.8.22.tar.gz
EXPAT_SRC=/auto/spvss-evo-bin1/Published/code/libdbus/V1_8/expat-2.2.4.tar.gz
user=$(whoami)
LIBDBUS_CPP_SRC=ssh://$user@gerrit-bgl01.synamedia.com:29418/libdbuscpp
HARFBUZZ_SRC=https://github.com/harfbuzz/harfbuzz.git
ZLIB_SRC=$BASE_PATH/../Graphics/libShared/zlib


MODULE=expat
echo "Building $MODULE"
runCmdAndCheck "mkdir -p $SRC_DIR/$MODULE $BUILD_DIR/$MODULE/host" "0"
runCmdAndCheck "tar -xzf $EXPAT_SRC -C $SRC_DIR/$MODULE --strip-components=1" "0"
runCmdAndCheck "cd $BUILD_DIR/$MODULE/host" "0"
runCmdAndCheck "$SRC_DIR/$MODULE/configure --prefix=$HOST_INSTALL_DIR 2>&1 | tee config.txt" "0"
runCmdAndCheck "make 2>&1 | tee build.txt" "0"
runCmdAndCheck "make install 2>&1 | tee inst_log.txt" "0"

MODULE=dbus
echo "Building $MODULE"
runCmdAndCheck "mkdir -p $SRC_DIR/$MODULE $BUILD_DIR/$MODULE/host" "0"
runCmdAndCheck "tar -xzf $DBUS_SRC -C $SRC_DIR/$MODULE --strip-components=1" "0"
runCmdAndCheck "cd $BUILD_DIR/$MODULE/host" "0"
runCmdAndCheck "$SRC_DIR/$MODULE/configure --prefix=$HOST_INSTALL_DIR --disable-verbose-mode --disable-doxygen-docs --without-x --disable-tests --without-valgrind CFLAGS=-I$HOST_INSTALL_DIR/include LDFLAGS=-L$HOST_INSTALL_DIR/lib 2>&1 | tee config.txt" "0"
runCmdAndCheck "make 2>&1 | tee build.txt" "0"
runCmdAndCheck "make install 2>&1 | tee inst_log.txt" "0"

MODULE=libdbuscpp
echo "Building $MODULE"
runCmdAndCheck "mkdir -p $SRC_DIR/$MODULE $BUILD_DIR/$MODULE/host" "0"
runCmdAndCheck "rm -rf $SRC_DIR/$MODULE" "0"
runCmdAndCheck "git clone $LIBDBUS_CPP_SRC $SRC_DIR/$MODULE" "0"
runCmdAndCheck "cd $BUILD_DIR/$MODULE/host" "0"
runCmdAndCheck "$SRC_DIR/$MODULE/configure --prefix=$HOST_INSTALL_DIR --enable-glib=no --enable-ecore=no --enable-examples=no --enable-tests=no CFLAGS=-I$HOST_INSTALL_DIR/include CXXFLAGS=-I$HOST_INSTALL_DIR/include LIBS='-ldbus-1 -lexpat' LDFLAGS=-L$HOST_INSTALL_DIR/lib 2>&1 | tee config.txt" "0"
runCmdAndCheck "make 2>&1 | tee build.txt" "0"
runCmdAndCheck "make install 2>&1 | tee inst_log.txt" "0"

if [ ${QTWEBKIT} == "yes" ]
then
    MODULE=libicu
    echo "Building $MODULE "
    runCmdAndCheck "mkdir -p $SRC_DIR/$MODULE" "0"
    runCmdAndCheck "tar -xzf $LIBICU_SRC -C $SRC_DIR/$MODULE --strip-components=1" "0"
    # For arm targets, libicu should be linked with libc libraries atleaset
    # This is a toolchain limitation
    # see this link for more details - https://bugs.debian.org/cgi-bin/bugreport.cgi?bug=653457
    # For now we don't have a way to patch and build so runnig sed command to insert a '#' (comment chracter)
    if [ [  ${PLATFORM} == "ibbr7252s1" ] || [  ${PLATFORM} == "ibbr7252s3" ] ]
    then
        runCmdAndCheck "sed -ie 's/^LDFLAGSICUDT/#LDFLAGSICUDT/' $SRC_DIR/$MODULE/source/config/mh-linux" "0"
    fi
    runCmdAndCheck "mkdir -p $BUILD_DIR/$MODULE/host" "0"
    runCmdAndCheck "cd $BUILD_DIR/$MODULE/host" "0"
    runCmdAndCheck "$SRC_DIR/$MODULE/source/runConfigureICU Linux --prefix=$HOST_INSTALL_DIR 2>&1 | tee config.txt" "0"
    runCmdAndCheck "make 2>&1 | tee buildlog.txt" "0"
    runCmdAndCheck "make install 2>&1 | tee inst_log.txt" "0"
fi

## Cross Compilation flags
export PATH=$TOOLCHAIN_PATH/bin:$PATH


if [ ${QTWEBKIT} == "yes" ]
then
    MODULE=libicu
    runCmdAndCheck "mkdir -p $BUILD_DIR/$MODULE/target" "0"
    runCmdAndCheck "cd $BUILD_DIR/$MODULE/target" "0"
    runCmdAndCheck "$SRC_DIR/$MODULE/source/configure --host=$XHOST --with-cross-build=$BUILD_DIR/$MODULE/host --prefix=/NDS 2>&1 | tee config.txt" "0"
    runCmdAndCheck "make 2>&1 | tee buildlog.txt" "0"
    runCmdAndCheck "make DESTDIR=$INSTALL_DIR install 2>&1 | tee inst_log.txt" "0"

    export LIBICU_PATH=$INSTALL_DIR/NDS
fi

MODULE=expat
echo "Building $MODULE"
runCmdAndCheck "mkdir -p $BUILD_DIR/$MODULE/target" "0"
runCmdAndCheck "cd $BUILD_DIR/$MODULE/target" "0"
runCmdAndCheck "$SRC_DIR/$MODULE/configure --prefix=/NDS --host=$XHOST 2>&1 | tee config.txt" "0"
runCmdAndCheck "make 2>&1 | tee build.txt" "0"
runCmdAndCheck "make DESTDIR=$INSTALL_DIR install 2>&1 | tee inst_log.txt" "0"

MODULE=dbus
echo "Building $MODULE"
runCmdAndCheck "mkdir -p $BUILD_DIR/$MODULE/target" "0"
runCmdAndCheck "cd $BUILD_DIR/$MODULE/target" "0"
runCmdAndCheck "$SRC_DIR/$MODULE/configure --prefix=/NDS --host=$XHOST --disable-verbose-mode --disable-doxygen-docs --without-x --disable-tests --without-valgrind CFLAGS=-I$INSTALL_DIR/NDS/include LIBS='-lpthread'  LDFLAGS=-L$INSTALL_DIR/NDS/lib 2>&1 | tee config.txt" "0"
runCmdAndCheck "make 2>&1 | tee build.txt" "0"
runCmdAndCheck "make DESTDIR=$INSTALL_DIR install 2>&1 | tee inst_log.txt" "0"

MODULE=libdbuscpp
echo "Building $MODULE"
runCmdAndCheck "mkdir -p $BUILD_DIR/$MODULE/target" "0"
runCmdAndCheck "cd $BUILD_DIR/$MODULE/target" "0"
runCmdAndCheck "$SRC_DIR/$MODULE/configure --prefix=/NDS --host=$XHOST --enable-glib=no --enable-ecore=no --enable-examples=no --enable-tests=no  CFLAGS=-I$INSTALL_DIR/NDS/include CXXFLAGS=-I$INSTALL_DIR/NDS/include LIBS='-ldbus-1 -lexpat -lpthread' LDFLAGS=-L$INSTALL_DIR/NDS/lib dbus_LIBS=\"-L$INSTALL_DIR/NDS/lib\" dbus_CFLAGS=\"-I$INSTALL_DIR/NDS/include/dbus-1.0 -I$INSTALL_DIR/NDS/lib/dbus-1.0/include\" 2>&1 | tee config.txt" "0"
runCmdAndCheck "make 2>&1 | tee build.txt" "0"
runCmdAndCheck "make DESTDIR=$INSTALL_DIR install 2>&1 | tee inst_log.txt" "0"

MODULE=harfbuzz-ng
echo "Building $MODULE"
runCmdAndCheck "mkdir -p $SRC_DIR/$MODULE $BUILD_DIR/$MODULE/target" "0"
runCmdAndCheck "rm -rf $SRC_DIR/$MODULE" "0"
runCmdAndCheck "git clone --depth 1 --branch 1.0.6 $HARFBUZZ_SRC $SRC_DIR/$MODULE" "0"
runCmdAndCheck "cd $BUILD_DIR/$MODULE/target" "0"
runCmdAndCheck "git -C $SRC_DIR/$MODULE apply $BASE_PATH/patches/$MODULE/*.patch" "0"
runCmdAndCheck "$SRC_DIR/$MODULE/autogen.sh --prefix=/NDS --host=$XHOST --without-gobject --without-cairo --without-icu --without-fontconfig --disable-shared 2>&1 | tee config.txt" "0"
runCmdAndCheck "make 2>&1 | tee build.txt" "0"
runCmdAndCheck "make DESTDIR=$INSTALL_DIR install" "0"

MODULE=zlib
echo "Building $MODULE"
runCmdAndCheck "cd $ZLIB_SRC" "0"
runCmdAndCheck "COMPILER=$XHOST-gcc LDSHAREDFLAG=$XHOST-gcc CPPFLAG=$XHOST-g++ make" "0"
runCmdAndCheck "cp -a $ZLIB_SRC/*.so* $INSTALL_DIR/NDS/lib" "0"
runCmdAndCheck "cp -a $ZLIB_SRC/zconf.h $ZLIB_SRC/zlib.h $INSTALL_DIR/NDS/include" "0"

echo "PATH is --> $PATH"
echo "Building Qt"
cd $BASE_PATH/build
./extract-sources.sh
export BASE_BIN_PATH=$INSTALL_DIR/NDS
export DBUS_PATH=$INSTALL_DIR/NDS
export HOST_LIB_PATH=$HOST_INSTALL_DIR

./evomakecomponent.sh $make_args

