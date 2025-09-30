#!/bin/bash

function printstep
{
    echo ''
    echo '===================='
    echo "$1"
    echo '===================='
}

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

function CheckToolAndVersion
{

       TmpTool=$1
       eval which $TmpTool
       RETVAL=$?
       if [ $RETVAL -ne 0 ]
       then   echo "======> $TmpTool not in Path"
       else   WhichTmpTool=`which $TmpTool`
              echo "## Which $TmpTool : $WhichTmpTool"
              echo "## Version of $TmpTool : `eval $WhichTmpTool --version`"
       fi
}


##########
# MAIN
##########

## Add PATH of git binary to PATH:
PATH=$PATH:/router/bin::/usr/cisco/bin:/bin:/usr/bin
#Absolute path of component root
COMPONENT_ROOT_WKQT5=`cd "${PWD}/../../.."; pwd`
NBCORES=$(grep -c processor /proc/cpuinfo)
MAKEARGS="-j$NBCORES"
NDS_BUILD_TYPE_DEFAULT=

case $NDS_PLATFORM in
     REF_BCM7346_LNUX_01 )
     TARGET_PLATFORM=enphub1
     ;;

     REF_BCM7346_LNUX_02 )
     TARGET_PLATFORM=enphub3
     ;;

     IB_BCM97252S_BCM7252S_LNUX_01 )
     TARGET_PLATFORM=ibbr7252s1
     ;;

     SKYNZ_KAONNS1120_BCM7356_LNUX_01 )
     TARGET_PLATFORM=enpkb9
     ;;

     KAON_BCM_MIPS4K_LNUX_SKYNZ_01 )
     TARGET_PLATFORM=sdpkb1_IVP
     ;;

     KAON_BCM_MIPS4K_LNUX_SKYNZ_01 )
     TARGET_PLATFORM=aophysb4_IVP
     ;;

     SAM_BCM_MIPS4K_LNUX_ASTRO_06 )
     TARGET_PLATFORM=aophysb2_IVP
     ;;

     KAON_BCM73571_AARCH64_LNUX_ASTRO_01 )
     TARGET_PLATFORM=aozhykb1_IVP
     ;;

     SAM_BCM72180_AARCH64_LNUX_ASTRO_09 )
     TARGET_PLATFORM=aophysb5_IVP
     ;;

     SAM_BCM73571_AARCH64_LNUX_ASTRO_01 )
     TARGET_PLATFORM=aozhysb1_IVP
     ;;

     REF_IBBR_BCM97268_BCM7268_LNUX_01 )
     TARGET_PLATFORM=ibbr7268
     ;;

     REF_BCM97271_BCM7271_LNUX_01 )
     TARGET_PLATFORM=ibbr7271s1
     ;;

     SAM_BCM_AARCH64_LNUX_ASTRO_08 )
     TARGET_PLATFORM=aophysb3_IVP
     ;;

     SKYWORTH_MTK_K8_AARCH64_LNUX_BHARTI_01 )
     TARGET_PLATFORM=biphyskm1_IVP
     ;;

     TCH_HMG_BCM7278_ARM_LNUX_SKYMX_01 )
     TARGET_PLATFORM=hmgtb1
     ;;

     MTK_K6_AARCH64_LNUX_UNO_01 )
     TARGET_PLATFORM=unozhymtk1_IVP
     ;;

     MTK_K8_AARCH64_LNUX_UNO_01 )
     TARGET_PLATFORM=unozhymtk2_IVP
     ;;

     KAON_BCM_72180_AARCH64_LINUX_BEIN_01 )
     TARGET_PLATFORM=bnphykb1_IVP
     ;;

     * )
     echo "Not supported platform for this script, need to add it"
     exit -1
esac



echo "### NDS platform is: $NDS_PLATFORM ###"
echo "### TARGET platform is: $TARGET_PLATFORM ###"

[ -n "$EXTRA" ] && echo "Extra argument is : $EXTRA"

#Default values, if not defined in EXTRA section
[ -z "$NDS_BUILD_TYPE" ] && NDS_BUILD_TYPE="release"
[ -z "$CISCO_PROFILE" ] && CISCO_PROFILE="hawaii"
[ -z "$CLEAN" ] && CLEAN=0

echo "### CISCO_PROFILE is: $CISCO_PROFILE ###"
echo "### NDS root is :$NDS_ROOT ###"

## export this variable for getpfs API
export BUILD_TYPE=$NDS_BUILD_TYPE

