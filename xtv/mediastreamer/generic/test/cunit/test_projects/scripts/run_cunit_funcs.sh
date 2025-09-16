#!/bin/bash


# ResurrectSTB()
# {    
#     # this function should be called in the background (using &).
#     # it must not be sourced so that it will take a snapshot of
#     # all variables (STB_IP, STB_INDEX, STB_RPC, etc).
#     # it will not echo anything to avoid cluttering peoples shells.
#     # It will send an email report to the stb map owner (see address
#     # above) in case resurrect was needed.
    
#     cd $SCRIPTS_DIR

#     # ping with max timeout of 10 minutes.
#     ping -w 600 $STB_IP 2>/dev/null >/dev/null

#     # if it didn't respond after such a long period of wait.
#     if [ $? -ne 0 ] ; then
# 	# Trying to resurrect $STB_IP as it is not responding for too long...
# 	# Reboot is done in the background since it is waiting for the telnetd to 
# 	# startup and may wait forever if it doesn't. This will cause us not to move
# 	# to the next line (unless done in the background) 
# 	source ./reboot_stb.sh 2>/dev/null >/dev/null &
# 	subject="Resurrect attempt for $STB_IP"
# 	ping -w 120 $STB_IP 2>/dev/null >/dev/null
# 	if [ $? -eq 0 ] ; then
# 	    mutt -s "$subject success!" $stb_map_owner_email < /dev/null
# 	else
# 	    mutt -s "$subject failed - consider commenting at stb_map.sh!" $stb_map_owner_email < /dev/null
# 	fi
#     fi
# }


ListOptions()
{
    num=`find $CUNIT_DIR/groups -name "*.grp" | wc -l`
    if [ $num -eq 0 ] ; then
	echo "No cunit test groups found at $CUNIT_DIR" 
	exit 1
    fi
    echo "Choose Group:"
    i=0
    while [ $i -ne $num ] ; do 
	line=$(($i+1))
	options[$i]=`find $CUNIT_DIR/groups -name "*.grp" | head -$line | tail -1`
 	echo "$line"")" `echo ${options[$i]} | sed 's|.*/||g'`
	i=$line
    done
    
    echo -n "Choose option: "
    lrs_num=-1
    ReadNum 0 $num

    index=$(($ReturnVal-1))
    
    selected_group=${options[$index]}
    
    # list suites in group
    num=`cat $selected_group | grep -v "\^" | wc -l`
    if [ $num -eq 0 ] ; then
	echo "No cunit suites found in group $selected_group" 
	exit 1
    fi
    echo "Choose Suite:"
    i=0
    while [ $i -ne $num ] ; do 
	line=$(($i+1))
	options[$i]=`cat $selected_group | grep -v "\^" | head -$line | tail -1 | tr -d '\n\r'`
	echo "$line"")" `echo ${options[$i]} | sed 's|.*/||g'`
	i=$line
    done
    line=$(($i+1))
    echo "$line"") Run all suites in group"
    
    echo -n "Choose option: "
    all_suites_line=$line
    ReadNum 0 $line $line
    
    index=$(($ReturnVal-1))

    if [ $ReturnVal -eq $all_suites_line ] ; then
	# We are done. No need to create a custom group
	return
    else
	selected_group=$CUNIT_DIR/groups/custom_group.grp
	selected_suite=${options[$index]}
	if [ ! -e "$CUNIT_DIR/$selected_suite" ] ; then
	    echo "ERROR: $selected_suite does not exist. Your group is not defined properly. Please fix it."
	    exit 1
	fi

	# now list all tests in suite and check if user wants to use entire suite or create a custom one
	num=`cat $CUNIT_DIR/$selected_suite | grep -v "\^" | wc -l`
	if [ $num -eq 0 ] ; then
	    echo "No tests found in suite $selected_suite" 
	    exit 1
	fi
	echo "Choose Test:"
	i=0
	while [ $i -ne $num ] ; do 
	    line=$(($i+1))
	    options[$i]=`cat $CUNIT_DIR/$selected_suite | grep -v "\^" | head -$line | tail -1 | tr -d '\r\n'`
	    echo "$line"")" ${options[$i]}
	    i=$line
	done
	line=$(($i+1))
	echo "$line"") Run all tests in suite"
	
	echo -n "Choose option: "
	all_tests_line=$line
	ReadNum 0 $line $line
	index=$ReturnVal
	if [ $index -eq $all_tests_line ] ; then
 	    # We are done. No need to create a custom suite
	    echo $selected_suite > $selected_group
	    echo "^" >> $selected_group
	    return
	else
	    # echo -n "How many loops do you want to run the group? "
	    # ReadNum 1 1000 1
	    #selected_suite="./suites/custom_suite.sut"
	    #i=0
	    #rm -f $CUNIT_DIR/$selected_suite > /dev/null
	    #while [ $i -ne $NumLoops ] ; do 		
	    #  	 echo ${options[$index]} >> $CUNIT_DIR/$selected_suite
	    #	 i=$(($i+1))
	    #done
	    index=$index-1
	    selected_suite="./suites/custom_suite.sut"
	    echo ${options[$index]} > $CUNIT_DIR/$selected_suite
	    echo "^" >> $CUNIT_DIR/$selected_suite
	    echo $selected_suite > $selected_group
	    echo "^" >> $selected_group
	    return
	fi
    fi
}

