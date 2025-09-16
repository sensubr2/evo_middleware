#!/bin/bash

Usage()
{
    echo "Usage: run_cruise_exec_lrt.sh <platform (stbs|7401)> <build_num> <build_name> <test_description>"
}

ReadNum()
{
    min=$1
    max=$2
    default=$3 # if not null - there is default
    no_prompt=$4 # if not null - do no print prompt

    if [ -z $no_prompt ] ; then
	echo -n "> "
    fi
    read ans
    nodigits="$(echo $ans | sed 's/[[:digit:]]//g')"
    if [ -z $ans ] && [ ! -z $default ] ; then
	repeat=n
    elif [ ! -z $ans ] && [ -z $nodigits ] && [ $ans -ge $min ] && [ $ans -le $max ] ; then
	repeat=n
    else
	repeat=y
    fi

    while [ $repeat == y ] ; do
        echo "\"$ans\" is not valid, please answer enter a valid option"
	echo -n "> "
	read ans
	nodigits="$(echo $ans | sed 's/[[:digit:]]//g')"
	if [ -z $ans ] && [ ! -z $default ] ; then
	    repeat=n
	elif [ ! -z $ans ] && [ -z $nodigits ] && [ $ans -ge $min ] && [ $ans -le $max ] ; then
	    repeat=n
	else
	    repeat=y
	fi
    done

    if [ -z $ans ] ; then
	ReturnVal=$default
    else
	ReturnVal=$ans
    fi
    return 0
}

ReadYOrN()
{
    read ans
    while [ "$ans" != "y" ] && [ "$ans" != "n" ] ; do
	echo -n "Please enter y/n "
	read ans
    done
    if [ $ans = "y" ] ; then
	ReturnVal=1
    else
	ReturnVal=0
    fi
}

AppendTest()
{
    # $1 is the description of the test
    # $2 is the list of the lrt files.

    # create the lrs file name
    test_name=`echo $1 | sed 's| |_|g' | sed 's|\.|_|g' | sed 's|:|_|g'`.lrs

    # Create the lrs file
    echo -n $2 | sed 's|\([^ ]\+lrt\)|\\\1 \1 1 Continue\r\n|g' | sed 's|^[ ]\+||g' > \
	$build_root/$build_name/labrat/bin/$test_name

    # if in interactive mode, ask how many times the test should be run
    if [ "$interactive" = "y" ] ; then
		if [ "$times" ] ; then
			num_times=$times
		else
			echo -n "How many times would you like to run the test? [1] "
			# read num from 1 to 200 - default is 1
			# do not exceed 200 since this will cause memory problem (since we pass
			# the same test to labrat_cmd according to the num requested
			# do not show prompt
			ReadNum 1 200 1 n
			num_times=$ReturnVal
		fi
		# add the lrs file as needed times to the list of tests
		echo "Adding test $test_name $num_times time(s)"
		for ((i=0 ; i<$num_times ; i++)) ; do
			tests="$tests $test_name"
		done
		else
			# add the lrs file name to the list of tests
		echo "Added test $test_name"
		tests="$tests $test_name"
    fi
}

