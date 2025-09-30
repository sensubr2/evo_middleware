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

#Absolute path of component root
COMPONENT_ROOT_WKQT5=`cd "${PWD}/../../.."; pwd`
NBCORES=$(grep -c processor /proc/cpuinfo)
MAKEARGS="-j$NBCORES"
NDS_BUILD_TYPE_DEFAULT=

case $NDS_PLATFORM in
     DARWIN_SKY97425_BCM7425_LNUX_01 )
     TARGET_PLATFORM=BSKYB-SKY97425-01
     ;;

     UPCH_SAMVGW_INTELGRV_LNUX_01 )
     TARGET_PLATFORM=upgw-sam0601
     ;;

     UPCH_SAMVGW_INTELGRV_LNUX_02 )
     TARGET_PLATFORM=upgw-sam0602
     ;;

     UPCH_SAMIPC_INTELGRV_LNUX_01 )
     TARGET_PLATFORM=UPC-SAMGRVCL-01
     ;;

     UPCH_SAMIPC_INTELGRV_LNUX_02 )
     TARGET_PLATFORM=UPC-SAMGRVCL-02
     ;;

     UPCH_SAMISTB_INTELGRV_LNUX_01 )
     TARGET_PLATFORM=upph-sam0501
     ;;

     UPCH_SAMISTB_INTELGRV_LNUX_02 )
     TARGET_PLATFORM=upph-sam0502
     ;;

     UPCH_CISCOUGW1726_INTELGRV_LNUX_01 )
     TARGET_PLATFORM=UPC-CISGRVGW-01
     ;;

     VOO_CISCOISB8K_BCM7241_LNUX_01 )
     TARGET_PLATFORM=VOO-CISC7241-01
     ;;

     CANALD_KAONCO1200S_BCM7424_LNUX_01 )
     TARGET_PLATFORM=CANALD-KAON7424-01
     ;;

     ZIGGO_CISCOISB9K_BCM7422_LNUX_01 )
     TARGET_PLATFORM=ZIGGO-CISC7422-01
     ;;

     REF_BCM97425_BCM7425_LNUX_01 )
     TARGET_PLATFORM=TRUENTHC-BCM7425-01
     ;;

     REF_BCM97346_BCM7346_LNUX_01 )
     TARGET_PLATFORM=FREADY-BCM7346-03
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

## Modification for getfps API
export BUILD_TYPE=$NDS_BUILD_TYPE

#BUILD_DIR="$COMPONENT_ROOT_WKQT5/build/$NDS_PLATFORM/$NDS_BUILD_TYPE/$CISCO_PROFILE"
#BUILD_DIR="$NDS_BUILD_ROOT/gen/$NDS_PLATFORM/$NDS_BUILD_TYPE/$CISCO_PROFILE"
BUILD_DIR="$NDS_BUILD_ROOT/gen"
QT_BUILD_DIR="$BUILD_DIR/qt"
WEBKIT_BUILD_DIR="$BUILD_DIR/webkit"
WEBKIT_OUTPUTDIR="$WEBKIT_BUILD_DIR" # WEBKIT_OUTPUTDIR looks to be the mandatory name for this variable

echo "Global build|generation directory: $BUILD_DIR"
runCmdAndCheck "mkdir -p $QT_BUILD_DIR $WEBKIT_BUILD_DIR" "0"

#LIBICU
printstep 'Checking libicuio.so is available in LIBICU_PATH. Retrieve/Built if not'
if [ -f "$LIBICU_PATH/lib/libicuio.so" ]
then
  echo "ICU libs found in $LIBICU_PATH"
else
  echo "ICU libs not found => Extracting it from artifactory / Building ..."
  runCmdAndCheck "cd $COMPONENT_ROOT_WKQT5/build/nds" "0"
  BUILD_DIR_ICU="$BUILD_DIR/libicu"
  runCmdAndCheck "mkdir -p $BUILD_DIR_ICU" "0"
  runCmdAndCheck "./tamias -r -o $BUILD_DIR_ICU --target $TARGET_PLATFORM --mode $NDS_BUILD_TYPE" "0"

  if [ "$TARGET_PLATFORM" = "upgw-sam0602" ] || [ "$TARGET_PLATFORM" = "upgw-sam0601" ] || [ "$TARGET_PLATFORM" = "UPC-SAMGRVCL-01" ] || [ "$TARGET_PLATFORM" = "UPC-SAMGRVCL-02" ]  || [ "$TARGET_PLATFORM" = "upph-sam0501" ] || [ "$TARGET_PLATFORM" = "upph-sam0502" ]   || [ "$TARGET_PLATFORM" = "UPC-CISGRVGW-01" ] 
  then
      echo "Extracting LIBICU48 for TARGET: $TARGET_PLATFORM"
      export LIBICU_PATH="$BUILD_DIR_ICU/LIBICU48/dist/$TARGET_PLATFORM/full/$NDS_BUILD_TYPE/usr/local"
  else
     echo "Extracting LIBICU for TARGET: $TARGET_PLATFORM"
     export LIBICU_PATH="$BUILD_DIR_ICU/LIBICU/dist/$TARGET_PLATFORM/full/$NDS_BUILD_TYPE/usr/local"
  fi
  #Check dependancies have been retrieved, or built.
  runCmdAndCheck "find $LIBICU_PATH/lib/libicuio.so" "0"
