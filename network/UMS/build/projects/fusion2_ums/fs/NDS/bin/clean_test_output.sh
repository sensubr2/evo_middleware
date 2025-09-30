#!/bin/sh
#
# Clean up after running test harness

REF_FILE="/NDS/bin/ums_test"

# CUnit output
FILE_LIST="/NDS/CUnitAutomated*.xml "

# Core dumps
FILE_LIST=${FILE_LIST}+" /NDS/bin/core.* "
FILE_LIST=${FILE_LIST}+" /core.* "

# Test suite outputs
FILE_LIST=${FILE_LIST}+" /NDS/bin/test*.xml "
FILE_LIST=${FILE_LIST}+" /test*.xml "

# GCOV output
. /NDS/bin/ums_build_vars.sh
FILE_LIST=${FILE_LIST}+" ${ROOT} "
FILE_LIST=${FILE_LIST}+" /NDS/gcdas.tar.gz "

# Memwatch output
FILE_LIST=${FILE_LIST}+" /NDS/memwatch.log"
FILE_LIST=${FILE_LIST}+" /NDS/config/ums.cfg"

if [ "$1" = "--fixup" ] ; then
#  No stat
#  GID=`stat -c "%g" ${REF_FILE}`
#  UID=`stat -c "%u" ${REF_FILE}`
    USERID=`ls -l ${REF_FILE} | awk '{ print $3 }'`
    GID=`ls -l ${REF_FILE} | awk '{ print $4 }'`

    chown ${USERID}:${GID} ${FILE_LIST}
    chmod 666 ${FILE_LIST}
else
    rm -rf ${FILE_LIST}
fi