AddPlaybackTest()
{
	desc=$1
	steps=$2
	enabled=$3

	size=${#LocalPlaybackTests[*]}

	LocalPlaybackTestsDesc[size]=$desc
	LocalPlaybackTests[size]=$steps
	LocalPlaybackTestsEnable[size]=$enabled
}

platform=$1 # 7401 or stbs
build_num=$2 # the number of the exec (1,2,3....)
build_name=$3 # the name of the build (The build directory will be c:\fusion\build\$build_name)
test_desc=$4
build_root=
if [ -z "$FUSION_MS_BUILD_ROOT" ] ; then
    build_root="/cygdrive/c/fusion/build/"
elif [ "$FUSION_MS_BUILD_ROOT" = "view" ] ; then
    build_root=`pwd`/output
else
    build_root=$FUSION_MS_BUILD_ROOT
fi

# make sure the script must be ran from the MSM/build dir
if [ -z `echo $PWD | grep "MSM/build$"` ] ; then
    echo "This script must be ran from the MSM/build directory"
    exit 1
fi

if [ $# != 4 ] ; then
    Usage
    exit 1
fi

# do sanity tests to all the parameters
if [ -z `echo $platform | grep "^stbs$\|^7401$"` ] ; then
    echo "Error: Platform '$platform' is not valid"
    Usage
    exit 1
fi
if [ -z `echo $build_num | grep ^[1-9][0-9]*` ] ; then
    echo "Error: Build number '$build_num' is not valid"
    Usage
    exit 1
fi
if [ ! -z $test_level ] && [ -z `echo $test_level | grep "^[1-4]$"` ] ; then
    echo "Error: test_level '$test_level' is invalid"
    Usage
    exit 1
fi

#######################
# definition of tests #
#######################

Packages[0]="init"
PackagesEnable[0]="stbs 7401"

Packages[1]="playback"
PackagesEnable[1]="stbs 7401"

# record disabled since CDL is not compliant for CDI issue 5
Packages[2]="record"
PackagesEnable[2]=""

Packages[3]="vod"
PackagesEnable[3]="stbs 7401"

########
# INIT #
########

# init tests
InitDesc[0]="init and term once"
Init[0]="init.lrt term.lrt"
InitEnable[0]="stbs 7401"

InitDesc[1]="init and term many times"
Init[1]="init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt init.lrt term.lrt"
InitEnable[1]=""

InitDesc[2]="init twice without term (should fail)"
Init[2]="init.lrt init.lrt"
InitEnabled[2]=""

InitDesc[3]="term without init (should fail)"
Init[3]="term.lrt"
InitEnabled[3]=""

##################
# LOCAL PLAYBACK #
##################

# streams
LocalPlaybackStreamsDesc[0]="Shrek              mpeg2 clear"
LocalPlaybackStreams[0]="define-stream-shrek.lrt"
LocalPlaybackStreamsEnable[0]=""

LocalPlaybackStreamsDesc[1]="Monsters, Inc.     mpeg2 clear"
LocalPlaybackStreams[1]="define-stream-monsters-inc.lrt"
LocalPlaybackStreamsEnable[1]=""

LocalPlaybackStreamsDesc[2]="Star Wars          mpeg2 clear"
LocalPlaybackStreams[2]="define-stream-star-wars.lrt"
LocalPlaybackStreamsEnable[2]="stbs 7401"

LocalPlaybackStreamsDesc[3]="24 hours           mpeg2 clear"
LocalPlaybackStreams[3]="define-stream-24-hours.lrt"
LocalPlaybackStreamsEnable[3]="stbs 7401"

LocalPlaybackStreamsDesc[4]="Sales              mpeg2 clear"
LocalPlaybackStreams[4]="define-stream-sales.lrt"
LocalPlaybackStreamsEnable[4]="stbs"

LocalPlaybackStreamsDesc[5]="Gone with a kiss   mpeg4 clear"
LocalPlaybackStreams[5]="define-stream-gone-with-a-kiss.lrt"
LocalPlaybackStreamsEnable[5]=""

# playback tests
AddPlaybackTest "Initial speed 1000 position 0" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-2-sec.lrt stop-local-playback.lrt term.lrt" "stbs 7401"

AddPlaybackTest "Initial speed 2000 position 0" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-2000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt sleep-6-sec.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Initial speed 12000 position 0" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-12000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt sleep-6-sec.lrt \
                get-position.lrt check-new-pos-gt-65000.lrt \
                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "speed 1000 to 12000" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt sleep-3-sec.lrt \
                define-speed-12000.lrt set-speed.lrt sleep-3-sec.lrt stop-local-playback.lrt \
                term.lrt" "stbs 7401"

AddPlaybackTest "speed 1000 to 12000 to 1000" "init.lrt open-local-playback.lrt define-ref-point-start.lrt \
                define-offset-positive.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt prepare-local-playback.lrt \
                run-local-playback.lrt sleep-1-sec.lrt \
                get-position.lrt define-speed-12000.lrt \
                set-speed.lrt sleep-5-sec.lrt \
                define-speed-1000.lrt set-speed.lrt sleep-5-sec.lrt \
                get-position.lrt check-new-pos-gt-65000.lrt \
                stop-local-playback.lrt term.lrt" "stbs"

AddPlaybackTest "speed 1000 to 12000 to -12000" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-3-sec.lrt define-speed-12000.lrt \ set-speed.lrt \
                sleep-3-sec.lrt define-direction-rewind.lrt set-speed.lrt \
                sleep-5-sec.lrt get-position.lrt check-new-pos-lt-10000.lrt \
                stop-local-playback.lrt term.lrt" "stbs "

AddPlaybackTest "normal to 6000 to 12000" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-3-sec.lrt define-speed-6000.lrt \
                set-speed.lrt sleep-5-sec.lrt define-speed-12000.lrt \
                set-speed.lrt sleep-5-sec.lrt \
                stop-local-playback.lrt term.lrt" "stbs 7401"

AddPlaybackTest "normal to -2000" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-3-sec.lrt define-speed-2000.lrt define-direction-rewind.lrt \
                set-speed.lrt sleep-5-sec.lrt \
                stop-local-playback.lrt term.lrt" "stbs 7401"


AddPlaybackTest "speed 1000 to -2000" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-3-sec.lrt define-speed-2000.lrt define-direction-rewind.lrt \
                set-speed.lrt sleep-5-sec.lrt \
                stop-local-playback.lrt term.lrt" "stbs 7401"

# resetting speed after prepare since for some reason playback does not start if initial speed != 1000
AddPlaybackTest "stop during i-frames (multiple tests)" "init.lrt \
                define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt \
                open-local-playback.lrt define-speed-1000.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt define-speed-12000.lrt set-speed.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt define-speed-1000.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt define-speed-12000.lrt set-speed.lrt run-local-playback.lrt \
                sleep-2-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt define-speed-1000.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt define-speed-12000.lrt set-speed.lrt run-local-playback.lrt \
                sleep-3-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt define-speed-1000.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt define-speed-12000.lrt set-speed.lrt run-local-playback.lrt \
                sleep-4-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt define-speed-1000.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt define-speed-12000.lrt set-speed.lrt run-local-playback.lrt \
                sleep-5-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt define-speed-1000.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt define-speed-12000.lrt set-speed.lrt run-local-playback.lrt \
                sleep-6-sec.lrt stop-local-playback.lrt \
                term.lrt" "stbs 7401"

AddPlaybackTest "Start I-frames for 60 seconds" "init.lrt open-local-playback.lrt define-ref-point-start.lrt \
                define-offset-positive.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-12000.lrt\
                set-speed.lrt set-position.lrt prepare-local-playback.lrt \
                run-local-playback.lrt sleep-60-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "playback multiple times" "init.lrt define-ref-point-start.lrt \
                define-offset-positive.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt\
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                open-local-playback.lrt set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-1-sec.lrt stop-local-playback.lrt \
                term.lrt" ""

AddPlaybackTest "Initial speed 1000 position 30000 from start" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-30000.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt \
                run-local-playback.lrt get-position.lrt check-new-pos-gt-5000.lrt \
                sleep-5-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Initial speed 1000 position 30000 from end" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-end.lrt define-pos-offset-30000.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt get-position.lrt \
                check-new-pos-gt-65000.lrt sleep-5-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "No default values - (should fail)" "init.lrt open-local-playback.lrt prepare-local-playback.lrt \
                run-local-playback.lrt sleep-2-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Position 0 to position 30000 from end" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-5-sec.lrt get-position.lrt check-new-pos-lt-10000.lrt \
                define-ref-point-end.lrt define-pos-offset-30000.lrt set-position.lrt \
                sleep-5-sec.lrt \
                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Position 0 to position 30000 from current" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-10-sec.lrt get-position.lrt check-new-pos-gt-10000.lrt \
                define-ref-point-current.lrt define-pos-offset-30000.lrt set-position.lrt \
                sleep-5-sec.lrt \
				get-position.lrt check-new-pos-gt-40000.lrt check-new-pos-lt-45000.lrt \
                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Position 30000 from end" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-end.lrt define-pos-offset-30000.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-5-sec.lrt \
                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Set position to 60, 59, 58, 57, 56, 55, 54, 53, 52, 51, 50 every 2 seconds" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-60000.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                get-position.lrt check-new-pos-gt-60000.lrt
				sleep-2-sec.lrt \
				check-new-pos-gt-62000.lrt \

                define-pos-offset-59000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-59000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-61000.lrt \

                define-pos-offset-58000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-58000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-60000.lrt \

                define-pos-offset-57000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-57000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-59000.lrt \

                define-pos-offset-56000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-56000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-58000.lrt \

                define-pos-offset-55000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-55000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-57000.lrt \

                define-pos-offset-54000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-54000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-56000.lrt \

                define-pos-offset-53000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-53000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-55000.lrt \

                define-pos-offset-52000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-52000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-54000.lrt \

                define-pos-offset-51000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-51000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-53000.lrt \

                define-pos-offset-50000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-50000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-52000.lrt \

                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Set position to 10 and 5 repeatedly" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-10000.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-12000.lrt \

                define-pos-offset-5000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-5000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-7000.lrt \

                define-pos-offset-10000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-12000.lrt \

                define-pos-offset-5000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-5000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-7000.lrt \

                define-pos-offset-10000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-12000.lrt \

                define-pos-offset-5000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-5000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-7000.lrt \

                define-pos-offset-10000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-12000.lrt \

                define-pos-offset-5000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-5000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-7000.lrt \

                define-pos-offset-10000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-12000.lrt \

                define-pos-offset-5000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-5000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-7000.lrt \

                define-pos-offset-10000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-12000.lrt \

                define-pos-offset-5000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-5000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-7000.lrt \

                define-pos-offset-10000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-12000.lrt \

                define-pos-offset-5000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-5000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-7000.lrt \

                define-pos-offset-10000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-12000.lrt \

                define-pos-offset-5000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-5000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-7000.lrt \

                define-pos-offset-10000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-12000.lrt \

                define-pos-offset-5000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-5000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-7000.lrt \

                define-pos-offset-10000.lrt set-position.lrt \
                get-position.lrt check-new-pos-gt-10000.lrt \
				sleep-2-sec.lrt \
				check-new-pos-gt-12000.lrt \

                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Initial speed 330 position 0 (2 seconds visual)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-330.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-2-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Initial speed 6000 position 0 (2 seconds visual)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-6000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-2-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Initial speed 12000 position 0 (2 seconds visual)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-12000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-2-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Initial speed 30000 position 0 (2 seconds visual)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-30000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-2-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Initial speed -1000 position 5 from EOF (2 seconds visual)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-end.lrt define-pos-offset-5000.lrt \
                define-direction-rewind.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-2-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Initial speed -2000 position 5 from EOF (2 seconds visual)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-end.lrt define-pos-offset-5000.lrt \
                define-direction-rewind.lrt define-speed-2000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-2-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Initial speed -6000 position 5 from EOF (2 seconds visual)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-end.lrt define-pos-offset-5000.lrt \
                define-direction-rewind.lrt define-speed-6000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-2-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Initial speed -30000 position 5 from EOF (2 seconds visual)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-end.lrt define-pos-offset-5000.lrt \
                define-direction-rewind.lrt define-speed-30000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-2-sec.lrt stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "speed 1000 to 330" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt
				sleep-2-sec.lrt \
                define-speed-330.lrt set-speed.lrt
				set-position-diff.lrt \
				sleep-100-sec.lrt
                get-position.lrt check-position-diff-33000.lrt \
				stop-local-playback.lrt \
                term.lrt" ""

AddPlaybackTest "speed 1000 to 2000 (100 seconds)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt
				sleep-2-sec.lrt \
                define-speed-2000.lrt set-speed.lrt
				set-position-diff.lrt \
				sleep-100-sec.lrt
                get-position.lrt check-position-diff-200000.lrt \
				stop-local-playback.lrt \
                term.lrt" ""

AddPlaybackTest "speed 1000 to 6000 (100 seconds)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt
				sleep-2-sec.lrt \
                define-speed-6000.lrt set-speed.lrt
				set-position-diff.lrt \
				sleep-100-sec.lrt
                get-position.lrt check-position-diff-600000.lrt \
				stop-local-playback.lrt \
                term.lrt" ""

AddPlaybackTest "speed 1000 to -6000 (100 seconds)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-end.lrt define-pos-offset-30000.lrt \
                define-direction-rewind.lrt define-speed-6000.lrt\
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt 
                 		sleep-100-sec.lrt \
                term.lrt" ""

AddPlaybackTest "speed 1000 to 12000 (100 seconds)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt
				sleep-2-sec.lrt \
                define-speed-12000.lrt set-speed.lrt
				set-position-diff.lrt \
				sleep-100-sec.lrt
                get-position.lrt check-position-diff-1200000.lrt \
				stop-local-playback.lrt \
                term.lrt" ""

AddPlaybackTest "speed 1000 to 30000 (100 seconds)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt
				sleep-2-sec.lrt \
                define-speed-30000.lrt set-speed.lrt
				set-position-diff.lrt \
				sleep-100-sec.lrt
                get-position.lrt check-position-diff-3000000.lrt \
				stop-local-playback.lrt \
                term.lrt" ""

AddPlaybackTest "change x1, x2, 0, -x2, x0.3, x12, x1 (5 seconds visual)" "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-60000.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt
				sleep-5-sec.lrt \

				define-direction-forward.lrt define-speed-2000.lrt \
				set-speed.lrt sleep-5-sec.lrt \

				define-direction-forward.lrt define-speed-0.lrt \
				set-speed.lrt sleep-5-sec.lrt \

				define-direction-rewind.lrt define-speed-2000.lrt \
				set-speed.lrt sleep-5-sec.lrt \

				define-direction-forward.lrt define-speed-330.lrt \
				set-speed.lrt sleep-5-sec.lrt \

				define-direction-forward.lrt define-speed-12000.lrt \
				set-speed.lrt sleep-5-sec.lrt \

				define-direction-forward.lrt define-speed-1000.lrt \
				set-speed.lrt sleep-5-sec.lrt \

				stop-local-playback.lrt \
                term.lrt" ""

AddPlaybackTest "No default values - (should fail)" "init.lrt open-local-playback.lrt prepare-local-playback.lrt \
                run-local-playback.lrt sleep-2-sec.lrt stop-local-playback.lrt term.lrt" ""


AddPlaybackTest "Get position before components added" "init.lrt
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt prepare-chunk-input.lrt \
                get-position.lrt stop-local-playback.lrt term.lrt" "stbs 7401"

AddPlaybackTest "Set Speed 1000 Audio SCI object was passed, " "init.lrt
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt prepare-chunk-input.lrt \
                prepare-local-playback-send-audio-sci.lrt \
                prepare-local-playback-buffer-stream.lrt \
                run-local-playback.lrt sleep-5-sec.lrt \
                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Set Speed 2000 Audio SCI object was passed, " "init.lrt
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-2000.lrt \
                set-speed.lrt set-position.lrt prepare-chunk-input.lrt \
                prepare-local-playback-send-audio-sci.lrt \
                prepare-local-playback-buffer-stream.lrt \
                run-local-playback.lrt sleep-5-sec.lrt \
                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Set Speed 2000 Audio Only, should fail and assert" "init.lrt
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt prepare-chunk-input.lrt \
                prepare-local-playback-send-audio-sci.lrt \
                prepare-local-playback-buffer-stream.lrt \
                define-speed-2000.lrt set-speed.lrt \
                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Configure to MPEG4 video, set speed to 2000, start buffering" "init.lrt
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-2000.lrt \
                set-speed.lrt set-position.lrt prepare-chunk-input.lrt \
                prepare-local-playback-send-mpeg4-sci.lrt \
                prepare-local-playback-buffer-stream.lrt \
                stop-local-playback.lrt term.lrt" ""

AddPlaybackTest "Inject card out - in " "init.lrt \
                open-local-playback.lrt define-offset-positive.lrt \
                define-ref-point-start.lrt define-pos-offset-0.lrt \
                define-direction-forward.lrt define-speed-1000.lrt \
                set-speed.lrt set-position.lrt \
                prepare-local-playback.lrt run-local-playback.lrt \
                sleep-10-sec.lrt injectCardOutIn.lrt sleep-60-sec.lrt stop-local-playback.lrt term.lrt" ""


################
# LOCAL RECORD #
################

# channels
ChannelDesc[0]="Channel 0"
Channel[0]="define-channel-0.lrt"
ChannelEnable[0]="stbs 7401"

ChannelDesc[1]="Channel 1"
Channel[1]="define-channel-1.lrt"
ChannelEnable[1]=""

# record streams
RecordStreamDesc[0]="recordings-lastrec"
RecordStream[0]="define-rec-stream-lastrec.lrt"
RecordStreamEnable[0]="stbs 7401"

# record test
RecordTestDesc[0]="Single recording 5 seconds"
RecordTest[0]="init.lrt open-local-record.lrt prepare-local-record.lrt \
               run-local-record.lrt sleep-5-sec.lrt stop-local-record.lrt term.lrt"
RecordTestEnable[0]="stbs 7401"

##############
# CLIENT VOD #
##############

# IP address
NetworkStreamDesc[0]="239.254.254.240:6666 24_hours mpeg2 clear"
NetworkStream[0]="define-ip-address-239-254-254-240.lrt define-port-6666.lrt define-client-pmt-24-hours.lrt"
NetworkStreamEnable[0]="stbs 7401"

# tests
ClientVODTestDesc[0]="VOD playback for 5 seconds"
ClientVODTest[0]="init.lrt client-vod-with-callbacks.lrt term.lrt"
ClientVODTestEnable[0]="" #disabled because VOD support was removed from Fusion until
#either ipdatagram_recv_server supports UDP, or udp_recv_server is fixed again. (see NDSqc00142701)

ClientVODTestDesc[1]="VOD playback for 5 seconds validating NSI object"
ClientVODTest[1]="init.lrt client-vod-with-callbacks-and-events.lrt term.lrt"
ClientVODTestEnable[1]="" #disabled since we need to think how to start vlc on the cruise server


# go to the scripts directory
cd scripts/mediastreamer
PWD=`pwd` # This line is required due to a bug in sh in the cygwin that comes in clearcase


# run tests
run=1
while [ $run -eq 1 ] ; do


###################
# determine tests #
###################

# decide which tests to run according to $test_level
if [ -z "$tests" ] ; then
    if [ "$interactive" = "y" ] ; then

	echo "Choose package:"
	for ((i=0 ; i<${#Packages[*]} ; i++)) ; do
	    echo "$i - ${Packages[$i]}"
	done
	ReadNum 0 $((${#Packages[*]}-1))
	package=${Packages[$ReturnVal]}

	if [ ! -z "`echo "$package" | grep -i init`" ] ; then

     	    # Choose init test

	    echo "Choose test:"
	    for ((i=0 ; i<${#InitDesc[*]} ; i++)) ; do
		echo "$i - ${InitDesc[$i]}"
	    done
	    ReadNum 0 $((${#Init[*]}-1))
	    test_index=$ReturnVal
	    AppendTest "$package - ${InitDesc[$test_index]}" "${Init[$test_index]}"

 	elif [ ! -z "`echo "$package" | grep -i playback`" ] ; then

     	    # Choose playback test

	    echo "Choose stream:"
	    for ((i=0 ; i<${#LocalPlaybackStreamsDesc[*]} ; i++)) ; do
		echo "$i - ${LocalPlaybackStreamsDesc[$i]}"
	    done
	    ReadNum 0 $((${#LocalPlaybackStreams[*]}-1))
	    stream_index=$ReturnVal

	    echo "Choose test:"
	    for ((i=0 ; i<${#LocalPlaybackTestsDesc[*]} ; i++)) ; do
		echo "$i - ${LocalPlaybackTestsDesc[$i]}"
	    done
	    ReadNum 0 $((${#LocalPlaybackTests[*]}-1))
	    test_index=$ReturnVal

	    AppendTest "$package - ${LocalPlaybackStreamsDesc[$stream_index]} ${LocalPlaybackTestsDesc[$test_index]}" \
                       "${LocalPlaybackStreams[$stream_index]} ${LocalPlaybackTests[$test_index]}"

 	elif [ ! -z "`echo "$package" | grep -i record`" ] ; then

	    # Choose record test
	    echo "Choose channel:"
	    for ((i=0 ; i<${#ChannelDesc[*]} ; i++)) ; do
		echo "$i - ${ChannelDesc[$i]}"
	    done
	    ReadNum 0 $((${#Channel[*]}-1))
	    channel_index=$ReturnVal

	    echo "Choose record stream:"
	    for ((i=0 ; i<${#RecordStreamDesc[*]} ; i++)) ; do
		echo "$i - ${RecordStreamDesc[$i]}"
	    done
	    ReadNum 0 $((${#RecordStream[*]}-1))
	    record_stream_index=$ReturnVal

	    echo "Choose record test:"
	    for ((i=0 ; i<${#RecordTestDesc[*]} ; i++)) ; do
		echo "$i - ${RecordTestDesc[$i]}"
	    done
	    ReadNum 0 $((${#RecordTest[*]}-1))
	    record_test_index=$ReturnVal

	    AppendTest "$package - ${ChannelDesc[$channel_index]} ${RecordStreamDesc[$record_test_index]} ${RecordTestDesc[$record_test_index]}" \
                       "${Channel[$channel_index]} ${RecordStream[$record_test_index]} ${RecordTest[$record_test_index]}"

 	elif [ ! -z "`echo "$package" | grep -i vod`" ] ; then

	    # Choose record test
	    echo "Choose network stream:"
	    for ((i=0 ; i<${#NetworkStreamDesc[*]} ; i++)) ; do
		echo "$i - ${NetworkStreamDesc[$i]}"
	    done
	    ReadNum 0 $((${#NetworkStream[*]}-1))
	    network_stream_index=$ReturnVal

	    echo "Choose test:"
	    for ((i=0 ; i<${#ClientVODTestDesc[*]} ; i++)) ; do
		echo "$i - ${ClientVODTestDesc[$i]}"
	    done
	    ReadNum 0 $((${#ClientVODTest[*]}-1))
	    test_index=$ReturnVal

	    AppendTest "$package - ${NetworkStreamDesc[$network_stream_index]} ${ClientVODTestDesc[$test_index]}" \
		       "${NetworkStream[$network_stream_index]} ${ClientVODTest[$test_index]}"

 	elif [ ! -z "`echo "$package" | grep -i record`" ] ; then

	    # Choose record test
	    echo "Choose channel:"
	    for ((i=0 ; i<${#ChannelDesc[*]} ; i++)) ; do
		echo "$i - ${ChannelDesc[$i]}"
	    done
	    ReadNum 0 $((${#Channel[*]}-1))
	    channel_index=$ReturnVal

	    echo "Choose record stream:"
	    for ((i=0 ; i<${#RecordStreamDesc[*]} ; i++)) ; do
		echo "$i - ${RecordStreamDesc[$i]}"
	    done
	    ReadNum 0 $((${#RecordStream[*]}-1))
	    record_stream_index=$ReturnVal

	    echo "Choose record test:"
	    for ((i=0 ; i<${#RecordTestDesc[*]} ; i++)) ; do
		echo "$i - ${RecordTestDesc[$i]}"
	    done
	    ReadNum 0 $((${#RecordTest[*]}-1))
	    record_test_index=$ReturnVal

	    AppendTest "$package - ${ChannelDesc[$channel_index]} ${RecordStreamDesc[$record_test_index]} ${RecordTestDesc[$record_test_index]}" \
		       "${Channel[$channel_index]} ${RecordStream[$record_test_index]} ${RecordTest[$record_test_index]}"

	else
	    echo "Error - did not find package"
 	fi # add other packages for interactive mode

    else # non-interactive

	for ((i=0 ; i<${#Packages[*]} ; i++)) ; do
	    if [ ! -z "`echo ${PackagesEnable[$i]} | grep $platform`" ] ; then

 		if [ ! -z "`echo ${Packages[$i]} | grep -i init`" ] ; then # init
		    for ((j=0 ; j<${#Init[*]} ; j++)) ; do
			if [ ! -z "`echo ${InitEnable[$j]} | grep -i $platform`" ] ; then
			    AppendTest "${Packages[$i]} - ${InitDesc[$j]}" "${Init[$j]}"
			fi
		    done

		elif [ ! -z "`echo ${Packages[$i]} | grep -i playback`" ] ; then # playback
		    for ((j=0 ; j<${#LocalPlaybackStreams[*]} ; j++)) ; do
			if [ ! -z "`echo ${LocalPlaybackStreamsEnable[$j]} | grep -i $platform`" ] ; then
 			    for ((k=0 ; k<${#LocalPlaybackTests[*]} ; k++)) ; do
 				if [ ! -z "`echo ${LocalPlaybackTestsEnable[$k]} | grep -i $platform`" ] ; then
				    AppendTest "${Packages[$i]} - ${LocalPlaybackStreamsDesc[$j]} ${LocalPlaybackTestsDesc[$k]}" \
                                               "${LocalPlaybackStreams[$j]} ${LocalPlaybackTests[$k]}"
				fi
			    done
			fi
		    done

		elif [ ! -z "`echo ${Packages[$i]} | grep -i record`" ] ; then # record
		    for ((j=0 ; j<${#Channel[*]} ; j++)) ; do
			if [ ! -z "`echo ${ChannelEnable[$j]} | grep -i $platform`" ] ; then
 			    for ((k=0 ; k<${#RecordStream[*]} ; k++)) ; do
 				if [ ! -z "`echo ${RecordStreamEnable[$k]} | grep -i $platform`" ] ; then
				    for ((l=0 ; l<${#RecordTest[*]} ; l++)) ; do
					if [ ! -z "`echo ${RecordTestEnable[$l]} | grep -i $platform`" ] ; then
					    AppendTest "${Packages[$i]} - ${ChannelDesc[$j]} ${RecordStreamDesc[$k]} ${RecordTestDesc[$l]}" \
                                                       "${Channel[$j]} ${RecordStream[$k]} ${RecordTest[$l]}"
					fi
				    done
				fi
			    done
			fi
		    done

		elif [ ! -z "`echo ${Packages[$i]} | grep -i vod`" ] ; then # vod
		    for ((j=0 ; j<${#NetworkStream[*]} ; j++)) ; do
			if [ ! -z "`echo ${NetworkStreamEnable[$j]} | grep $platform`" ] ; then
			    for ((k=0 ; k<${#ClientVODTest[*]} ; k++)) ; do
				if [ ! -z "`echo ${ClientVODTestEnable[$k]} | grep $platform`" ] ; then
				    AppendTest "${Packages[$i]} - ${NetworkStreamDesc[$j]} ${ClientVODTestDesc[$k]}" \
                                               "${NetworkStream[$j]} ${ClientVODTest[$k]}"
				fi
			    done
			fi
		    done
 		else
		    echo "Error: Did not find package"
		    exit 1
		fi
	    fi
	done
    fi
fi

# run the tests. labrat_cmd is under $build_name
./run_labrat_tests.sh -p $platform -l $build_root/$build_name/labrat/bin -d "$test_desc" $tests

# store the result of the run
res=$?

# create 0.txt or 1.txt depending weather the run succeeded or not
# if success - copy the trace and test results so that they will be available on Cruise Control
if [ $res -eq 0 ]
then
	echo "All tests passed" > "/cygdrive/c/fusion/cruise/exec${build_num}/0.txt"
        # copy labrat test results
	cp -f $build_root/$build_name/labrat/bin/Reports/*.xml /cygdrive/c/fusion/cruise/exec${build_num}/.
	cp -f $build_root/$build_name/labrat/bin/Reports/*.xsl /cygdrive/c/fusion/cruise/exec${build_num}/.
	mv /cygdrive/c/fusion/cruise/exec${build_num}/Cruise.xml /cygdrive/c/fusion/cruise/exec${build_num}/main.xml
else
	rm -f "/cygdrive/c/fusion/cruise/exec${build_num}/0.txt"
	echo "There was a test failure!!!" > "/cygdrive/c/fusion/cruise/exec${build_num}/1.txt"
fi

# empty tests
tests=

# if interactive - ask if user wants to run another test
if [ "$interactive" = "y" ] ; then
    echo
    echo -n "Run another test? (y/n) "
    ReadYOrN
    run=$ReturnVal
else
    run=0 # if non-interactive - run one set of tests and exit
fi
done # while run=1

# return the result of the run
exit $res

