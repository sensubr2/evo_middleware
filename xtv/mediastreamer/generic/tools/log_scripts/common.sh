#!/bin/sh

requires_fusion()
{
    is_fusion=`grep MSM_MS $1 -m 1`
    if [ -z "$is_fusion" ] ; then
        echo $0 only runs on fusion logs
	exit 1
    fi

}

requires_info()
{
    has_info=`grep "!INFO  -MSM_MS" $1 -m 1`
    if [ -z "$has_info" ] ; then
	echo $0: Can not run this script withoutp INFO level debug
	exit 1
    fi
}


PREFIX_PATTERN="\([0-9]*\).*\^.*\([0-9]\{4,4\}\.[0-9]*\)"