PrepareSTBOptions()
{
    if [ -z "$reboot" ] ; then
	if [ "$interactive" = "y" ] ; then
	    ReadYOrN "Reboot? (y/n) " "n" 
	    reboot=$?
	else
	    reboot=1
	fi
    else
	echo "Reboot defined to $reboot"
    fi

    if [ -z "$init" ] ; then 
	if [ "$interactive" = "y" ] ; then
	    if [ $reboot -eq 0 ] ; then
		ReadYOrN "Initialize? (Do mounts, load drivers, etc.) (y/n) " "n"
		init=$?
	    else
		init=1
	    fi
	else
	    init=1
	fi
    else
	echo "Init defined to $init"
    fi
    
    if [ -z "$format" ] ; then 
	if [ "$interactive" = "y" ] ; then
	    ReadYOrN "Format? (y/n) " "n" 
	    format=$?
	else
	    format=1
	fi
    else
	echo "Fromat defined to $format"
    fi

    if [ -z "$log" ] ; then 
	if [ "$interactive" = "y" ] ; then
	    ReadYOrN "Send output to log? (y/n) " "n"
	    log=$?
	else
	    log=1
	fi
    else
	echo "log defined to $log"
    fi
}


PrepareSTB()
{
    
    if [ $reboot -eq 1 ] ; then
	source $SCRIPTS_DIR/reboot_stb.sh	
    fi
    
    if [ $init -eq 1 ] ; then
	source $SCRIPTS_DIR/init_stb.sh
    fi
}

KillTarget()
{   
    echo "Killing target on $STB_IP..."
    if [ $SILENT_MODE -eq 1 ] ; then 
	$SCRIPTS_DIR/kill_lrt_target_7401.sh | telnet $STB_IP 2>/dev/null >/dev/null
    else
	$SCRIPTS_DIR/kill_lrt_target_7401.sh | telnet $STB_IP
    fi        
}

PrepareToRunWithGdb() 
{   
    local bin_path=$1

    if [ -f $bin_path/MW_Process_real ] ; then
	if [ -z "`grep gdbserver $bin_path/MW_Process`" ] ; then
	    echo "In $bin_path/: MW_Process_real exists but MW_Process is not a script."
	    echo "Failing to prepare for gdb"
	fi
    else
	if [ ! -z "`grep gdbserver $bin_path/MW_Process`" ] ; then
	    echo "In $bin_path/: MW_Process is a script but MW_Process_real does not exist"
	    echo "Failing to prepare for gdb (or even to run)"
	fi
	cmd="/bin/mv -f $bin_path/MW_Process $bin_path/MW_Process_real"
	echo $cmd
	eval $cmd
	cmd="/bin/cp /users/ms/bin/MW_Process_debug $bin_path/MW_Process"
	echo $cmd
	eval $cmd
    fi
}