fi


PYTHON_DIR="$COMPONENT_ROOT_WKQT5/python/bin"
GPERF_DIR="$COMPONENT_ROOT_WKQT5/gperf/bin"
PERL_PATH="$COMPONENT_ROOT_WKQT5/perl"
BISON_DIR="$COMPONENT_ROOT_WKQT5/bison/install/bin"
FLEX_DIR="$COMPONENT_ROOT_WKQT5/flex/install/bin"
RUBY_DIR="`$COMPONENT_ROOT_WKQT5/ruby/scripts/manageRubyPath.sh`"
export PERL5LIB=$PERL_PATH/lib
export PATH=$PERL_PATH/bin:$PYTHON_DIR:$GPERF_DIR:$FLEX_DIR:$RUBY_DIR/bin:$PATH
export LD_LIBRARY_PATH=$RUBY_DIR/lib:$LD_LIBRARY_PATH
CheckToolAndVersion "python"
CheckToolAndVersion "perl"
CheckToolAndVersion "gperf"
CheckToolAndVersion "ruby"
CheckToolAndVersion "bison"

# Get Qt and WebKit configuration options. This will set QT_OPTIONS and WK_OPTIONS
runCmdAndCheck "source $COMPONENT_ROOT_WKQT5/cmcwk/cfg/getoptions.sh --profile $CISCO_PROFILE --middleware fusion_qt5 --platform $NDS_PLATFORM --mode $NDS_BUILD_TYPE" "0"

# Handle --clean flag
if [ "$CLEAN" = "clean" ]
then
    printstep 'Cleaning Qt'
    runCmdAndCheck "cd $QT_BUILD_DIR" "0"
    if [ -e ${QT_BUILD_DIR}/qmake ]
    then
       runCmdAndCheck "make clean confclean" "0"    # Clear any previous build and configuration
       runCmdAndCheck "rm -f Makefile config.status" "0"
    fi

    printstep 'Cleaning WebKit'
    if [ -e $WEBKIT_BUILD_DIR ]
    then
      runCmdAndCheck "rm -rf $WEBKIT_BUILD_DIR/" "0"
    fi

    printstep 'Cleaning build directory'
    if [ -e $BUILD_DIR ]
    then
       runCmdAndCheck "rm -rf $BUILD_DIR/" "0"
    fi


exit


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

MKSPEC="cisco/fusion/linux-$QTARCH-$NDS_PLATFORM-g++"

#######################
### Manage external lib
#######################

export DYNAMIC_LIBS_PATH="$NDS_BUILD_ROOT/$NDS_PLATFORM/$NDS_PLATFORM_ENDIAN/fs/NDS/lib"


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
    runCmdAndCheck "MAKEFLAGS=\"$MAKEARGS\" $COMPONENT_ROOT_WKQT5/qtbase/configure -verbose -xplatform $MKSPEC -platform linux-g++-32 -prefix $INSTALL_PREFIX $QT_OPTIONS" "0"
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
### WebKit
#################

runCmdAndCheck "cd $COMPONENT_ROOT_WKQT5/qtwebkit" "0"

unset QTINC QTLIB
export PATH=$INSTALL_ROOT/$INSTALL_PREFIX/bin:$PATH
export QMAKESPEC=$MKSPEC
export SQLITE3SRCDIR="$COMPONENT_ROOT_WKQT5/qtbase/src/3rdparty/sqlite"
export WEBKIT_BUILD_DIR
export WEBKIT_OUTPUTDIR
export WEBKITOUTPUTDIR="$WEBKIT_OUTPUTDIR" # for backward compatibility with older versions of WebKit.


# qmake reads qt.conf to find the Qt installation
echo "[Paths]" > $INSTALL_ROOT/$INSTALL_PREFIX/bin/qt.conf
echo "Prefix = $INSTALL_ROOT/$INSTALL_PREFIX" >> $INSTALL_ROOT/$INSTALL_PREFIX/bin/qt.conf

