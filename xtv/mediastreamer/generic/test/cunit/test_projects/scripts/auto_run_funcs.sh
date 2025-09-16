#!/bin/bash

#functions used in auto_run.sh#

#############################
# DEFINITION of structures: #
############################# 

# build job structure:
#BUILD_JOB_WORKING[$i]=<0/1>
#BUILD_JOB_NAME[$i]=<name>
#BUILD_JOB_ID[$i]=<job_id>
#BUILD_JOB_WORKING_START[$i]=<time>
#BUILD_JOB_RELATED_TEST_PROJECTS[$i]=<index1 index2 etc> (to SELECTED_TEST_PROJECTS_ARRAY)
#BUILD_JOB_RESULT=<build exit code>

# run job structure
#RUN_JOB_WORKING[$i]=<0/1>
#RUN_JOB_NAME[$i]=<name>
#RUN_JOB_IS_MULTI_PLATFORM[$i]=<0/1>
#RUN_JOB_ID[$i]=<job_id>
#RUN_JOB_WAITING_STB[$i]=<0/1>
#RUN_JOB_WORKING_START[$i]=<time>
#RUN_JOB_STB_IPS[$i]=<ip1 ip2 etc> (selected stb ip)
#RUN_JOB_LOCK_PARAMS[$i]=<lock params parsed from ./run.sh> (gigo for auto_run meaningful for run_cunit / run_multi_platform


# test project structure
#SELECTED_TEST_PROJECTS_ARRAY[$i]=<test project name>
#SELECTED_TEST_PROJECTS_ARRAY_BUILD_ONLY[$i]=<0/1>
#SELECTED_TEST_PROJECTS_ARRAY_BUILDS[$i]=<build1 build2 etc>
#SELECTED_TEST_PROJECTS_ARRAY_RELATED_BUILD_JOBS[$i]=<index1 index2 etc>
#SELECTED_TEST_PROJECTS_ARRAY_RELATED_RUN_JOB[$i]=<index>

#############################
# End of definition         #
############################# 

base_view_name=`pwd | sed 's|/view/\([^/]*\)/.*|\1|'`
base_view_test_projects_dir=`pwd`
stream_name=`cleartool lsstream -s`

BUILD_JOBS_COUNTER=0
RUN_JOBS_COUNTER=0
ALLOW_RESCHEDULE=1