PrepareToRunWithoutGdb()
{
    local bin_path=$1

    if [ -f $bin_path/MW_Process_real ] ; then	
	if [ -z "`grep gdbserver $bin_path/MW_Process`" ] ; then
	    echo "In $bin_path/: MW_Process_real exists but MW_Process is not a script."
	    echo "This is inconsistant so be warned. Copying MW_Process_real to MW_Process whatsoever"    
	fi
	cmd="/bin/mv -f $bin_path/MW_Process_real $bin_path/MW_Process"
	echo $cmd
	eval $cmd	
    else
	if [ ! -z "`grep gdbserver $bin_path/MW_Process`" ] ; then
	    echo "In $bin_path/: MW_Process is a script but MW_Process_real does not exist"
		echo "don't know what to do"
	fi
    fi
}

create_calypso_ini_file()
{
    cp $SCRIPTS_DIR/ini_tpl $INI_FILE_NAME
    chmod 777 $INI_FILE_NAME
    sed -i "s|TESTS_PLACE_HOLDER|$TESTS|" $INI_FILE_NAME 
}


FlushInstructions()
{
    sync_file=target_host_sync_file
    
    # 1. Remove file and verify it was removed

    echo "rm -f $TARGET_STB_RUN_OUTPUT_PATH/$sync_file"
    
    while [ ! -z "`ls $HOST_STB_RUN_OUTPUT_PATH/$STB_IP | grep ${sync_file}`" ] ; do
	sleep 1;	
    done

    # now we are sure that the sync file was removed

    # 2. Create file (on target) and wait (on host) untill it is created
    
    # on the target, touch the file
    echo "touch $TARGET_STB_RUN_OUTPUT_PATH/$sync_file"
    echo "chmod 777 $TARGET_STB_RUN_OUTPUT_PATH/$sync_file" 

    # now on the host check if file exists
    while [ -z `ls $HOST_STB_RUN_OUTPUT_PATH/$STB_IP | grep ${sync_file}` ] ; do
	sleep 1;	
    done
}

FinishRun()
{
    mkdir -p ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID} 2> /dev/null
    if [ $log -eq 1 ] ; then
	/bin/cp -f ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP}/$LOG_NAME ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}/${LOG_NAME}
	echo "$PRINT_PREFIX log available at: ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}/${LOG_NAME}"
    fi
    /bin/cp -f $HOST_BIN_PATH/$PROCESS_NAME ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}/.
    echo "$PRINT_PREFIX Image available at: ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}/$PROCESS_NAME"
    if [ -f $HOST_BIN_PATH/core* ] ; then
	/bin/cp -f $HOST_BIN_PATH/core* ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}/.
	echo "$PRINT_PREFIX core dumped and available at: ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}"
    fi
    mkdir ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}/Report 2>/dev/null
    /bin/rm -f ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}/Report/*

    /bin/cp -rf ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP}/$CUNIT_FILES_PREFIX-Results*.xml ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}/Report/$CUNIT_FILES_PREFIX-Results.xml
    /bin/cp -rf $CUNIT_DIR/dtd/* ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}/Report/.
    echo "$PRINT_PREFIX Test report available at: ${USER_LINUX_RESULTS_DIR}/${TEST_PROJECT}/${RUN_ID}/Report/$CUNIT_FILES_PREFIX-Results.xml"
    
    if [ $STB_DRIVER != "default" ] ; then
	echo "Warning: drivers were overriden to $STB_DRIVER"
    fi

    if [ "$DO_NOT_RELEASE" != "yes" ] ; then
    	# we are done - release the lock on the STB
	ReleaseLock
    fi
    /bin/rm -f $HOST_STB_RUN_OUTPUT_PATH/$STB_IP/target_host_sync_file
}

CleanRunCunit()
{
    echo "$PRINT_PREFIX Aborting run cunit..."
    FinishRun
    exit -2
}