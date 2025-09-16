#!/bin/sh


echo ""
echo "Please wait...."
echo

cleartool lsstream -l -cview > /tmp/temp.$$
if [ $? -ne 0 ] ; then 
    echo "rebase_rec_only_ms.sh: Script must be run from a ms development view."
    exit 1
fi
first_line=`cat /tmp/temp.$$ | grep -n "project:" | cut -f 1 -d ':' | head -1`
last_line=`cat /tmp/temp.$$ | grep -n "development streams:" | cut -f 1 -d ':' | head -1`
parent_stream=`cat /tmp/temp.$$ | head -$(($last_line - 1)) | tail +$(($first_line + 1)) | cut -d ':' -f 2 | cut -d '(' -f 1 | tr -d ' ' `

cleartool lsstream -l $parent_stream > /tmp/temp.$$
if [ $? -ne 0 ] ; then 
    echo "rebase_rec_only_ms.sh: Could not find parent stream."
    exit 1
fi
first_line=`cat /tmp/temp.$$ | grep -n "recommended baselines" | cut -f 1 -d ':' | head -1`
last_line=`cat /tmp/temp.$$ | grep -n "views" | cut -f 1 -d ':' | head -1`
reccommeded_baselines=`cat /tmp/temp.$$ | head -$(($last_line - 1)) | tail +$(($first_line + 1)) | cut -d '(' -f 1 | tr -d ' ' | tr '\n' ',' | sed 's|,$||g'`

rm -f /tmp/temp.$$

if [ x$1 == x-ng ] ; then 
    # no graphical merges
    command="cleartool rebase -baseline $reccommeded_baselines"
else
    # with graphical merge
    command="cleartool rebase -gmerge -baseline $reccommeded_baselines"
fi

echo "About to run: '$command'"
echo "Do you want to continue? (y/n)"

read is_ok
while [ $is_ok != "y" ] && [ $is_ok != "n" ] ; do 
    echo "Please answer y or n!"
    read is_ok
done

if [ $is_ok == "n" ] ; then
    echo "Aborting!"
    exit 1
fi

echo "continuing..."
$command

