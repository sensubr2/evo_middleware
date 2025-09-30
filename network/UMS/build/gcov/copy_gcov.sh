#!/bin/sh
#
# Copy GCOV .gcda files with appropriate permissions.

BIN=`dirname $0`

if [ ! -e ${BIN}/ums_build_vars.sh ]; then
 echo ERROR: File ums_build_vars.sh not found, aborting...
 exit
fi

source ${BIN}/ums_build_vars.sh

REF_FILE="${BIN}/ums_test"

TMP=`find / -xdev -type d -name ${PLAT}`
LC_ROOT=`dirname ${TMP}`
cd ${LC_ROOT}

FILE_LIST=`find ${PLAT}/${ENDIAN} -name "*.gcda"`

USERID=`ls -l ${REF_FILE} | awk '{ print $3 }'`
GID=`ls -l ${REF_FILE} | awk '{ print $4 }'`

chown ${USERID}:${GID} ${FILE_LIST}
chmod 666 ${FILE_LIST}

tar -cf gcdas.tar ${FILE_LIST}
gzip gcdas.tar

chown ${USERID}:${GID} gcdas.tar.gz
chmod 666 gcdas.tar.gz

mv gcdas.tar.gz /NDS

echo GCOV gcda files archived in /NDS/gcdas.tar.gz

if [ -f "/host/unified_stop.sh" ] ; then
 echo Run /host/unified_stop.sh to transfer GCOV output to the build host for
 echo processing.
fi