#BUILD_DIR="$COMPONENT_ROOT_WKQT5/build/$NDS_PLATFORM/$NDS_BUILD_TYPE/$CISCO_PROFILE"
#BUILD_DIR="$NDS_BUILD_ROOT/gen/$NDS_PLATFORM/$NDS_BUILD_TYPE/$CISCO_PROFILE"
BUILD_DIR="$NDS_BUILD_ROOT/gen"
QT_BUILD_DIR="$BUILD_DIR/qt"
QTSVG_BUILD_DIR="$BUILD_DIR/qtsvg"
WEBKIT_BUILD_DIR="$BUILD_DIR/webkit"
WEBKIT_OUTPUTDIR="$WEBKIT_BUILD_DIR" # WEBKIT_OUTPUTDIR looks to be the mandatory name for this variable

echo "Global build|generation directory: $BUILD_DIR"
runCmdAndCheck "mkdir -p $QT_BUILD_DIR $QTSVG_BUILD_DIR $WEBKIT_BUILD_DIR" "0"

if [ ${QTWEBKIT} == "yes" ]
then

    # Create directories for LIBICU build- if necessary
    #LIBICU
    if [ -z "$LIBICU_PATH" ]
    then
      ## Default Lib for Evolution Projects
      DEF_LIB_ICU="/auto/spvss-evo-bin1/Published/code/libicu/56_1"
      if [ -d "$DEF_LIB_ICU/$TARGET_PLATFORM" ]
      then
        # Get the latest version of Lib. It will be stored in V1 .. version
        # Need to modify the versioning as V000 to V001 etc
        LATEST_LIB=`ls $DEF_LIB_ICU/$TARGET_PLATFORM | awk ' { print $NF } ' `;
        ICU_PATH="$DEF_LIB_ICU/$TARGET_PLATFORM/$LATEST_LIB/$NDS_BUILD_TYPE"
        runCmdAndCheck "mkdir -p $NDS_ROOT/../libicu" "0"
        runCmdAndCheck "cp -rf $ICU_PATH $NDS_ROOT/../libicu/." "0"
        export LIBICU_PATH="$NDS_ROOT/../libicu/$NDS_BUILD_TYPE"
      fi
    fi
    printstep 'Checking libicuio.so is available in $LIBICU_PATH. Retrieve/Built if not'
    if [ -f "$LIBICU_PATH/lib/libicuio.so" ]
    then
      echo "ICU libs found in $LIBICU_PATH"
    else
      echo "ICU libs not found => Extracting it from artifactory / Building ..."
      runCmdAndCheck "cd $COMPONENT_ROOT_WKQT5/build/nds" "0"
      BUILD_DIR_ICU="$BUILD_DIR/LIBICU"
      runCmdAndCheck "mkdir -p $BUILD_DIR_ICU" "0"
      runCmdAndCheck "./tamias -r -o $BUILD_DIR_ICU --target $TARGET_PLATFORM --mode $NDS_BUILD_TYPE" "0"

       if [ -f "$LIBICU_PATH/lib/libicuio.so" ]
       then
           echo " LIBICU retrieval has been OK"
       else
           echo "Force LIBICU rebuild"
           runCmdAndCheck "cd ../../../../THIRD_PARTY_LIBS_2/LIBICU/build/nds" "0"
           echo " PWD is $PWD "
           runCmdAndCheck "./makecmtcomponent.sh -ci_target $TARGET_PLATFORM -o $BUILD_DIR_ICU --mode $NDS_BUILD_TYPE" "0"
           runCmdAndCheck "cd $COMPONENT_ROOT_WKQT5" "0"
       fi


      export LIBICU_PATH="$BUILD_DIR_ICU/LIBICU/dist/$TARGET_PLATFORM/full/$NDS_BUILD_TYPE/usr/local"
      #Check dependancies have been retrieved, or built.
      runCmdAndCheck "find $LIBICU_PATH/lib/libicuio.so" "0"
    fi

fi
########################
### Add DBUS library
#######################
if [ -z "$BASE_BIN_PATH" ]
then
  export BASE_BIN_PATH="/auto/spvss-evo-bin1/Published/code"
fi

if [ -z "$DBUS_PATH" ]
then
  export DBUS_PATH="qtqml_libs/release/DBUS/install"
fi

###

