#!/bin/sh

# Functions used by run_multi_platform.sh

Usage()
{
    echo -e "Usage: $0 [-same] [-cdi-tracker] [-gdb-master] [-gdb-slaves] [-gui] [-num-slaves num] [-lock-only] [-do-not-release] [-release-only] [-master-stb-id num] [-slave-stb-ids num num2 num3] "
    echo -e "  Options for users:"
    echo -e "    -same\t\tUse same options as in last run of the script"
    echo -e "    -cdi-tracker\tEnables cdi tracker debug in the log"
    echo -e "    -gdb-master\t\tWill run the master STB under gdbserver. Wait for it to launch and then connect with the correct gdb"
    echo -e "    -gdb-slaves\t\tWill run all the slaves STBs under gdbserver. Wait for it to launch and then connect with the correct gdb. Make sure to do this quickly since the server will exit if it does not connect to all the client"
    echo -e "    -gui\t\tWill enter interactive mode (accepting soap calls). You can connect with the interactive GUI"
    echo -e "    -num-slaves\t\tWill override the number of slaves. Useful for testing with less STBs if the test does not require them"
    echo -e "  Options for usage by automation scripts (i.e. auto_run) - users should do not use them:"
    echo -e "    -lock-only\t\twill only find STBs and exit without releasing them. Details of the locked STBs are printed"
    echo -e "    -do-not-release\twill run the tests but will not release the STB when done. Should be used with -stb-id"
    echo -e "    -release-only\twill only release the STB. Should be used -stb-id"
    echo -e "    -master-stb-id\tEnforces the script to use a specific STB id for the master STB (index in stb_map.sh)"
    echo -e "    -slave-stb-ids\tEnforces the script to use a specific STBs id numbers for the slave STBs (indexes in stb_map.sh)"
    exit 1
}

#input instance_id
GenerateRunID()
{
    instance_id=$1
    RUN_ID=${MULTI_TEST_PROJECT}.${instance_id}
}

