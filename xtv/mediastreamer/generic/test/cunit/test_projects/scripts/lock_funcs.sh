#!/bin/bash

lock_time=60 # consider lock for 60 minutes
stb_ownership_semaphore=$LOCKS_FOLDER/LockSTB.lock

#input param1 STB_IP
#output lock_file_name
SetLockFileName()
{
    local stb_ip=$1

    # STB_IP is one of the out parameters of select_stb.sh
    if [ -z $stb_ip ] ; then
	echo "Error: stb_ip not defined. Exiting"
	exit 1
    fi	
    lock_file_name=$LOCKS_FOLDER/$stb_ip.lock
}

#input param1 lock_file_name
#output owner
GetCurrentOwnerOfLockFile()
{
    local lock_file_name=$1
    owner=`ls -l $lock_file_name | cut -d ' ' -f 3`
}


# Input: STB_IP, TEST_PROJECT, lock_time, stb_ownership_semaphore, interactive, optional: MULTI_TEST_PROJECT, MULTI_TEST_PROJECT_INSTANCE_ID 
# output: TOOK_OWNERSHIP=<true|false>
LockSTB()
{       
    # rm old locks
    local old_locks=`find $LOCKS_FOLDER -mmin +$lock_time` #finds all files that were modified last time more 
                                                               #than $lock_time minutes ago
    if [ ! -z "$old_locks" ] ; then
	/bin/rm -f $old_locks
    fi
    
    # determine lock file name for the STB we need
    SetLockFileName $STB_IP
    
    # todo: move to SetLockFileContent
    local lock_file_content="$TEST_PROJECT"
    
    if [ ! -z "$RUN_ID" ] ; then 
	lock_file_content="$lock_file_content $RUN_ID"
    fi   
    
    if [ ! -z "$IS_AUTO_RUN" ] ; then
	lock_file_content="$lock_file_content IS_AUTO_RUN=$IS_AUTO_RUN LENGTH=$LENGTH"
    fi	
    
    TOOK_OWNERSHIP=true # by default we take ownership unless we find it is locked by someone else.
    
    #Take semaphore - timeout after 5 seconds (in case a script died after taking the semaphore
    lockfile -l 5 $stb_ownership_semaphore

    # check if lock file exists
    if [ -f  $lock_file_name ] ; then
	GetCurrentOwnerOfLockFile $lock_file_name
	if [ "$owner" == "`whoami`" ] ; then # If I own the lock file - just make sure I don't clash with another
	                                     # test project I am running or with auto_run.
	    if [ ! -z "`cat $lock_file_name`" ] && [ "$lock_file_content" != "`cat $lock_file_name`" ] ; then
		# lock file content is differnt so it is locked for a different test project.
		echo "You are currently using $STB_IP to run test project \"`cat $lock_file_name`\""
		if [ "$interactive" = "y" ] ; then
		    ReadYOrN "Would you like to take the STB to run $TEST_PROJECT (y/n) " "n" 
		    if [ $? -eq 0 ] ; then
			echo "OK. Leaving STB to run `cat $lock_file_name`..."
			TOOK_OWNERSHIP=false
		    else
			echo "OK. Taking ownership"
			TOOK_OWNERSHIP=true
		    fi	
		else
		    TOOK_OWNERSHIP=false
		fi		   		
	    fi
	else # lock file exists but isn't mine
	    if [ "$interactive" = "y" ] ; then
		ReadYOrN "STB $STB_IP is being used by $owner, override ownership? (y/n) " "n" 
		if [ $? -eq 0 ] ; then
		    echo "OK. Leaving ownership to $owner and exiting..."
		    TOOK_OWNERSHIP=false
		else
		    echo "OK. Taking ownership"
		    TOOK_OWNERSHIP=true
		fi		
	    else # in non-interactive we don't override ownership.
		echo "User $owner is using $STB_IP! Not using STB..."
		TOOK_OWNERSHIP=false
	    fi
	fi
    fi
    
    # take ownership if needed
    if [ $TOOK_OWNERSHIP = "true" ] ; then
	if [ -f  $lock_file_name ] ; then
	    /bin/rm -f $lock_file_name
	fi
	echo $lock_file_content > $lock_file_name
    fi

    # release stb_ownership_semaphore
    /bin/rm -f $stb_ownership_semaphore
}