# Handle optional qmake args
QMAKEARGS=""
if [ "$NDS_BUILD_TYPE" == "release" ]
then
  ## Enable all-in-one files to reduce QtWebKit library size for release builds.
  QMAKEARGS+=" --qmakearg=CONFIG+=production_build"
  QMAKEARGS+=" --qmakearg=CONFIG+=use_all_in_one_files"
fi

# Building Webkit
printstep 'Building WebKit'
runCmdAndCheck "find $WEBKIT_BUILD_DIR/*/Source/JavaScriptCore/generated/LLIntAssembly.h" "1"
runCmdAndCheck "perl $COMPONENT_ROOT_WKQT5/qtwebkit/Tools/Scripts/build-webkit $WK_OPTIONS --makeargs=$MAKEARGS $QMAKEARGS" "0"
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
# Webkit has been installed in ????????????????????????????????????????????????????????????????????????????????????????? $WEBKIT_BUILD_DIR/Release OR $WEBKIT_BUILD_DIR/Debug
# Libs ICU have been installed in $LIBICU_PATH/lib
# SVG has been installed in $INSTALL_ROOT/$INSTALL_PREFIX
# PNG and JPEG libs have been installed in $DYNAMIC_LIBS_PATH

## copy binaries from Webkit to qt tree
runCmdAndCheck "cp -a bin/* $INSTALL_ROOT/$INSTALL_PREFIX/bin" "0"
## copy binaries from ICU to qt tree
runCmdAndCheck "cp -a $LIBICU_PATH/lib/* $INSTALL_ROOT/$INSTALL_PREFIX/lib" "0"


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
runCmdAndCheck "$COMPONENT_ROOT_WKQT5/cmcwk/cfg/generate_cmcwebkitqt_header.sh \"cisco-5-*\" \"$COMPONENT_ROOT_WKQT5/cmcwk\" \"$COMPONENT_ROOT_WKQT5/qtbase\" \"$COMPONENT_ROOT_WKQT5/qtwebkit\" > \"$INSTALL_ROOT/$INSTALL_PREFIX/qtglue/include/cmcwebkitqt.h\"" "0"

## POST PROCESS: Remove the un-necessary
runCmdAndCheck "find $INSTALL_ROOT/$INSTALL_PREFIX/mkspecs/* -type d ! -wholename "*cisco*" | xargs rm -rf" "0"
runCmdAndCheck "rm -f $INSTALL_ROOT/$INSTALL_PREFIX/bin/qt.conf" "0"


if [ -n "$PNG_PATH" ] || [ -n "$JPEG_PATH" ] 
then
  echo "copying dynamic libs from  $DYNAMIC_LIBS_PATH"
  runCmdAndCheck "cp -a $DYNAMIC_LIBS_PATH/*.so* $INSTALL_ROOT/$INSTALL_PREFIX/lib" "0"
fi

## copy the tag file to be visible on CI
runCmdAndCheck "cp $COMPONENT_ROOT_WKQT5/tags $INSTALL_ROOT/$INSTALL_PREFIX" "0"
runCmdAndCheck "chmod 775 $INSTALL_ROOT/$INSTALL_PREFIX/tags" "0"

## strip the libs 
if [ "$NDS_BUILD_TYPE" != "debug" ]
then
    echo "PLATFORM_STRIP is: $PLATFORM_STRIP"
    runCmdAndCheck "$PLATFORM_STRIP $INSTALL_ROOT/$INSTALL_PREFIX/lib/*.so*" "0"
fi

## tar the files in $QTDIR/inc and remove this directory
runCmdAndCheck "cd $INSTALL_ROOT/$INSTALL_PREFIX/" "0"
runCmdAndCheck "tar zcf include.tar.gz include" "0"
runCmdAndCheck "sha1sum include.tar.gz > include.tar.gz.sha1" "0"
runCmdAndCheck "rm -rf $INSTALL_ROOT/$INSTALL_PREFIX/include" "0"

if [ "$ARTIF" = 1 ]
then
	## prepare artefacts
	runCmdAndCheck "mv $INSTALL_ROOT/$INSTALL_PREFIX/* $INSTALL_ROOT" "0"
	runCmdAndCheck "rmdir $INSTALL_ROOT/$INSTALL_PREFIX" "0"
	#cleanup
	runCmdAndCheck "rm -rf $INSTALL_ROOT/$NDS_PLATFORM" "0"
	runCmdAndCheck "rm -rf $INSTALL_ROOT/gen" "0"
fi