PYTHON_DIR="$COMPONENT_ROOT_WKQT5/python/bin"
GPERF_IBDIR="/auto/spvss-evo-bin1/Published/code/utils/gperf/3.0.4/bin"
GPERF_CIDIR="/opt/softs/workshop/current/bin/gperf/bin"
PERL_PATH="$COMPONENT_ROOT_WKQT5/perl"
BISON_DIR="$COMPONENT_ROOT_WKQT5/bison/install/bin"
FLEX_DIR="$COMPONENT_ROOT_WKQT5/flex/install/bin"
RUBY_DIR="`$COMPONENT_ROOT_WKQT5/ruby/scripts/manageRubyPath.sh`"
export PERL5LIB=$PERL_PATH/lib
export PATH=$PERL_PATH/bin:$PYTHON_DIR:$GPERF_IBDIR:$GPERF_CIDIR:$FLEX_DIR:$RUBY_DIR/bin:$PATH
export LD_LIBRARY_PATH=$RUBY_DIR/lib:$LD_LIBRARY_PATH
CheckToolAndVersion "python"
CheckToolAndVersion "perl"
CheckToolAndVersion "gperf"
CheckToolAndVersion "ruby"
CheckToolAndVersion "bison"

# Get Qt and WebKit configuration options. This will set QT_OPTIONS and WK_OPTIONS
runCmdAndCheck "source $COMPONENT_ROOT_WKQT5/cmcwk/cfg/getoptions.sh --profile $CISCO_PROFILE --middleware evolution_qt5 --platform $NDS_PLATFORM --mode $NDS_BUILD_TYPE" "0"

# Handle --clean flag
if [ "$CLEAN" = 1 ]
then
    printstep 'Cleaning Qt'
    runCmdAndCheck "cd $QT_BUILD_DIR" "0"
    runCmdAndCheck "make clean confclean" "0"    # Clear any previous build and configuration
    runCmdAndCheck "rm -f Makefile config.status" "0"

    printstep 'Cleaning WebKit'
    runCmdAndCheck "rm -rf $WEBKIT_BUILD_DIR/" "0"

    printstep 'Cleaning build directory'
    runCmdAndCheck "rm -rf $BUILD_DIR/" "0"
fi

QTARCH=$ARCH
if [ $QTARCH = "i686-cm" ]
then
    QTARCH="i386"
fi

#INSTALL_ROOT=$NDS_BUILD_ROOT/$NDS_BUILD_TYPE/$CISCO_PROFILE
INSTALL_ROOT=$NDS_BUILD_ROOT
INSTALL_PREFIX="/NDS"

if [ "$NDS_PLATFORM_ENDIAN" = "LittleEndian" ]
then
    QTENDIANESS=-little-endian
else
    QTENDIANESS=-big-endian
fi

MKSPEC="cisco/evolution/linux-$QTARCH-$NDS_PLATFORM-g++"

#################
### Qt
#################

cd $QT_BUILD_DIR

# Configuring Qt
printstep 'Configuring Qt'
if [ ! -e config.status ]
then
    #$COMPONENT_ROOT_WKQT5/qtbase/configure \
    #  -v \
    #  -xplatform $MKSPEC \
    #  -platform linux-g++-32 \
    #  -prefix $INSTALL_PREFIX \
    #  $QT_OPTIONS \
    #|| exit $?
    runCmdAndCheck "$COMPONENT_ROOT_WKQT5/qtbase/configure -verbose -xplatform $MKSPEC -platform linux-g++-32 -prefix $INSTALL_PREFIX $QT_OPTIONS" "0"
else
    echo 'Qt is already configured.'
fi


# Building Qt
printstep 'Building Qt'
runCmdAndCheck "make $MAKEARGS" "0"

printstep 'Installing Qt'
runCmdAndCheck "make install INSTALL_ROOT=$INSTALL_ROOT" "0"

#Checks
runCmdAndCheck "find $INSTALL_ROOT/$INSTALL_PREFIX/lib/libQt5Gui.so" "0"
runCmdAndCheck "find $INSTALL_ROOT/$INSTALL_PREFIX/bin/qmake" "0"
runCmdAndCheck "file $INSTALL_ROOT/$INSTALL_PREFIX/bin/qmake" "0"
export PATH="$INSTALL_ROOT/$INSTALL_PREFIX/bin:$PATH"
CheckToolAndVersion "qmake"


#################
### QT SVG
#################

