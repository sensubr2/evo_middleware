#!/bin/sh

# This script is used to run all tests every day at a certain hour.
# The scripts saves all the results, and sends a report via email.

#addition(31.3.11):
# new features were added to this script.
#it has 3 modes now
#1. normal mode - running without arguments.
#2. full silent run mode - running all test projects with full tests
#3. short silent run mode - running subset of projects (defined in test_project_map.sh) with sanity tests

# auto_run can't run on snapshot views for now. if it's snapshot view, exit
cleartool lsview -properties -full -cview | grep -q "Properties: snapshot"
if [ $? -eq 0 ] ; then
    echo "Auto_run can't run from snapshot view. Exiting"
    exit 1
fi


DEFAULT_TIME="02:00"
EMAIL_SUBJECT="MS Auto Tests Report"

# get argument for silent run if exists
length=$1
silent=$2
overnight=$3

SEND_EMAIL=1

if [ "$overnight" = "overnight" ] ; then
    NIGHT=1
else
    NIGHT=0
fi

export NIGHT=$NIGHT

source test_projects_map.sh
source common.sh # load generic functions and read paramters (IP, RPC)
source auto_run_funcs.sh # load ReadTime, SleepUntilNextRun and RunTests
source lock_funcs.sh

# used by run_cunit_funcs in generate lock file content.
export IS_AUTO_RUN=1

Usage()
{
    echo "Usage: $0 [full/short] [silent] [overnight]"
}

if [ -z "$length" ] ; then
    echo "defaulting to short tests. For full please run $0 full"
    length=short    
fi

export LENGTH=$length

if [ "$silent" = "silent" ] ; then    
    RETEST=0
else
    # check if user wants to build only
    ReadYOrN "Retest only failed projects (otherwise clean build and run everything)? (y/n) " "n"
    RETEST=$?
fi


