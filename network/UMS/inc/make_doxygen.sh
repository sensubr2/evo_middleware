#!/bin/sh
#
# This is my best guess as to how our doxygen output is made.
#
# ./make_doxygen.sh [-d] [output_dir]

CF=../../../SYSTEM_BIN/doxygen_win32/config/doxyfile_config_sky

OUTDIR=./
DO_DOT=NO

if [ "$1" = "-d" ] ; then
  DO_DOT=YES
  shift
fi

if [ -n "$1" ] ; then
 OUTDIR=$1/
 mkdir -p $1
fi

DOXY_CONF=${CF} DOXY_OUT=${OUTDIR} DOXY_DOT=${DO_DOT} doxygen doxygen_ums.txt