printstep "Building QtSvg"
runCmdAndCheck "cd $QTSVG_BUILD_DIR" "0"
runCmdAndCheck "$QT_BUILD_DIR/bin/qmake $COMPONENT_ROOT_WKQT5/qtsvg/qtsvg.pro" "0"
runCmdAndCheck "make $MAKEARGS" "0"

printstep "Installing QtSvg"
runCmdAndCheck "make install INSTALL_ROOT=$INSTALL_ROOT" "0"
runCmdAndCheck "find $INSTALL_ROOT/$INSTALL_PREFIX/lib/libQt5Svg.so" "0"

# qmake reads qt.conf to find the Qt installation
echo "[Paths]" > $INSTALL_ROOT/$INSTALL_PREFIX/bin/qt.conf
echo "Prefix = $INSTALL_ROOT/$INSTALL_PREFIX" >> $INSTALL_ROOT/$INSTALL_PREFIX/bin/qt.conf
export PATH=$INSTALL_ROOT/$INSTALL_PREFIX/bin:$PATH

##TODO: Make the below as a function.

#################
### qtdeclarative
#################
QTDECL_BUILD_DIR="$BUILD_DIR/qtdeclarative"
printstep "Building QtDeclarative"
runCmdAndCheck "mkdir -p $QTDECL_BUILD_DIR" "0"
runCmdAndCheck "cd $QTDECL_BUILD_DIR" "0"
runCmdAndCheck "qmake $COMPONENT_ROOT_WKQT5/qtdeclarative/qtdeclarative.pro" "0"
runCmdAndCheck "make $MAKEARGS" "0"

printstep "Installing QtDeclarative"
runCmdAndCheck "make install" "0"
runCmdAndCheck "find $INSTALL_ROOT/$INSTALL_PREFIX/lib/libQt5Quick.so" "0"

#################
### qtgraphicaleffects
#################
QTGFXEFFECT_BUILD_DIR="$BUILD_DIR/qtgraphicaleffects"
printstep "Building qtgraphicaleffects"
runCmdAndCheck "mkdir -p $QTGFXEFFECT_BUILD_DIR" "0"
runCmdAndCheck "cd $QTGFXEFFECT_BUILD_DIR" "0"
runCmdAndCheck "qmake $COMPONENT_ROOT_WKQT5/qtgraphicaleffects/qtgraphicaleffects.pro" "0"
runCmdAndCheck "make $MAKEARGS" "0"

printstep "Installing qtgraphicaleffects"
runCmdAndCheck "make install" "0"
# Since it copies the QML files, no need to check any SO creation.

#################
### qtquickcontrols
#################
QTQUICK_BUILD_DIR="$BUILD_DIR/qtquickcontrols"
printstep "Building qtquickcontrols"
runCmdAndCheck "mkdir -p $QTQUICK_BUILD_DIR" "0"
runCmdAndCheck "cd $QTQUICK_BUILD_DIR" "0"
runCmdAndCheck "qmake $COMPONENT_ROOT_WKQT5/qtquickcontrols/qtquickcontrols.pro" "0"
runCmdAndCheck "make $MAKEARGS" "0"

printstep "Installing qtquickcontrols"
runCmdAndCheck "make install" "0"

#################
### qtmultimedia
#################
QTMM_BUILD_DIR="$BUILD_DIR/qtmultimedia"
printstep "Building qtmultimedia"
runCmdAndCheck "mkdir -p $QTMM_BUILD_DIR" "0"
runCmdAndCheck "cd $QTMM_BUILD_DIR" "0"
runCmdAndCheck "qmake $COMPONENT_ROOT_WKQT5/qtmultimedia/qtmultimedia.pro" "0"
runCmdAndCheck "make $MAKEARGS" "0"

printstep "Installing qtmultimedia"
runCmdAndCheck "make install" "0"

#################
### qtscript
### TODO (pkarnama) This module needs to be removed as its not required for QML 2
#################
QTSCRIPT_BUILD_DIR="$BUILD_DIR/qtscript"
printstep "Building qtscript"
runCmdAndCheck "mkdir -p $QTSCRIPT_BUILD_DIR" "0"
runCmdAndCheck "cd $QTSCRIPT_BUILD_DIR" "0"
runCmdAndCheck "qmake $COMPONENT_ROOT_WKQT5/qtscript/qtscript.pro" "0"
runCmdAndCheck "make $MAKEARGS" "0"

printstep "Installing qtscript"
runCmdAndCheck "make install" "0"