Cleanup()
{
    echo ""
    PrintWithTime "cleaning up..."
    
    if [ ! -z "`jobs -pr`" ] ; then
	for child_pid in `jobs -pr` ; do 
	    killtree $child_pid
	done
    fi

    while [ ! -z "`jobs -pr`" ] ; do
	PrintWithTime "waiting for background processes to exit..."
	sleep 1
    done
    
    if [ ! -z "$email" ] ; then
        # send email for what we have till now
	GetTime
	echo "Auto run was ABORTED at $GetTimeResult" >> /tmp/mail.$$.txt 	
	echo "Note: Results are only up to the interruption point" >> /tmp/mail.$$.txt 	
	echo "number of process when finish running `ps aux | grep -c $USER` " >> /tmp/mail.$$.txt
	echo "leftover process $(( `ps aux | grep -c $USER` - $num_process_at_start )) " >> /tmp/mail.$$.txt 		
	mutt -s "$EMAIL_SUBJECT for stream $stream_name - ABORTED!" $TARGET_ADDRESS <  /tmp/mail.$$.txt 
	PrintWithTime "Email report sent to $TARGET_ADDRESS with the results till now..."
	
        # remove the file which we used for sending mails with mutt
	/bin/rm -rf /tmp/*$$*
    fi

    PrintWithTime "Exiting..."
    
    exit
}

trap 'Cleanup' SIGINT
trap 'Cleanup' SIGKILL

# Read time from user (hh:mm)
ReadTime()
{
    # default time is first parameter
    default_time=$1

    echo -n "When do you want to run the tests? [$default_time] "
    read Time
    while [ ! -z "$Time" ] && [ -z "`echo $Time | grep '[01][0-9]:[0-5][0-9]\|[2][0-3]:[0-5][0-9]'`" ] ; do 
	echo -n "This is not a valid time. Please enter time: [$default_time] "
	read Time
    done
    if [ -z "$Time" ] ; then
	Time=$default_time
    fi
    echo "Will run tests automatically at $Time of every day"
}


# sleeps until the target time to run the tests
# Will block until time has arrived.
SleepUntilNextRun()
{
    # first parameter is the target time to run the tests.
    target_time=$1

    # parse hour and minutes.
    target_hour=`echo $target_time | cut -d ':' -f 1 | sed 's|^0||g'`
    target_min=`echo $target_time | cut -d ':' -f 2 | sed 's|^0||g'`
    target_sec=0
   
    waiting_for_next_run=1

    while [ $waiting_for_next_run -eq 1 ] ; do 
	
	# parse current hour minutes and seconds
	cur_hour=`date +%H | sed 's|^0||g'`
	cur_min=`date +%M | sed 's|^0||g'`
	cur_sec=`date +%S | sed 's|^0||g'`
	
	# calc sleep time. Eventaully sleep_time is in seconds.
	sleep_time=$(($target_hour-$cur_hour))
	sleep_time=$(($sleep_time*60)) # diff in mins
	sleep_time=$(($sleep_time+($target_min-$cur_min)))
	sleep_time=$(($sleep_time*60)) # diff in secs
	sleep_time=$(($sleep_time+($target_sec-$cur_sec)))
	
	# check if time to run tests.
	# this happens if sleep time is negative and not more
	# than 20 seconds after the target time.
	# if more than 20 seconds after the target time - wait for tomorrow.	
	if [ $sleep_time -lt 0 ] && [ $sleep_time -gt -20 ] ; then
	    waiting_for_next_run=0
	    echo "\nTime to run tests...."
	else
	    # check if should wait for tomorrow and if yes, add a whole day.
	    if [ $sleep_time -lt 0 ] ; then
		sleep_time=$(($sleep_time+(24*60*60)))
	    fi	    
	    
	    # calc time left. Time is in seconds so start from hours -> minutes -> seconds.
	    # in each iteration, remove the time we already calculated.
	    hours_left=$(($sleep_time/(60*60))) 
	    mins_left=$(((($sleep_time)-($hours_left*60*60))/60)) 
	    secs_left=$((($sleep_time-(($hours_left*60*60)+($mins_left*60)))))
	    
	    # print time left. Do carriage return so that the sentence would
	    # print only, but the time left will change.
	    printf "\rtime left %02d:%02d:%02d" $hours_left $mins_left $secs_left
	    sleep 1
	fi
    done
}

BuildAndRunTestProjects()
{    
    export interactive=n
    num_process_at_start=`ps aux | grep -c $USER` 
    root_dir=`pwd`
    num_continuous_success_days=0
    num_continuous_success_days_file=${USER_LINUX_RESULTS_DIR}/../days_counter_file

    # print information about tests
    echo "A results email will be sent to $TARGET_ADDRESS"
    i=0
    echo ""
    echo "********************************************************************************"
    echo "* Building and running test projects:"
    echo "* ----------------------------------- "
    while [ $i -lt ${#SELECTED_TEST_PROJECTS_ARRAY[*]} ] ; do 
	echo "* ${SELECTED_TEST_PROJECTS_ARRAY[$i]}"
	((i++))
    done
    echo "********************************************************************************"

    if [ $SEND_EMAIL -eq 1 ] ; then
	stream_name=`cleartool lsstream -s`

        # create an empty file (with \n) which will be used for sending
        # mails with mutt
	/bin/rm -f /tmp/mail.$$.txt 
	echo "Report for stream $stream_name:" > /tmp/mail.$$.txt 
	echo "" >> /tmp/mail.$$.txt
	echo "number of process when starting running $num_process_at_start " >> /tmp/mail.$$.txt
	if [ $BUILD_ONLY -eq 1 ] ; then
	    echo "Build only was requested" >> /tmp/mail.$$.txt
	    echo "" >> /tmp/mail.$$.txt
	fi
	GetTime
	echo "Auto run started at $GetTimeResult" >> /tmp/mail.$$.txt 
	echo "" >> /tmp/mail.$$.txt 
	echo "" >> /tmp/mail.$$.txt 
 	email="/tmp/mail.$$.txt"
	
	BackgroundExecuteAllTestProjects /tmp/mail.$$.txt
	
        # send email
	GetTime
	echo "Auto run finished at $GetTimeResult" >> /tmp/mail.$$.txt 	
	echo "number of process when finish running `ps aux | grep -c $USER` " >> /tmp/mail.$$.txt 	
	echo "leftover process $(( `ps aux | grep -c $USER` - $num_process_at_start))" >> /tmp/mail.$$.txt 
	FAILED_TESTS=`grep "ERROR" /tmp/mail.$$.txt | wc -l`

	if [ $FAILED_TESTS -ne 0 ] ; then
	    STATUS="ERROR"
	else
	    STATUS="SUCCESS"
	    if [ $NIGHT -eq 1 ] ; then
		num_continuous_success_days=( $(<$num_continuous_success_days_file ) )
		num_continuous_success_days=$((num_continuous_success_days+1))
		STATUS=$STATUS" ("$num_continuous_success_days" days)"
	    fi
	    promote_baseline_if_needed
	fi
	if [ $NIGHT -eq 1 ] ; then
	    echo "$num_continuous_success_days" > $num_continuous_success_days_file
	fi

	mutt -s "$STATUS - $EMAIL_SUBJECT for stream $stream_name num of failed test projects is $FAILED_TESTS" $TARGET_ADDRESS <  /tmp/mail.$$.txt 
	PrintWithTime "Email report sent to $TARGET_ADDRESS"
	
        # remove the file which we used for sending mails with mutt
	/bin/rm -rf /tmp/*$$*
    else
	BackgroundExecuteAllTestProjects 
    fi
    
    # tar all reports so that they can be attached to baseline release notes.
    # cd ${USER_LINUX_RESULTS_DIR}
#     /bin/rm -f Reports.tar
#     PrintWithTime "Creating reports tar ball...."
#     tar -cvf Reports.tar * --exclude=*.log --exclude=$PROCESS_NAME --exclude=*.txt > /dev/null
#     PrintWithTime "Reports.tar was created in `pwd`"
    PrintWithTime "Done"
}


# input build_name. Globals: base_view_name, mail (mail file name)
# output RESULT - index of the newly created build job.
CreateBuildJob()
{
    build_name=$1
    
    # determine path to view for this (background) build. Will enter the test project on the target view.
    path=/view/${base_view_name}_${build_name}/`echo $PWD | sed "s|/view/$base_view_name/||g"`/${build_name}

    # try to start the view in case it exists but not started. No harm if it is already started.
    cleartool startview ${base_view_name}_${build_name} 2>/dev/null    

    # Check if the view exists.
    if [ ! -d /view/${base_view_name}_${build_name} ] ; then
	# create dynamic view now
	PrintWithTime "View for background build does not exists. Creating now..."
	cleartool startview ${base_view_name}_${build_name} 2>/dev/null
	echo "cleartool mkview -stream $stream_name@/vobs/XTV_PVOB -tag ${base_view_name}_${build_name} -stgloc -auto"
	cleartool mkview -stream $stream_name@/vobs/XTV_PVOB -tag ${base_view_name}_${build_name} -stgloc -auto
    else
	if [ $CLEAN_BUILD -eq 1 ] ; then
	    PrintWithTime "View for background build already exists. just sync the view & remove all private files /view/${base_view_name}_${build_name}"
	    # sync view just in case we had a rebase on the base view.
	    cd /view/${base_view_name}_${build_name}
	    cleartool setcs -stream
	    # and remove all private files, in case we have left overs from interrupted ms_change_cs
	    rm -rf `cleartool lsprivate`
	    cd - > /dev/null # avoid the print
	fi
    fi

    # start working on that view in the BACKGROUND.
    BuildTestProject $path $mail &		
    BUILD_JOB_WORKING[$BUILD_JOBS_COUNTER]=1
    BUILD_JOB_NAME[$BUILD_JOBS_COUNTER]=$build_name
    BUILD_JOB_ID[$BUILD_JOBS_COUNTER]=$!	
    GetTime
    BUILD_JOB_WORKING_START[$BUILD_JOBS_COUNTER]=$GetTimeResult
    RESULT=$BUILD_JOBS_COUNTER
    ((BUILD_JOBS_COUNTER++))
    #PrintWithTime "Background build of $build_name started...."
}

# input build_name 
# result is RESULT which will hold the index or -1 if not found.
FindBuild()
{
    build_name=$1
    RESULT=-1

    local i=0
    while [ $i -lt ${#BUILD_JOB_WORKING[*]} ] ; do
	if [ "${BUILD_JOB_NAME[$i]}" = "$build_name" ] ; then
	    RESULT=$i
	    break
	fi
	((i++))
    done
}

# input: run_name (test_project ot run), is_multi_platform
# output RESULT which is the index to the run job array.
CreateRunJob()
{
    run_name=$1
    is_multi_platform=$2
    path=`echo $PWD`/${run_name}
    echo ""

    # will wait until it manages to find and lock all STBs. in BACKGROUND
    FindSTBForTestProject $path &

    RUN_JOB_WORKING[$RUN_JOBS_COUNTER]=1
    RUN_JOB_NAME[$RUN_JOBS_COUNTER]=$run_name
    RUN_JOB_IS_MULTI_PLATFORM[$RUN_JOBS_COUNTER]=$is_multi_platform
    RUN_JOB_ID[$RUN_JOBS_COUNTER]=$!
    RUN_JOB_WAITING_STB[$RUN_JOBS_COUNTER]=1
    GetTime
    RUN_JOB_WORKING_START[$RUN_JOBS_COUNTER]=$GetTimeResult    

    RESULT=$RUN_JOBS_COUNTER
    ((RUN_JOBS_COUNTER++))
#    RUN_JOBS_COUNTER=$(($RUN_JOBS_COUNTER+1))
}

FindRun()
{
    run_name=$1
    RESULT=-1
    local i=0
    while [ $i -lt ${#RUN_JOB_WORKING[*]} ] ; do
	if [ "${RUN_JOB_NAME[$i]}" = "$run_name" ] ; then
	    RESULT=$i
	    break
	fi
	((i++))
    done
}

# checks the status of the build jobs and executes run jobs if needed.
CheckBuildJobs()
{
    local i=0
    while [ $i -lt ${#BUILD_JOB_WORKING[*]} ] ; do
	
	# check if build job is done
	if [ ${BUILD_JOB_WORKING[$i]} -eq 1 ] && [ -z "`jobs -p | grep ${BUILD_JOB_ID[$i]}`" ] ; then		
	    # wait will return quickly - as the job is done. But will set $? to be the return code.
	    wait ${BUILD_JOB_ID[$i]}
	    BUILD_JOB_RESULT[$i]=$?
	    BUILD_JOB_WORKING[$i]=0 # mark it as finished.
	    
	    # check affected test project
	    for test_project_index in ${BUILD_JOB_RELATED_TEST_PROJECTS[$i]} ; do 

	        # assume we can continue to run test project unless we find a running build or a failed build
		can_continue_to_run=1
		if [ $BUILD_ONLY -eq 1 ] ; then
		    # user requested to build only.
		    can_continue_to_run=0
		elif [ ${SELECTED_TEST_PROJECTS_ARRAY_BUILD_ONLY[$test_project_index]} -eq 1 ] ; then
			# build only - no need to run
		    can_continue_to_run=0
		    PrintWithTime "${SELECTED_TEST_PROJECTS_ARRAY[$test_project_index]} is marked as build only. Skipping run"
		else # check status of all builds
		    for build in ${SELECTED_TEST_PROJECTS_ARRAY_BUILDS[$test_project_index]} ; do
			FindBuild $build
			if [ ${BUILD_JOB_WORKING[$RESULT]} -eq 1 ] || [ ${BUILD_JOB_RESULT[$RESULT]} -ne 0 ] ; then
			    can_continue_to_run=0
			    break
			fi
		    done
		fi

		# check if still can run
		if [ $can_continue_to_run -eq 1 ] ; then
		    CreateRunJob ${SELECTED_TEST_PROJECTS_ARRAY[$test_project_index]} ${SELECTED_TEST_PROJECTS_ARRAY_IS_MULTI_PLATFORM[$test_project_index]}
		    # save the run job index for this test project
		    SELECTED_TEST_PROJECTS_ARRAY_RELATED_RUN_JOB[$test_project_index]=$RESULT
		fi
	    done	    
	fi
	((i++))
    done
}

CheckRunJobs()
{
    local i=0
    while [ $i -lt ${#RUN_JOB_WORKING[*]} ] ; do
	path=`echo $PWD`/${RUN_JOB_NAME[$i]}
	if [ ${RUN_JOB_WORKING[$i]} -eq 1 ] ; then 
	    # if we are waiting for an STB - check if done and can continue to run tests
	    if [ ${RUN_JOB_WAITING_STB[$i]} -eq 1 ] ; then 
		if [ -z "`jobs -p | grep ${RUN_JOB_ID[$i]}`" ] ; then
		    # if we finished the search for STB stage - move to run the tests
		    echo ""		
		    RUN_JOB_STB_IPS[$i]="`grep 'lock-ip-params:' ${USER_LINUX_RESULTS_DIR}/${RUN_JOB_NAME[$i]}/search_log.txt | sed 's|.*:\(.*\)|\1|'`"
		    RUN_JOB_LOCK_PARAMS[$i]="`grep 'lock-id-params:' ${USER_LINUX_RESULTS_DIR}/${RUN_JOB_NAME[$i]}/search_log.txt | sed 's|.*:\(.*\)|\1|'`" # for release later
		    
		    PrintWithTime "Search done for ${RUN_JOB_NAME[$i]}. Using STB(s) ${RUN_JOB_STB_IPS[$i]}"
		    RunTestProject $path $mail "${RUN_JOB_LOCK_PARAMS[$i]}" "${RUN_JOB_IS_MULTI_PLATFORM[$i]}" &		    
		    RUN_JOB_ID[$i]=$! #update job id
		    RUN_JOB_WAITING_STB[$i]=0 # change state not not searching any more - but testing.
		    GetTime
		    RUN_JOB_WORKING_START[$i]=$GetTimeResult
		fi
	    else # wait tests to finish....
                # check if done running tests
		if [ -z "`jobs -p | grep ${RUN_JOB_ID[$i]}`" ] ; then
		    echo ""
 		    # we finished running tests - good, take the result
		    wait ${RUN_JOB_ID[$i]}
		    run_result=$?
		    RUN_JOB_WORKING[$i]=0
		    RUN_RESULT[$i]=$run_result
		    # last call to run.sh to release - this time not in the background as it is a quick operation.
		    ReleaseTestProject $path "${RUN_JOB_LOCK_PARAMS[$i]}"
		    # finished life cycle of this run job.
		else # job is running - check that no one stole the STB
		    if [ $ALLOW_RESCHEDULE -eq 1 ] ; then
			reschedule=0
			for stb_ip in ${RUN_JOB_STB_IPS[$i]} ; do 
			    SetLockFileName $stb_ip
			    GetCurrentOwnerOfLockFile $lock_file_name
			    if [ "$owner" != "`whoami`" ] ; then
				echo ""
				PrintWithTime "$owner stole ${RUN_JOB_STB_IPS[$i]} which you used for ${RUN_JOB_NAME[$i]}. Killing run..."
				reschedule=1
				break
			    fi
			done
			if [ $reschedule -eq 1 ] ; then
			    #release & kill all releated resource for this test project
			    ReleaseTestProject $path "${RUN_JOB_LOCK_PARAMS[$i]}"
			    killtree ${RUN_JOB_ID[$i]}
			    PrintWithTime "Rescheduling ${RUN_JOB_NAME[$i]}..."
			    FindSTBForTestProject $path &
			    RUN_JOB_ID[$i]=$!
			    RUN_JOB_WAITING_STB[$i]=1
			    GetTime
			    RUN_JOB_WORKING_START[$i]=$GetTimeResult
			    
			fi
		    fi		
		fi    
	    fi
	fi
	((i++))
    done
}


# buld all tests. 
# Tests that are run are those that are in directories started with auto_
BackgroundExecuteAllTestProjects()
{    
    mail=$1
    
    export interactive=n

    PrintWithTime "Starting all builds and runs in background"  

    # execute all selected test projects
    i=0
    while [ $i -lt ${#SELECTED_TEST_PROJECTS_ARRAY[*]} ] ; do
	for build in ${SELECTED_TEST_PROJECTS_ARRAY_BUILDS[$i]} ; do # we may have more than 1 build for 1 test project
	    FindBuild $build #check if such a build is already running.
	    if [ $RESULT -eq -1 ] ; then # -1 means we didn't find.
		CreateBuildJob $build		
		BUILD_JOB_RELATED_TEST_PROJECTS[$RESULT]="$i"
	    else # if we found a job, just add a pointer to this test project
		BUILD_JOB_RELATED_TEST_PROJECTS[$RESULT]="${BUILD_JOB_RELATED_TEST_PROJECTS[$RESULT]} $i"		
	    fi
	    # add the index of the build job to the test project build jobs list.
	    SELECTED_TEST_PROJECTS_ARRAY_RELATED_BUILD_JOBS[$i]="${SELECTED_TEST_PROJECTS_ARRAY_RELATED_BUILD_JOBS[$i]} $RESULT"
	done	
	((i++))
    done

    # sleep a few seconds before starting to monitor the builds.
    sleep 5

    j=0
    while [ true ] ; do
	echo -n "."
	((j++))
	if [ $(($j%60)) -eq 0 ] ; then
	    PrintJobsStatus
	fi
	    
	jobs > /dev/null #hack - for some reason jobs get stuck without this
	sleep 1
	
	CheckBuildJobs

	CheckRunJobs	              

	if [ -z "`jobs`" ] ; then 
	    PrintJobsStatus
	    PrintWithTime "No more background jobs. Done!"
	    # will exit main loop and will finish auto_run
	    break
	fi
    done
}

PrintJobsStatus()
{
    local i=0
    echo ""
    echo "----------------------------------------------"
    PrintWithTime "Background jobs status:"
    while [ $i -lt ${#SELECTED_TEST_PROJECTS_ARRAY[*]} ] ; do
	echo "Test project ${SELECTED_TEST_PROJECTS_ARRAY[$i]}: "	
	for build_job_index in ${SELECTED_TEST_PROJECTS_ARRAY_RELATED_BUILD_JOBS[$i]} ; do
	    if [ ${BUILD_JOB_WORKING[$build_job_index]} -eq 1 ] ; then
		if [ "${BUILD_JOB_NAME[$build_job_index]}" = "${SELECTED_TEST_PROJECTS_ARRAY[$i]}" ] ; then
		    echo -n "    building... "
		else
		    echo -n "    building ${BUILD_JOB_NAME[$build_job_index]}... "
		fi
		echo -n "(job id ${BUILD_JOB_ID[$build_job_index]} started at ${BUILD_JOB_WORKING_START[$build_job_index]})"
	    else
		if [ "${BUILD_JOB_NAME[$build_job_index]}" = "${SELECTED_TEST_PROJECTS_ARRAY[$i]}" ] ; then
		    echo -n "    build finished "
		else
		    echo -n "    build of ${BUILD_JOB_NAME[$build_job_index]} finished "
		fi
		echo -n "(result ${BUILD_JOB_RESULT[$build_job_index]}) "
	    fi
	    echo ""
	done
	if [ ! -z "${SELECTED_TEST_PROJECTS_ARRAY_RELATED_RUN_JOB[$i]}" ] ; then
	    run_job_index=${SELECTED_TEST_PROJECTS_ARRAY_RELATED_RUN_JOB[$i]}
	    if [ ${RUN_JOB_WORKING[$run_job_index]} -eq 1 ] ; then
		if [ ${RUN_JOB_WAITING_STB[$run_job_index]} -eq 1 ] ; then
		    echo -n "    Waitng free STB(s)... (job id ${RUN_JOB_ID[$run_job_index]} "
		    echo -n "since ${RUN_JOB_WORKING_START[$run_job_index]})"
		else
		    echo -n "    running... (job id ${RUN_JOB_ID[$run_job_index]} "
		    echo -n "started at ${RUN_JOB_WORKING_START[$run_job_index]})"
		fi
	    else
		echo -n "    run finished (result ${RUN_RESULT[$run_job_index]})"
	    fi
	    echo ""			
	fi		
	((i++))
    done
    echo "jobs:"
    jobs -p
    echo "----------------------------------------------"
}


# builds one test project (this function is executed in the BACKGROUND.
# returns build result (will be found using wait command).
BuildTestProject()
{
#     for testing - uncomment
#    if [ $DEBUGGIN == 1]
#	sleep_time=$(($RANDOM%20))
#	echo "(bulid $1) sleeping for $sleep_time"
#	sleep $sleep_time
#	return $(($RANDOM%2))
#    fi
#     for testing - uncomment

    # first parameter is the directory of the test project to build and run.
    test_project_dir=$1
    mail=$2

    # The name of the directory is the test project name.
    # parse the directory without the full path. 
    # For example 
    # /view/gmoshitc_ms_comp_hamal/vobs/CMS_MEDIA_SERVICES/Media_Streamer/generic/tests/cunit/test_projects/auto_M4_debug -> auto_M4_debug
    test_project_name=`echo $test_project_dir | sed 's|.*/||g'`

    # Print a message that we are entering the test project.
    # the message will start with the current time.
    #PrintWithTime "Entering test project $test_project_name" 
    cd $test_project_dir

    # remove old files from the current test project.
    /bin/rm -rf *txt* 2>/dev/null
    /bin/rm -rf *log* 2>/dev/null
    /bin/rm -rf *tgz* 2>/dev/null
    /bin/rm -rf Report 2>/dev/null

    # remove files from old run of auto_run. Wlll also remove the OK file
    /bin/rm -rf ${USER_LINUX_RESULTS_DIR}/${test_project_name}/* 2> /dev/null

    # make dir if it does not exist
    mkdir -p ${USER_LINUX_RESULTS_DIR}/${test_project_name} 2> /dev/null

    # Redirect STDERR to STDOUT, and STDOUT to a file.
    # tee is not working properly. It sometimes get stuck. 
    #./build.sh 2>&1 | tee /tmp/build_results.$$.txt 
    if [ $CLEAN_BUILD -eq 1 ] ; then
	# Print a message that clean is starting.
	PrintWithTime "Cleaning & building $test_project_name...." 

	./clean.sh > ${USER_LINUX_RESULTS_DIR}/${test_project_name}/clean_log.txt 2>&1
    else 
        # Print a message that build is starting.
	PrintWithTime "Building ${test_project_name}...." 
    fi

    # start building
    ./build.sh > ${USER_LINUX_RESULTS_DIR}/${test_project_name}/build_log.txt 2>&1
    build_result=${PIPESTATUS[0]}           

    # if mail file exists - write result and link in windows style.
    if [ ! -z "$mail" ] ; then
	if [ $build_result -eq 0 ] ; then
	    echo "Build of test project $test_project_name was successful" >> $mail
	else
	    echo "ERROR: Build of test project $test_project_name FAILED" >> $mail
	fi
	echo "    Build log: ${USER_WINDOWS_RESULTS_DIR}\\${test_project_name}\\build_log.txt" >> $mail
	echo "" >> $mail
    fi
	
    # in any case print status and path to build log to stdout.
    echo ""
    if [ $build_result -eq 0 ] ; then
	PrintWithTime "Build of test project $test_project_name was successful"
    else
	PrintWithTime "ERROR: Build of test project $test_project_name FAILED"
    fi
    PrintWithTime "    Build log: ${USER_LINUX_RESULTS_DIR}/${test_project_name}/build_log.txt"

    return $build_result
}

# input test_project_dir
# output none
# runs in background and blocks until enough STBs are locked.
FindSTBForTestProject()
{   
#     for testing - uncomment
#    if [ $DEBUGGIN == 1]
#     sleep_time=$(($RANDOM%20))
#     echo "(find $1) sleeping for $sleep_time"
#     sleep $sleep_time
#     return $(($RANDOM%2))
#    fi
#     for testing - uncomment

    # first parameter is the directory of the test project to build and run.
    test_project_dir=$1

    # The name of the directory is the test project name.
    # parse the directory without the full path. 
    # For example 
    # /view/gmoshitc_ms_comp_hamal/.../test_projects/auto_M4_debug -> auto_M4_debug
    test_project_name=`echo $test_project_dir | sed 's|.*/||g'`

    # Print a message that we are entering the test project.
    # the message will start with the current time.
    #PrintWithTime "Entering test project $test_project_name" 
    cd $test_project_dir

    # if build is ok contine to run test project
    PrintWithTime "Searching for free STB for ${test_project_name}...." 
	
    PrintWithTime "    search log: ${USER_LINUX_RESULTS_DIR}/${test_project_name}/search_log.txt" 
    mkdir -p ${USER_LINUX_RESULTS_DIR}/${test_project_name} 2> /dev/null
    echo " going to run ./run.sh -lock-only > ${USER_LINUX_RESULTS_DIR}/${test_project_name}/search_log.txt 2>&1"
    ./run.sh -lock-only > ${USER_LINUX_RESULTS_DIR}/${test_project_name}/search_log.txt 2>&1
}


