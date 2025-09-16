#!/bin/sh

if [ ! -f src/ms_version.c ] ; then
	echo "This command should be run from ms directory (above src and inc)"
	exit 1
fi

if [ $# -ne 2 ] ; then
	echo "Usage: $0 <baseline name - does not have to be full name> <output_dir>"
	exit 1
fi

baseline=$1
output=$2

if [ -d $output ] ; then
    echo "$output directory already exists."
    echo "This script will overwrite any files in that dir."
    echo "Are you sure you want to continue? (y/n) "
    read ans
    while [ "$ans" != "y" ] && [ "$ans" != "n" ] ; do
	echo -n "Please answer (y/n) "
	read ans
    done
    if [ "$ans" == "n" ] ; then
	echo "Exiting"
	exit 1
    fi
fi

echo "Searching for baseline $baseline - Please wait....."

cleartool lsbl -comp Media_Streamer@/vobs/CMS_MEDIA_SERVICES_PROJECTS | grep "$baseline" | cut -d ' ' -f 3 > /tmp/$$_baselines

if [ `cat /tmp/$$_baselines | wc -l` -ne 1 ] ; then
	echo "Too many baselines match your search. Please choose one to the following:"
	cat /tmp/$$_baselines
	exit 1
fi

full_baseline=`cat /tmp/$$_baselines`
echo "Retrieving sources of $full_baseline - Please wait...."
mkdir $output 2>/dev/null

echo "creating directory $output/src and copying to it versioned files"
mkdir $output/src 2>/dev/null
find src -type f -name "*.c" -exec cp -f {}@@/$full_baseline $output/{} \; 2>/dev/null
echo "creating directory $output/inc and copying to it versioned files"
mkdir $output/inc 2>/dev/null
find inc -type f -name "*.h" -exec cp -f {}@@/$full_baseline $output/{} \; 2>/dev/null
echo "Done!"
