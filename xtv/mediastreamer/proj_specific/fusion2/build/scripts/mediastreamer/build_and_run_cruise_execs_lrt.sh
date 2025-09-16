#!/bin/bash

# make sure the script must be ran from the MSM/build dir
if [ -z `echo $PWD | grep "MSM/build/scripts/mediastreamer$"` ] ; then
    echo "This script must be ran from the MSM/build/scripts/mediastreamer directory"
    exit 1
fi

if [ `uname -o` != "Cygwin" ] ; then
    echo "Error: This script can only be ran on windows Cygwin"
    exit 10
fi
dll=`./get_stbs_dll_name.sh | tr [:upper:] [:lower:] | tr -d "\r\n"`
if [ $dll != 'c:\fs\nds\bin\cruise_process.dll' ] ; then
    echo "Error: Please your set STBS configuration to Cruise Control"
    exit 1
fi

if [ "$1" == "-no_clean" ] ; then
    echo "Continuing with previous builds"
else
    echo -n "Clean previous builds (y/n)? "
    read answer
    while [ $answer != "y" ] && [ $answer != "n" ] ; do
	echo "Please answer y/n"
	read answer
    done
    
    if [ "$answer" = "y" ] ; then
	echo "Cleaning build directory..."
	rm -rf /cygdrive/c/fusion/build/* 
	if [ $? -ne 0 ] ; then
	    echo "Error: failed to clean build directory"
	    exit 1
	fi
    fi   
fi

# run 1,2,3 and 4 execs unless set otherwise
if [ -z "$execs" ] ; then
    execs="1 2 3 4 "
fi

# go the build dir
cd ../..

# first , run initiale test and then run lint
if [ ! -e cruise/ms_lint ] ; then
    echo "Cannot find ms_lint - skipping"
else
    cd cruise/ms_lint
    echo "building ms_lint..."
    ./build.sh
    if [ $? -ne 0 ] ; then
	echo "run-cruise_exec_lrt.sh ms-lint-build failed"
	exit 1
    else
	if [ -f ./run.sh ] ;then
	    echo "running ms_lint..."
	    ./run.sh
	    if [ $? -ne 0 ] ; then
		    echo
		    echo "run_cruise_execs_lrt.sh: Run ms_lint failed"
		    exit 1
	    fi
	fi
    fi
fi

cd ../../
# build and run execs 
for num in $execs  ; do
    if [ ! -e cruise/exec$num ] ; then
	echo "Cannot find exec$num - skipping"
    else
	cd cruise/exec$num
	echo "Building build$num...."
	./build$num.sh
	if [ $? -ne 0 ] ; then
	    echo
	    echo "run_cruise_execs_lrt.sh: Build $num failed "
	exit 1
	else
	    if [ -f ./run$num.sh ] ; then
		echo "Running build$num...."
		./run$num.sh
		if [ $? -ne 0 ] ; then
		    echo
		    echo "run_cruise_execs_lrt.sh: Run $num failed"
		#exit 2 # disable exit on run error
		fi
	    fi
	fi
	cd ../../
    fi
done

echo $0
echo "***********************************"
echo "* run_cruise_execs_lrt.sh: Success *"
echo "***********************************"