#################
### qtquick1
### TODO (pkarnama) This module needs to be removed as its not required for QML 2
#################
QTQUICK1_BUILD_DIR="$BUILD_DIR/qtquick1"
printstep "Building qtquick1"
runCmdAndCheck "mkdir -p $QTQUICK1_BUILD_DIR" "0"
runCmdAndCheck "cd $QTQUICK1_BUILD_DIR" "0"
runCmdAndCheck "qmake $COMPONENT_ROOT_WKQT5/qtquick1/qtquick1.pro" "0"
runCmdAndCheck "make $MAKEARGS" "0"

printstep "Installing qtquick1"
runCmdAndCheck "make install" "0"

##################
### qtimageformats
##################
QTIMAGEFORMATS_BUILD_DIR="$BUILD_DIR/qtimageformats"
printstep "Building QtImageFormats"
runCmdAndCheck "mkdir -p $QTIMAGEFORMATS_BUILD_DIR" "0"
runCmdAndCheck "cd $QTIMAGEFORMATS_BUILD_DIR" "0"
runCmdAndCheck "qmake $COMPONENT_ROOT_WKQT5/qtimageformats/qtimageformats.pro" "0"
runCmdAndCheck "make $MAKEARGS" "0"

printstep "Installing QtImageFormats"
runCmdAndCheck "make install" "0"
runCmdAndCheck "find $INSTALL_ROOT/$INSTALL_PREFIX/plugins/imageformats/libqwebp.so" "0"

#################
### WebKit
#################
if [ ${QTWEBKIT} == "yes" ]
then
    export QMAKESPEC=$MKSPEC
    runCmdAndCheck "cd $COMPONENT_ROOT_WKQT5/qtwebkit" "0"

    unset QTINC QTLIB
    export SQLITE3SRCDIR="$COMPONENT_ROOT_WKQT5/qtbase/src/3rdparty/sqlite"
    export WEBKIT_BUILD_DIR
    export WEBKIT_OUTPUTDIR
    export WEBKITOUTPUTDIR="$WEBKIT_OUTPUTDIR" # for backward compatibility with older versions of WebKit.


    # Building Webkit
    printstep 'Building WebKit'
    runCmdAndCheck "perl $COMPONENT_ROOT_WKQT5/qtwebkit/Tools/Scripts/build-webkit $WK_OPTIONS --makeargs=$MAKEARGS " "0"
    runCmdAndCheck "find $WEBKIT_BUILD_DIR/*/Source/JavaScriptCore/generated/LLIntAssembly.h" "0"


    printstep 'Installing WebKit'
    if [ "$NDS_BUILD_TYPE" = "release" ] || [ "$NDS_BUILD_TYPE" = "release_dbg" ]
    then
        runCmdAndCheck "cd $WEBKIT_BUILD_DIR/Release" "0"
    else
        runCmdAndCheck "cd $WEBKIT_BUILD_DIR/Debug" "0"
    fi
    runCmdAndCheck "make install" "0"

    ###########################################
    # Preparing artefacts
    # qt has been installed in $INSTALL_ROOT/$INSTALL_PREFIX
    # Webkit has been installed in ?$WEBKIT_BUILD_DIR/Release OR $WEBKIT_BUILD_DIR/Debug
    # Libs ICU have been installed in $LIBICU_PATH/lib
    # SVG has been installed in $INSTALL_ROOT/$INSTALL_PREFIX

    ## copy binaries from Webkit to qt tree
    runCmdAndCheck "cp -a bin/* $INSTALL_ROOT/$INSTALL_PREFIX/bin" "0"
    runCmdAndCheck "cp -a lib/* $INSTALL_ROOT/$INSTALL_PREFIX/lib" "0"

    ## copy binaries from ICU to qt tree
    runCmdAndCheck "cp -a $LIBICU_PATH/* $INSTALL_ROOT/$INSTALL_PREFIX" "0"
else
    echo "INFO : compil_webkitqt5.sh, Building with QTWEBKIT as $QTWEBKIT "
    runCmdAndCheck "cp -a $BASE_BIN_PATH/* $INSTALL_ROOT/$INSTALL_PREFIX" "0"
fi