#case running in silent run full mode
if [ "$length" == "full" ] ; then
    # select all test projects
    echo "Full tests were chosen... "
    i=0;
    j=0;
    while [ $i -lt ${#TEST_PROJECTS_ARRAY[*]} ] ; do 
	# add if we are testing everything or if it failed the last auto run
	if [ $RETEST -eq 1 ] && [ -f ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECTS_ARRAY[$i]}/OK ] ; then	    
	    PrintWithTime "Skipping ${TEST_PROJECTS_ARRAY[$i]} as it was successful the last time."
	else
	    SELECTED_TEST_PROJECTS_ARRAY[$j]=${TEST_PROJECTS_ARRAY[$i]}
 	    SELECTED_TEST_PROJECTS_ARRAY_BUILD_ONLY[$j]=${TEST_PROJECTS_ARRAY_BUILD_ONLY[$i]}
	    SELECTED_TEST_PROJECTS_ARRAY_BUILDS[$j]=${TEST_PROJECTS_ARRAY_BUILDS[$i]}
	    SELECTED_TEST_PROJECTS_ARRAY_IS_MULTI_PLATFORM[$j]=${TEST_PROJECTS_ARRAY_IS_MULTI_PLATFORM[$i]}
	    ((j++))
	fi
	((i++))
    done
    #choose sanity tests until full tests will be stable
    USE_FULL_TESTS=0
    # case we are running in silent run short mode.
elif [ "$length" == "short" ] ; then
    echo "Short tests were chosen... "
    k=0
    i=0
    j=0
    #select subset of test projects
    while [ $i -lt ${#SHORT_RUN_PROJECT_SUBSET[*]} ] ; do
	k=${SHORT_RUN_PROJECT_SUBSET[$i]}
	
	# add if we are testing everything or if it failed the last auto run
	if [ $RETEST -eq 1 ] && [ -f ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECTS_ARRAY[$k]}/OK ] ; then	    
	    PrintWithTime "Skipping ${TEST_PROJECTS_ARRAY[$k]} as it was successful the last time."
	else	    
	    SELECTED_TEST_PROJECTS_ARRAY[$j]=${TEST_PROJECTS_ARRAY[$k]}
	    SELECTED_TEST_PROJECTS_ARRAY_BUILD_ONLY[$j]=${TEST_PROJECTS_ARRAY_BUILD_ONLY[$k]}
	    SELECTED_TEST_PROJECTS_ARRAY_BUILDS[$j]=${TEST_PROJECTS_ARRAY_BUILDS[$k]}
	    SELECTED_TEST_PROJECTS_ARRAY_IS_MULTI_PLATFORM[$j]=${TEST_PROJECTS_ARRAY_IS_MULTI_PLATFORM[$k]}
	    ((j++))
	fi
	((i++))
    done
	#run only sanity
    USE_FULL_TESTS=0
else
    echo "Run mode: $length  not supported"
    Usage
    exit 1
fi

#case we are not running in silent mode
vobs_dir=`pwd | sed 's|\(.*/vobs\).*|\1|g'`
cd ..
root_dir=`pwd`
    
if [ "$silent" = "silent" ] ; then    
    # export a flag that represents silent run (in use in run_cunit.sh)
    export SILENT_RUN=1
    # set all values for silent run
    BUILD_ONLY=0
    CLEAN_BUILD=1
    #if it's a night build then take the list of address from a file and send to all
    if [ $NIGHT -eq 1 ] ; then
	TARGET_ADDRESS=`cat /usr/ms/bin/addresses_to_send_report`
    else
    # check if users wants an report via email	
	if [ -f ~/.auto_run_email ] ; then
	    TARGET_ADDRESS=`cat ~/.auto_run_email`
	    echo "Loaded email address $TARGET_ADDRESS from ~/.auto_run_email"
	fi
    fi
    echo "Running in silent mode..."
    BuildAndRunTestProjects ${SELECTED_TEST_PROJECTS_ARRAY[*]}
else    
    if [ $RETEST -eq 1 ] ; then
	BUILD_ONLY=0
	CLEAN_BUILD=0
    else
    	# check if user wants to build only
    	ReadYOrN "Would you like to build only? (y/n) " "n"
    	BUILD_ONLY=$?
    
    	# check if user wants to run a clean build
    	ReadYOrN "Clean builds? (y/n) " "y"
    	CLEAN_BUILD=$?
    fi

    # check if users wants an report via email
    if [ -f ~/.auto_run_email ] ; then
	TARGET_ADDRESS=`cat ~/.auto_run_email`
	echo "Loaded email address $TARGET_ADDRESS from ~/.auto_run_email"
    fi
    
#     if [ -z "$TARGET_ADDRESS" ] ; then
# 	ReadYOrN "Would you like to get an email report at the end? (y/n) " "y"
#     else
# 	ReadYOrN "Would you like to get an email report to $TARGET_ADDRESS at the end? (y/n) " "y"
#     fi
    SEND_EMAIL=1
    
    if [ $SEND_EMAIL -eq 1 ] && [ -z "$TARGET_ADDRESS" ] ; then
	echo -n "Enter email address: "
	read TARGET_ADDRESS
	ReadYOrN "Is '$TARGET_ADDRESS' correct?" "y"
	while [ $? -eq 0 ] ; do 
	    echo -n "Enter email address: "
	    read TARGET_ADDRESS
	    ReadYOrN "Is '$TARGET_ADDRESS' correct?" "y"
	done
	echo $TARGET_ADDRESS > ~/.auto_run_email
    fi

    # Since we run builds in parallel on different views - all source code needs to checked in.
    # For developers of the testing system - you can leave the run scripts checked out as they 
    # are tiggered from the base view.
    echo "Searching for checkouts..."
    if [ ! -z "`cleartool lsprivate | grep checkedout`" ] ; then
	echo "Warning: You have checkouts, build will be based on checked in files only."
	echo "Checkouts are:"
	cleartool lsprivate | grep checkedout
	ReadYOrN "Check in all files in current activity? (y/n) " 
	if [ $? -eq 1 ] ; then    
	    cleartool ci -nc -cact
	else
	    ReadYOrN "Continue nevertheless? (y/n) " 
	    if [ $? -eq 0 ] ; then    
		echo "OK. Exiting...."
		exit 0
	    fi
	fi
    fi    
    
    ReadYOrN "Start now (otherwise will schedule)? (y/n) " "y"
    if [ $? -eq 1 ] ; then    
	echo ""
	BuildAndRunTestProjects 
    else
         # Reads the time to run the test from the input and sets it in $Time
	ReadTime $DEFAULT_TIME
    
        # loop forever and run the test everyday at the requested $Time
        while [ true ] ; do 
	    SleepUntilNextRun $Time
	    BuildAndRunTestProjects 
	done
    fi
fi

echo "Exiting auto run..."