# automatically searches for slave STBs and master STB.
# if it does not manage to all STBs it will release those that it locked.
FindAndLockMultipleSTBs()
{
    # this loop will run only once in interactive mode, by from auto run will run forever until it finds all STBs.
    while [ true ] ; do 

	# Set the STB type and project for the slave (needed by select stb which is sourced).
	STB_TYPE=$SLAVE_STB_TYPE
	TEST_PROJECT=$SLAVE_TEST_PROJECT

	# start from index 1 to less or equal to num slaves
	z=1
	while [ $z -le $NUM_SLAVES ] ; do
	    
	    # Slave selection
	    echo ""
	    echo "Searching for STB for slave number $z"

	    GenerateRunID $z # this will affect the lock file contents
	    
	    # in interactive mode and we don't have a specific STB to use for slave $z
	    if [ "$interactive" = "n" ] && [ -z "${SLAVE_STB_IDS[$z]}" ] ; then 
		FindAndLockSTB
  		if [ "$TOOK_OWNERSHIP" = "true" ] ; then
		    # save the ID of the selected STB
		    SLAVE_STB_IDS[$z]=$STB_INDEX
		fi				
 	    elif [ ! -z "${SLAVE_STB_IDS[$z]}" ] ; then # if -same was used, or we got the stb id from -slave-stb-ids
                                                        # select the that id for the STB and try to lock it.
		echo ""
		echo "Using last run selection ${SLAVE_STB_IDS[$z]} for slave $z"
		# needs to be sourced so that its output params will be used by the LockSTB function
		source $SCRIPTS_DIR/select_stb.sh -by-index ${SLAVE_STB_IDS[$z]}
		LockSTB

	    else #otherwise we are in interactive mode - let the user select.
		echo ""
		echo "Selecting STB for slave number $z"
		while [ true ] ; do 
		    source $SCRIPTS_DIR/select_stb.sh -stb-type $STB_TYPE -do-not-save-as-default
		    LockSTB
		    if [ "$TOOK_OWNERSHIP" = "false" ] ; then
			ReadYOrN "Would you like to try a different STB? (if no - will free any locked STBs)" "n"
			if [ $? -eq 0 ] ; then
			    break
			fi
		    else
			# we have a locked stb for slave $z
			SLAVE_STB_IDS[$z]=$STB_INDEX
			echo SLAVE_STB_IDS[$z]=$STB_INDEX >> $LAST_TIME_SETTINGS_FILE
			break # stop searching for this slave
		    fi
		done
	    fi
	    # TOOK_OWNERSHIP is set by LockSTB
	    if [ "$TOOK_OWNERSHIP" = "false" ] ; then
		echo "Couldn't find free STB for slave number $z"
		break; # stop searching for other slaves - can't continue with not enough locked STBs
	    else
		
		echo "Took STB $STB_IP for slave number $z"
		SLAVE_STB_IPS[$z]=$STB_IP #save the IP
	    fi
	    ((z++))
	done
	
        # Master selection - continue only if we managed to take ownership over all slaves
	if [ "$TOOK_OWNERSHIP" = "true" ] ; then	
	    echo ""
	    echo "Searching for STB for master"

   	   # Set the STB type and project for the master (needed by select stb which is sourced).	    
	    STB_TYPE=$SLAVE_STB_TYPE
	    TEST_PROJECT=$MASTER_TEST_PROJECT
	    GenerateRunID 0 # this will affect the lock file contents
	    
   	    # in interactive mode just attempt to find and lock the first free STB.
	    if [ "$interactive" = "n" ] && [ -z "$MASTER_STB_ID" ] ; then 
		FindAndLockSTB
		if [ "$TOOK_OWNERSHIP" = "true" ] ; then
		    # save the ID of the selected STB
		    MASTER_STB_ID=$STB_INDEX # save the ID					
		fi				

 	    elif [ ! -z "$MASTER_STB_ID" ] ; then # if -same was used, or we got the stb id from -master-stb-id
                                                  # select the that id for the STB and try to lock it.
		echo ""
		echo "Using last run selection $MASTER_STB_ID for master"
		source $SCRIPTS_DIR/select_stb.sh -by-index $MASTER_STB_ID 
		LockSTB

	    else # the user will select a master STB.
		echo ""
		echo "Selecting STB for master"
		while [ true ] ; do 
		    source $SCRIPTS_DIR/select_stb.sh -stb-type $STB_TYPE -do-not-save-as-default
		    LockSTB
		    if [ "$TOOK_OWNERSHIP" = "false" ] ; then
			ReadYOrN "Would you like to try a different STB? (if no - will free any locked STBs)" "n"
			if [ $? -eq 0 ] ; then
			    break
			fi
		    else
			MASTER_STB_ID=$STB_INDEX
			echo MASTER_STB_ID=$STB_INDEX >> $LAST_TIME_SETTINGS_FILE				
			break
		    fi
		done
	    fi
	    if [ "$TOOK_OWNERSHIP" = "false" ] ; then
		echo "Couldn't find free STB for master"
	    else
		echo "Took $STB_IP for master for the multi test project"
		MASTER_STB_IP=$STB_IP 
	    fi
	fi
	
        # cleanup on error (no need to release master as it is the last one we tried to find and couldn't)
	if [ "$TOOK_OWNERSHIP" = "false" ] ; then
	    echo ""
	    echo "Could not find enough STBs to run multi test project"
	    while [ $z -gt 1 ] ; do
		z=$(($z-1))
		STB_IP=${SLAVE_STB_IPS[$z]}
		echo "Releasing $STB_IP which was locked for slave $z"
		ReleaseLock #completely - will remove lock file.
	    done	
	    if [ "$interactive" = "n" ] ; then 
		# this is what will happen in auto run - we will wait 1 minute before trying again to find STBs
		echo "Wait 60 seconds before trying again"
		unset SLAVE_STB_IDS #reset STB_IDs for next loop.
		sleep 60
	    else
		echo "Exiting"
		exit 1
	    fi
	    
	else # we are done - good...	
	    z=1
	    while [ $z -le ${#SLAVE_STB_IPS[*]} ] ; do 
		# save the slaves to the config file which is used by the cunit to identify the slaves to connect to
		echo "${SLAVE_STB_IPS[$z]}" >> $SLAVES_CFG_FILE
		((z++))
	    done
	    break
	fi
    done
}

# runs the slaves in the background in GUI mode (so that it can accept soap calls from the master's cunit
# run the master in cunit in the foreground.
RunSlavesAndMaster()
{    
    # from now on, all runs are in non interactive using the alredy selected STBs and the selected options (reboot, etc).
    export SILENT_RUN=1

    cd $SLAVE_TEST_PROJECT

    z=1
    while [ $z -le $NUM_SLAVES ] ; do
	GenerateRunID $z
        # run slaves in background in listening mode (gui - although we don't connect with GUI but with the server cunit) 
	echo "./run.sh -gui $run_args -stb-id ${SLAVE_STB_IDS[$z]} -run-id $RUN_ID $GDB_SLAVES -do-not-release -print-prefix 'cunit:'&"
	./run.sh -gui $run_args -stb-id ${SLAVE_STB_IDS[$z]} -run-id $RUN_ID $GDB_SLAVES -do-not-release -print-prefix 'cunit:' | awk "{ print strftime(\"%H:%M:%S\") \" SLAVE$z:\", \$0; system(\"\") }" &	    
	((z++))
	sleep 1; # useful to see output of each slave seperately
    done
    
    cd ..

    if [ $log -eq 1 ] ; then    
    	# Note that if this function runs in the backgrond it is very hard to find the slave PIDs as the 
    	# parent process gets killed and they are left orphaned. Therefore we write the PIDs to a file
    	# so that we can later make the clean up.
    	echo -n "SLAVES_JOB_IDS="
    	for slave in `jobs -p` ; do
    		echo -n "$slave "
    	done    
    	echo ""
    fi

    sleep 1
    
    cd $MASTER_TEST_PROJECT
    if [ "$GUI" = "yes" ] ; then
	run_args="$run_args -gui"
    fi

    GenerateRunID 0
    # run master - note that it does not run in the background (no & at the end) so will finish when cunit finishes.
    echo "./run.sh $run_args -group $group -stb-id $MASTER_STB_ID -run-id $RUN_ID $GDB_MASTER -do-not-release -print-prefix 'cunit:'"
    ./run.sh $run_args -group $group -stb-id $MASTER_STB_ID -run-id $RUN_ID $GDB_MASTER -do-not-release -print-prefix 'cunit:' | awk "{ print strftime(\"%H:%M:%S\") \" MASTER:\", \$0; system(\"\") }"
    RUN_RESULT=${PIPESTATUS[0]}    
    cd ..    

    FinishMultipleRuns # as RunSlavesAndMaster is piped to a log, it is actually beging ran in the background. 
                       # the slaves are in the background of the background process. Therefore the RunSlavesAndMaster 
                       # will not exit as it has background jobs and we must finish them in the context of this function

    if [ $log -eq 1 ] ; then
	echo $RUN_RESULT #requited to pass the result in case the function was run on a sub-shell
    fi
}


FinishMultipleRuns()
{
    # kill the slaves
    for slave_pid in `jobs -pr` ; do 
        killtree $slave_pid 2>/dev/null >/dev/null
    done
    
    if [ -z "$ABORTED" ] ; then
        echo "log available at: ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/$LOG_NAME"
        
        z=1
        while [ $z -le $NUM_SLAVES ] ; do
	    #copy slave files
	    /bin/rm -rf ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/slave$z
	    mkdir -p ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/slave$z/ 2>/dev/null
	    /bin/mv ${USER_LINUX_RESULTS_DIR}/${SLAVE_TEST_PROJECT}/${MULTI_TEST_PROJECT}.${z}/* ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/slave$z/.
	    rmdir ${USER_LINUX_RESULTS_DIR}/${SLAVE_TEST_PROJECT}/${MULTI_TEST_PROJECT}.${z}
	    echo "Slave $z files available at: ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/slave$z/"
	    ((z++))
        done
	
	#copy Report from master folder
	mkdir -p ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/Report 2>/dev/null
	/bin/rm -f ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/Report/*
	/bin/mv -f ${USER_LINUX_RESULTS_DIR}/${MASTER_TEST_PROJECT}/${MULTI_TEST_PROJECT}.0/Report/* ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/Report/.
	rmdir ${USER_LINUX_RESULTS_DIR}/${MASTER_TEST_PROJECT}/${MULTI_TEST_PROJECT}.0/Report
	echo "$PRINT_PREFIX Test report available at: ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/Report/$CUNIT_FILES_PREFIX-Results.xml"

	#copy master files
        /bin/rm -rf ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/master
        mkdir -p ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/master/ 2>/dev/null
        /bin/mv -f ${USER_LINUX_RESULTS_DIR}/${MASTER_TEST_PROJECT}/${MULTI_TEST_PROJECT}.0/* ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/master/.
        rmdir ${USER_LINUX_RESULTS_DIR}/${MASTER_TEST_PROJECT}/${MULTI_TEST_PROJECT}.0
        echo "Master files available at: ${USER_LINUX_RESULTS_DIR}/${MULTI_TEST_PROJECT}/master/"	
    fi
    
    # free unless we were instructed not to
    if [ "$DO_NOT_RELEASE" != "yes" ] ; then
        
        z=1
        while [ $z -le $NUM_SLAVES ] ; do
	    STB_IP=${SLAVE_STB_IPS[$z]}
	    # we are done - release the lock on the STB
	    ReleaseLock
	    ((z++))
        done
        
        STB_IP=$MASTER_STB_IP
	# we are done - release the lock on the STB
	ReleaseLock
    fi
}

CleanMultipleRuns()
{    
    ABORTED=1
    echo "Aborting..."
    FinishMultipleRuns
}

