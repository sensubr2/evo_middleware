#!/bin/sh
#
#

if [ "$1" = "" ]; then
 echo ERROR: Syntax for this script is:
 echo "./copy_gcov.sh <PATH>"
 echo "where <PATH> is the location of a valid ums_build_vars.sh."
 exit
fi

if [ ! -e $1 ]; then
 echo ERROR: File $1 not found, aborting...
 exit
fi

source $1

if [ "${PLAT}" != "NDS_INTEL_X86_LNUX_FLIP_01" ]; then
 # Check for the TAR archive of gcdas
 TARGZ_UMS=$ROOT/$PLAT/$ENDIAN/fs/NDS/gcdas.tar.gz
 TARGZ_US=$ROOT/$PLAT/$ENDIAN/fs/NDS/results/gcdas.tar.gz

 if [ -e $TARGZ_UMS ]; then
  TARGZ=$TARGZ_UMS
 elif [ -e $TARGZ_US ]; then
  TARGZ=$TARGZ_US
 else
  echo ERROR: Cannot find $TARGZ_UMS or $TARGZ_US, aborting...
  echo Make sure you have run copy_gcov.sh on the target.
  exit
 fi

 # untar the gcdas into the build path
 tar -zxf $TARGZ -C $ROOT
fi

GCOV_OUTPUT=$ROOT/$PLAT/$ENDIAN/release/components/common_middleware/ums
OUTDIR=html

cd ${GCOV_OUTPUT}
lcov -d . -c -o lcov.info
genhtml -o ${OUTDIR} lcov.info

HOST=`uname -n`
echo
echo ------
echo Browseable line and branch coverage:
echo file://///${HOST}${GCOV_OUTPUT}/${OUTDIR}/index.html