if [ ! -z "$HOST_LIB_PATH" ]
then
  runCmdAndCheck "mv $INSTALL_ROOT/$INSTALL_PREFIX/bin/dbusxx-xml2cpp $INSTALL_ROOT/$INSTALL_PREFIX/bin/dbusxx-xml2cpp-target" "0"
  runCmdAndCheck "cp -a $HOST_LIB_PATH/bin/dbusxx-xml2cpp $INSTALL_ROOT/$INSTALL_PREFIX/bin" "0"
  runCmdAndCheck "mv $INSTALL_ROOT/$INSTALL_PREFIX/bin/dbusxx-introspect $INSTALL_ROOT/$INSTALL_PREFIX/bin/dbusxx-introspect-target" "0"
  runCmdAndCheck "cp -a $HOST_LIB_PATH/bin/dbusxx-introspect $INSTALL_ROOT/$INSTALL_PREFIX/bin" "0"
else
  printstep 'HOST_LIB_PATH is not defined'
fi

if [ "$NDS_BUILD_TYPE" == "release_dbg" ]
then
  ## copy unstripped libs
  printstep 'Copy unstripped libs'
  runCmdAndCheck "mkdir -p $INSTALL_ROOT/$INSTALL_PREFIX/unstripped_lib" "0"
  runCmdAndCheck "cp -a lib/*.so* $INSTALL_ROOT/$INSTALL_PREFIX/unstripped_lib" "0"
  runCmdAndCheck "cp -a $QT_BUILD_DIR/lib/*.so* $INSTALL_ROOT/$INSTALL_PREFIX/unstripped_lib" "0"
fi


## Generate cmcwebkitqt.h
printstep 'Generate cmcwebkitqt.h'
TmpHeaderCmcwebkitqt="$INSTALL_ROOT/$INSTALL_PREFIX/qtglue/include/cmcwebkitqt.h"
runCmdAndCheck "rm -f $TmpHeaderCmcwebkitqt" "0"
runCmdAndCheck "mkdir -p $INSTALL_ROOT/$INSTALL_PREFIX/qtglue/include" "0"
runCmdAndCheck "$COMPONENT_ROOT_WKQT5/cmcwk/cfg/generate_cmcwebkitqt_header.sh \"cisco-5-*\" \"$COMPONENT_ROOT_WKQT5/cmcwk\" \"$COMPONENT_ROOT_WKQT5/qtbase\" \"$COMPONENT_ROOT_WKQT5/qtwebkit\" > \"$INSTALL_ROOT/$INSTALL_PREFIX/qtglue/include/cmcwebkitqt.h\"" "0"

if [ "$ARTIF" = 1 ]
then
	## POST PROCESS: Remove the un-necessary
	runCmdAndCheck "find $INSTALL_ROOT/$INSTALL_PREFIX/mkspecs/* -type d ! -wholename "*cisco*" | xargs rm -rf" "0"
	runCmdAndCheck "rm -f $INSTALL_ROOT/$INSTALL_PREFIX/bin/qt.conf" "0"
fi

## copy the tag file to be visible on CI
runCmdAndCheck "cp $COMPONENT_ROOT_WKQT5/tags $INSTALL_ROOT/$INSTALL_PREFIX" "0"
runCmdAndCheck "chmod 775 $INSTALL_ROOT/$INSTALL_PREFIX/tags" "0"

# delete Qt bundled fonts
runCmdAndCheck "rm -rf $INSTALL_ROOT/$INSTALL_PREFIX/lib/fonts/*" "0"

## strip the libs
if [ "$NDS_BUILD_TYPE" != "debug" ]
then
    echo "PLATFORM_STRIP is: $PLATFORM_STRIP"
    runCmdAndCheck "$PLATFORM_STRIP $INSTALL_ROOT/$INSTALL_PREFIX/lib/*.so*" "0"
fi

if [ "$ARTIF" = 1 ]
then
	## tar the files in $QTDIR/inc and remove this directory
	runCmdAndCheck "cd $INSTALL_ROOT/$INSTALL_PREFIX/" "0"
	runCmdAndCheck "tar zcf include.tar.gz include" "0"
	runCmdAndCheck "sha1sum include.tar.gz > include.tar.gz.sha1" "0"
	runCmdAndCheck "rm -rf $INSTALL_ROOT/$INSTALL_PREFIX/include" "0"


	## prepare artefacts
	runCmdAndCheck "mv $INSTALL_ROOT/$INSTALL_PREFIX/* $INSTALL_ROOT" "0"
	runCmdAndCheck "rmdir $INSTALL_ROOT/$INSTALL_PREFIX" "0"
	#cleanup
	runCmdAndCheck "rm -rf $INSTALL_ROOT/$NDS_PLATFORM" "0"
	runCmdAndCheck "rm -rf $INSTALL_ROOT/gen" "0"
fi
