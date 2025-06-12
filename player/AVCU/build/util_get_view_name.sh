#!/bin/bash

# try to determine the clearcase view name

viewname=`cleartool pwv -short -wdview 2>/dev/null`
cleartool_success=$?
if [[ ($cleartool_success == 0) && ($viewname != "** NONE **") ]]; then
	echo $viewname
	exit 0
fi

# If we weren't able to get a result through clearcase, just choose the directory three levels up
# (based on script suggested at http://forums.macosxhints.com/archive/index.php/t-73839.html)
abspath=$(cd ${0%/*} && cd ../../.. && echo $PWD/${0##*/})
pathname=`dirname "$abspath"`
echo `basename $pathname`
exit 0