# this will be called at end of running - and will decide 
# accoring to the lock file content if to empty the file or erase it.
# input STB_IP
ReleaseLock()
{
    #lock function
    lockfile -l 5 $stb_ownership_semaphore
    
    SetLockFileName $STB_IP
    GetCurrentOwnerOfLockFile $lock_file_name
    if [ "$owner" == "`whoami`" ] ; then
	if [ -f $lock_file_name ] && [ ! -z "`cat $lock_file_name | grep IS_AUTO_RUN`" ]; then
	    # release the lock on the STB completely
	    echo "running in auto run"
	    /bin/rm -f $lock_file_name
	else
	    # otherwise just release the STB to be used for any test project - it will still be locked for the next period.
	    echo "not running in auto run"
	    echo "" > $lock_file_name
	fi
    fi

    # release stb_ownership_semaphore
    /bin/rm -f $stb_ownership_semaphore    
}

# input Same as LockSTB, WAIT_LOCK_FOREVER=<0|1 default 0>
# this function is to be used in silent mode only. Otherwise user chooses exactly what he wants to lock.
FindAndLockSTB()
{
    TOOK_OWNERSHIP=false
    local finished=0
    if [ -z "$WAIT_LOCK_FOREVER" ] ; then
	WAIT_LOCK_FOREVER=0
    fi
    while [ $TOOK_OWNERSHIP = "false" ] && [ $finished -eq 0 ] ; do       
	
	# First, try to lock over default STB if it exists.
	source $SCRIPTS_DIR/select_stb.sh -stb-type $STB_TYPE -silent
	# if STB_INDEX is not empty - try to lock it.
	if [ ! -z "$STB_INDEX" ] ; then	
	    #ping -w 2 $STB_IP > /dev/null
	    #if [ $? -eq 0 ] ; then
		LockSTB
	    #fi
	fi

        # if there's no default STB or it is being used, try to find a different one
	if [ -z "$STB_INDEX" ] || [ "$TOOK_OWNERSHIP" = "false" ] ; then
	    
	    # save in user_index the STB we just tried to lock in order not to try to lock it again.
	    if [ -z "$STB_INDEX" ] ; then	
		user_index=-1
	    else
		user_index=$STB_INDEX
	    fi
	    current_option=1 # option 1 is the first one. don't use 0
	    while [ true ] ; do 
		source $SCRIPTS_DIR/select_stb.sh -stb-type $STB_TYPE -silent -by-option $current_option
		# if this is the user one which we already checked before the while, skip it.
		if [ -z "$STB_INDEX" ] ; then # if STB_INDEX is empty - we finished iterating.
		    if [ $WAIT_LOCK_FOREVER -eq 1 ] ; then
			echo "Couldn't find available STB. Waiting 1 minute..."
			sleep 60
			break
		    else
			echo  "Finished checking all options but couldn't find a free STB"
			finished=1
			break;
		    fi
		else
		    if [ "$STB_INDEX" -eq $user_index ] ; then
			#countinue to the next one - no need to inc as it will be done after the if
			echo "skipping the user box"
		    else # we have a valid STB_INDEX to check if we can lock.
			#ping -w 2 $STB_IP > /dev/null
			#if [ $? -eq 0 ] ; then
			    echo "Trying to lock on $STB_IP."
			    LockSTB
			    if [ "$TOOK_OWNERSHIP" = "true" ] ; then
				break
			    fi
			#else
			#    echo "STB $STB_NAME is not responding, try next one... issuing health check..."
			#    ResurrectSTB & # done in background.
			#fi
		    fi
		fi
		((current_option++))
	    done
	fi    	
    done
}