RunTestProject()
{   
#     for testing - uncomment
#    if [ $DEBUGGIN == 1]
#     sleep_time=$(($RANDOM%20))
#     echo "(run $1) sleeping for $sleep_time"
#     sleep $sleep_time
#     return $(($RANDOM%2))
#fi
#     for testing - uncomment

    # first parameter is the directory of the test project to build and run.
    test_project_dir=$1
    mail=$2
    lock_params=$3
    is_multi_platform=$4

    # The name of the directory is the test project name.
    # parse the directory without the full path. 
    # For example 
    # /view/gmoshitc_ms_comp_hamal/.../test_projects/auto_M4_debug -> auto_M4_debug
    test_project_name=`echo $test_project_dir | sed 's|.*/||g'`

    # Print a message that we are entering the test project.
    # the message will start with the current time.
    #PrintWithTime "Entering test project $test_project_name" 
    cd $test_project_dir

    # if build is ok contine to run test project
    PrintWithTime "Running ${test_project_name}...." 
	
    # run test project and save standard output and error to file
    PrintWithTime "    run script log: ${USER_LINUX_RESULTS_DIR}/${test_project_name}/run_log.txt" 
    mkdir -p ${USER_LINUX_RESULTS_DIR}/${test_project_name} 2> /dev/null

    #note - we do not want to release the locks when done since we are also monitoring the 
    # locks at the auto run level to check if the STB was stolen. 
    # therefore if the run removes the lock at the end, we have a race.
    # the solution is to remove locks explicitly from auto run after we know we are done. (See next function)
    echo "going to run ./run.sh $lock_params -do-not-release > ${USER_LINUX_RESULTS_DIR}/${test_project_name}/run_log.txt 2>&1	    "
    ./run.sh $lock_params -do-not-release > ${USER_LINUX_RESULTS_DIR}/${test_project_name}/run_log.txt 2>&1	    

    run_result=$?

    # if we succeeded, create the file that marks the test project as success.
    if [ $run_result -eq 0 ] ; then
	touch ${USER_LINUX_RESULTS_DIR}/${test_project_name}/OK
    fi

    if [ ! -z "$mail" ] ; then # send mail
	if [ $is_multi_platform -eq 0 ] ; then
	    if [ $run_result -eq 0 ] ; then
		echo "Run of test project $test_project_name was successful" >> $mail
	    else
		echo "ERROR: Run of test project $test_project_name FAILED" >> $mail
	    fi
	    echo "    project dir: ${USER_WINDOWS_RESULTS_DIR}\\${test_project_name}" >> $mail     
	    echo "    run.sh log:  ${USER_WINDOWS_RESULTS_DIR}\\${test_project_name}\\run_log.txt" >> $mail
	    echo "    report:      ${USER_WINDOWS_RESULTS_DIR}\\${test_project_name}\\Report\\${CUNIT_FILES_PREFIX}-Results.xml" >> $mail
	    echo "    stb log:     ${USER_WINDOWS_RESULTS_DIR}\\${test_project_name}\\$LOG_NAME" >> $mail
	else # multi platform 
	    if [ $run_result -eq 0 ] ; then
		echo "Run of multi platform test project $test_project_name was successful" >> $mail
	    else
		echo "ERROR: Run of multi platform test project $test_project_name FAILED" >> $mail
	    fi
	    echo "    project dir: ${USER_WINDOWS_RESULTS_DIR}\\${test_project_name}" >> $mail     
	    echo "    run.sh log:  ${USER_WINDOWS_RESULTS_DIR}\\${test_project_name}\\run_log.txt" >> $mail
	    echo "    report:      ${USER_WINDOWS_RESULTS_DIR}\\${test_project_name}\\Report\\${CUNIT_FILES_PREFIX}-Results.xml" >> $mail
	    echo "    joined log:  ${USER_WINDOWS_RESULTS_DIR}\\${test_project_name}\\$LOG_NAME" >> $mail
	fi
	if [ ! -z "`find . -name *core*`" ] ; then
	    echo "    core dump available!" >> $mail
	fi	    
	echo "" >> $mail
    fi
    echo ""
    
    # Print results to standard output
    if [ $is_multi_platform -eq 0 ] ; then
	if [ $run_result -eq 0 ] ; then
	    echo "Run of test project $test_project_name was successful" 
	else
	    echo "ERROR: Run of test project $test_project_name FAILED" 
	fi
	echo "    project dir: ${USER_LINUX_RESULTS_DIR}/${test_project_name}"      
	echo "    run.sh log:  ${USER_LINUX_RESULTS_DIR}/${test_project_name}/run_log.txt" 
	echo "    report:      ${USER_LINUX_RESULTS_DIR}/${test_project_name}/Report/${CUNIT_FILES_PREFIX}-Results.xml" 
	echo "    stb log:     ${USER_LINUX_RESULTS_DIR}/${test_project_name}/$LOG_NAME" 
    else # multi platform 
	if [ $run_result -eq 0 ] ; then
	    echo "Run of multi platform test project $test_project_name was successful" 
	else
	    echo "ERROR: Run of multi platform test project $test_project_name FAILED" 
	    fi
	echo "    project dir: ${USER_LINUX_RESULTS_DIR}/${test_project_name}"      
	echo "    run.sh log:  ${USER_LINUX_RESULTS_DIR}/${test_project_name}/run_log.txt" 
	echo "    report:      ${USER_LINUX_RESULTS_DIR}/${test_project_name}/Report/${CUNIT_FILES_PREFIX}-Results.xml" 
	echo "    joined log:  ${USER_LINUX_RESULTS_DIR}/${test_project_name}/$LOG_NAME" 
	fi
    if [ ! -z "`find . -name *core*`" ] ; then
	echo "    core dump available!" 
    fi	    
    echo "" 
	
    return $run_result
}

