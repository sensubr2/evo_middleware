#!/bin/bash

scripts_dir=$PWD

Usage() 
{
    echo "Usage: ./run_labrat_tests [-l <labrat_cmd_loc>] [-d <test_desc>] <-p <platform (stbs|7401)>> <test1 [test2 [test3 [...]]]>"
}

ReadYOrN()
{
    read ans
    while [ "$ans" != "y" ] && [ "$ans" != "n" ] ; do
	echo -n "Please enter y/n "
	read ans
    done
    if [ $ans = "y" ] ; then 
	return 1
    else
	return 0
    fi
}

if [ $# -lt 3 ] ; then
    Usage
    exit 1
fi

#default values
labrat_loc=/cygdrive/c/fusion/build/labrat/bin/
test_desc=

#get variables
while [ ! -z `echo $1 | grep "^-"` ] ; do 
    if [ $1 = -l ] ; then
	labrat_loc=$2
	shift; shift;
    elif [ $1 = -d ] ; then
	test_desc=$2
	shift; shift;
    elif [ $1 = -p ] ; then
	if [ -z `echo $i | grep "^stbs$\|^7401$"` ] ; then
	    platform=$2
	    shift; shift;
	else
	    echo "Error: platform='$2' is not valid"
	    Usage
	    exit 1
	fi
    else
	Usage
	exit 1
    fi
done


# get the target ip 
if [ $platform = "stbs" ] ; then
    if [ ! -z "$STBS_IP" ] ; then
	target_ip=$STBS_IP
    else
	target_ip="127.0.0.1"
    fi
elif [ $platform = "7401" ] ; then
    if [ ! -z $BCM7401_IP ] ; then
	target_ip=$BCM7401_IP
    else
	echo "You must specify an enviroment variable named BCM7401_IP which will be set to the IP of the box you want to use"
	# TODO: For now - make ignore the error. When fixed return 1 here
	exit 0
    fi
else
    echo "Error: Invalid platform"
    exit 1
fi

# get version    
version="MediaStreamer version `grep MS_VersionString ../../../src/mediastreamer/src/ms_version.c | sed 's|.*\"\(.*\)\");|\1|g'`"


# Copy tests to labrat_cmd. 
#   If labrat_cmd is not run from $labrat_loc it crashes
#   If tests are not in same dir .lrt files will appear in the report with the path (lrs show fine)
cp -r -u -f ./../../../test/labrat/tests/mediastreamer/* $labrat_loc
tests=
for arg in $*; do 
    tests="$tests ./$arg"
done

# enter labract bin dir
cd $labrat_loc


# kill old labrat_cmd if there are any
tskill labrat_cmd 2> /dev/null
tskill sleep 2> /dev/null # not sure while we still have sleep running - but kill it

sleep 1

# run target
if [ $platform = "stbs" ] ; then

    if [ "$manual" = "y" ] ; then 
	run=0       
    elif [ "$interactive" = "y" ] ; then
		if [ "$runtarget" = "y" ] ; then			
			run=1
		elif [ "$runtarget" = "n" ] ; then
			run=0
		else
			echo -n "Run target? (y/n) "
			ReadYOrN
			run=$?
		fi
	else
		run=1
    fi
    if [ $run -eq 1 ] ; then
        #launch new stbs
	tskill kernel 2> /dev/null
	sleep 1

	echo "Running kernel"
	/cygdrive/c/Program\ Files/NDS\ Technologies/Stbs/Profiles/Copper/kernel.exe > trace.txt &
	sleep 5
    else
	echo -n "Press any key when kernel is running... "
	read dummy
    fi

elif [ $platform = "7401" ] ; then    
    if [ "$manual" = "y" ] ; then 
	reboot=0
    elif [ "$interactive" = "y" ] ; then
	echo -n "Reboot $target_ip? (y/n) "
	ReadYOrN
	reboot=$?
    else
	reboot=1
    fi
    
    if [ $reboot -eq 1 ] ; then
	echo "Rebooting $target_ip..."
	$scripts_dir/reboot_7401.sh | telnet $target_ip 
	echo "Please wait while rebooting..."
	sleep 30 # wait for box to boot
    fi

    if [ "$manual" = "y" ] ; then 
	init=0
    elif [ "$interactive" = "y" ] ; then
	echo -n "Initialize $target_ip? (Do mounts, load drivers, etc.) (y/n) "
	ReadYOrN
	init=$?
    else
	init=1
    fi
    
    if [ $init -eq 1 ] ; then
	echo "Initializing $target_ip..."
	$scripts_dir/init_7401.sh | telnet $target_ip 
    fi
    
    if [ "$manual" = "y" ] ; then 
	run=0
	gdb=0
    elif [ "$interactive" = "y" ] ; then
	echo -n "Run target? (y/n) "
	ReadYOrN
	run=$?
	if [ $run -eq 1 ] ; then 
	    echo -n "Run target in debug mode (gdbserver)? (y/n) "
	    ReadYOrN
	    gdb=$?
	fi
    else
	run=1
	gdb=0
    fi
    
    if [ $run -eq 1 ] ; then
	if [ $gdb -eq 0 ] ; then
	    echo "Running target on $target_ip..."
	    $scripts_dir/run_lrt_target_7401.sh | telnet $target_ip &
	    sleep 5 # wait for target to run
	else
	    echo "Debugging target on $target_ip..."
	    port=6666
	    $scripts_dir/debug_lrt_target_7401.sh $port | telnet $target_ip &
	    sleep 5 # wait for target to run
	    echo "Please attach to gdbserver on $target_ip:$port and press any enter to continue"
	    read 	
	fi
    fi
else
    echo "Error: Invalid platform"
    exit 1
fi


# run tests
echo "Running tests...."
rm ./Reports -rf
echo ./labrat_cmd -ip $target_ip -v "$version <br> $test_desc" -r `cygpath -d $labrat_loc` -s $tests
./labrat_cmd -ip $target_ip -v "$version <br> $test_desc" -r `cygpath -d $labrat_loc` -s $tests
res=$?

# shutdown target
if [ $platform = "stbs" ] ; then
    #kill stbs if it is still alive
    if [ $run -eq 1 ] ; then
	tskill kernel 2> /dev/null

        # copy trace to build dir
	mv $labrat_loc/trace.txt $labrat_loc/../../stbs_trace.log
    fi
    tskill labrat_cmd 2> /dev/null

elif [ $platform = "7401" ] ; then
    kill %%
    sleep 1
    cp //homenet/mnt_ms/stb_storage/7401_fs/build/$USER/NDS/bin/labrat_mediastreamer_process_7401.log \
	$labrat_loc/../../.	
else
    echo "Error: Invalid platform"
    exit 1
fi

# return result of tests
exit $res
