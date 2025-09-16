#!/bin/sh

if [ $# -gt 1 ] ; then
   echo "Usage: change_configuration.sh [<stream_name>@/vobs/<projects_vob_name>]"
   echo "Example: change_configuration.sh MSM_MAIN_Int@/vobs/CMS_MEDIA_SERVICES_PROJECTS"
   echo "Example: change_configuration.sh (and choose stream from list)"
   exit 1
fi

if [ $# -eq 0 ] ; then
    options[1]=MSM_MAIN_Int@/vobs/CMS_MEDIA_SERVICES_PROJECTS
    options[2]=xtv_ll_mediastreamer_release_int@/vobs/XTV_PVOB

    echo "Choose option:"
    echo "0: Remove all read-only components"
    echo "1: set read-only components according to ${options[1]}"
    echo "2: set read-only components according to ${options[2]}"
    read option_num
    while [ $option_num -lt 0 ] || [ $option_num -gt 2 ] ; do 
	echo "Please answer enter a valid option"
	read option_num
    done
    if [ $option_num -ne 0 ] ; then
	target_stream=${options[$option_num]}
    else
	target_stream=""
    fi
else
    target_stream=$1
fi

echo ""
echo "Please wait...."
echo

if [ x$target_stream != x ] ; then
    cleartool lsstream -l $target_stream > /tmp/temp.$$
    if [ $? -ne 0 ] ; then 
	echo "change_configuration.sh: Stream $target_stream is not a valid stream to copy the configuration from."
	exit 1
    fi
    first_line=`cat /tmp/temp.$$ | grep -n "recommended baselines" | cut -f 1 -d ':' | head -1`
    last_line=`cat /tmp/temp.$$ | grep -n "views" | cut -f 1 -d ':' | head -1`
    baselines_to_add=`cat /tmp/temp.$$ | head -$(($last_line - 1)) | tail +$(($first_line + 1)) | cut -d '(' -f 1 | tr -d ' ' | tr '\n' ',' | sed 's|,$||g'`
fi

cleartool lsstream -l -cview > /tmp/temp.$$
if [ $? -ne 0 ] ; then 
    echo "change_configuration.sh: Script must be run from a view."
    exit 1
fi
first_line=`cat /tmp/temp.$$ | grep -n "foundation baselines" | cut -f 1 -d ':' | head -1`
last_line=`cat /tmp/temp.$$ | grep -n "recommended baselines" | cut -f 1 -d ':' | head -1`
baselines_to_remove=`cat /tmp/temp.$$ | head -$(($last_line - 1)) | tail +$(($first_line + 1)) | grep -v "Media_Streamer" | cut -d '(' -f 1 | tr -d ' ' | tr '\n' ',' | sed 's|,$||g'`

rm -f /tmp/temp.$$

command='cleartool rebase'
if [ x$baselines_to_remove != x ]; then
    command="$command -dbaseline $baselines_to_remove"
fi
if [ x$baselines_to_add != x ]; then
    command="$command -baseline $baselines_to_add"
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

echo ""
echo "Do you wish to complete operation?"
echo "y: Complete operation"
echo "n: Cancel operation"
echo "q: quit (complete or cancel manually)"

read is_ok
while [ $is_ok != "y" ] && [ $is_ok != "n" ] && [ $is_ok != "q" ]; do 
    echo "Please answer y/n/q"
    read is_ok
done

if [ $is_ok == "y" ] ; then
    cleartool rebase -complete
elif [ $is_ok == "n" ] ; then
    cleartool rebase -cancel
fi