ReleaseTestProject()
{   
    # first parameter is the directory of the test project to build and run.
    test_project_dir=$1
    lock_params=$2

    # The name of the directory is the test project name.
    # parse the directory without the full path. 
    # For example 
    # /view/gmoshitc_ms_comp_hamal/.../test_projects/auto_M4_debug -> auto_M4_debug
    test_project_name=`echo $test_project_dir | sed 's|.*/||g'`

    # Print a message that we are entering the test project.
    # the message will start with the current time.
    #PrintWithTime "Entering test project $test_project_name" 
    cd $test_project_dir

    # if build is ok contine to run test project
    echo "going to run ./run.sh -release-only $lock_params > ${USER_LINUX_RESULTS_DIR}/${test_project_name}/release_log.txt 2>&1	    "
    ./run.sh -release-only $lock_params > ${USER_LINUX_RESULTS_DIR}/${test_project_name}/release_log.txt 2>&1	    

    cd ..
}

promote_baseline_if_needed()
{
    last_ms_bl=`cleartool lsbl -short | tail -n 1`@/vobs/XTV_PVOB
    promotion_level=`cleartool lsbl -l $last_ms_bl | grep "promotion level" | sed "s|promotion level:||" | sed "s| ||g"`

    if [ $promotion_level == "CI_BLD_PASSED" ] ; then
	cleartool chbl -nc -level TESTED $last_ms_bl
	echo "promoted level of" $last_ms_bl "from CI_BLD_PASSED to TESTED"
    else
	echo "promotion level for " $last_ms_bl is $promotion_level "and therefore cannot be promoted"
    fi
}

