#!/bin/sh

if [ ! -f src/ms_version.c ] ; then
	echo "This command should be run from ms directory (above src and inc)"
	exit 1
fi

if [ $# -gt 2 ] | [ $# -eq 0 ] ; then
	echo "Usage: $0 <from_baseline> [to_baseline]"
	exit 1
fi

from_baseline=$1
script_name=`echo $0 | sed 's|\(.*/\)\([a-zA-Z_.]\+$\)|\2|'`
echo $script_name

cleartool ls src/ms_version.c@@/ | grep "$from_baseline" > /tmp/$script_name.$$
if [ `cat /tmp/$script_name.$$ | wc -l` -ne 1 ] ; then
    if [ `cat /tmp/$script_name.$$ | wc -l` -eq 0 ] ; then
	echo "No baselines match your first argument..."	    
    else
	echo "Too many baselines match your first argument..."
	cat /tmp/$script_name.$$ | cut -d "/" -f 3
    fi
    /bin/rm /tmp/$script_name.$$
    exit
fi

from_ver=`cleartool describe \`cat /tmp/$script_name.$$\` | grep '^version' | cut -d '"' -f 2`
/bin/rm /tmp/$script_name.$$
branch=`echo $from_ver | sed "s|\(.*/\\)\([0-9]*\)|\1|g"`
ver_num=`echo $from_ver | sed "s|\(.*/\\)\([0-9]*\)|\2|g"`

if [ $# -eq 2 ] ; then 
    to_baseline=$2
    cleartool ls src/ms_version.c@@/ | grep "$to_baseline" > /tmp/$script_name.$$
    if [ `cat /tmp/$script_name.$$ | wc -l` -ne 1 ] ; then
	if [ `cat /tmp/$script_name.$$ | wc -l` -eq 0 ] ; then
	    echo "No baselines match your second argument..."	    
	else
	    echo "Too many baselines match your second argument..."
	    cat /tmp/$script_name.$$ | cut -d "/" -f 3
	fi
	/bin/rm /tmp/$script_name.$$
	exit
    fi
    to_ver=`cleartool describe \`cat /tmp/$script_name.$$\` | grep '^version' | cut -d '"' -f 2`
    /bin/rm /tmp/$script_name.$$
    last_ver=`echo $to_ver | sed "s|\(.*/\\)\([0-9]*\)|\2|g"`
else
    to_ver=`cleartool describe $branch\LATEST | grep '^version' | cut -d '"' -f 2`
    last_ver=`echo $to_ver | sed "s|\(.*/\\)\([0-9]*\)|\2|g"`
fi




while [ $ver_num -le $last_ver ] ; do 
    if [ -f "$branch$ver_num" ] ; then
	cat $branch$ver_num 
#	cat $branch$ver_num | grep MediaStreamer
#	cat $branch$ver_num | grep CQ
    fi
    ver_num=$(($ver_num+1)) 
done



