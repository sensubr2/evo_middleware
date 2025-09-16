#!/bin/sh
#This file is the main wrapping file for CI Gateway-Performance tests

#Dependencies:
#1) this script is hard coded with one certain ATA-Analyzer which has the serial number 11510487
#2) the "core" test, the one that repeats itself (in gwp-test funcion) is considered to be constant and, hence, hardcoded
#assumption is we stay in scripts folder and cd only for small calculation, then cd back

#==============================================================================================================================================
#															Functions 														
#==============================================================================================================================================
clean(){
	echo -e "\n\nKillling STB processes...\n\n"
	if [ "$TAIL_MOUNT_PID" != "" ];then
		echo "killing TAIL_MOUNT_PID..."
		kill $TAIL_MOUNT_PID || kill -9 $TAIL_MOUNT_PID
	fi
	if [ "$TAIL_TEST_PID" != "" ];then
		echo "killing TAIL_TEST_PID..."
		kill $TAIL_TEST_PID || kill -9 $TAIL_TEST_PID
	fi
	if [ "$ATA_PID" != "" ];then
		echo "killing ATA_PID..."
		kill $ATA_PID || kill -9 $ATA_PID
	fi
	if [ "$tail_pid" != "" ];then
		echo "killing tail_pid..."
		kill $tail_pid || kill -9 $tail_pid
	fi
#	if test -d /tmp/gnuplot; then
#		rm -rf /tmp/gnuplot
#	fi
	#delete LabRat_Report.xml (created every labrat test, unnecessary duplication)
	test -f $LOG_DEST_DIR/LabRat_Report.xml && rm $LOG_DEST_DIR/LabRat_Report.xml
	test -d ~/SerialTek && rm -rf ~/SerialTek
	mv -f $MOUNT_POINT/scripts/stb_complete_log.txt $LOG_DEST_DIR
#	test -d /tmp/gnuplot && rm -rf /tmp/gnuplot	
}

#==============================================================================================================================================
check_status() { 
	if [[ $? != 0 || $1 == terminate ]]; then
		clean
		echo "Terminating..."
		kill $$ #exit here will only return from inside the function
	fi
}

#==============================================================================================================================================
compile_ATA_parser(){
	# automation/ata_log_parser is copied from vobs/UTILS_ETC/XTVFS_ATA_LOG_PARSER
	test -f ../ata_log_parser/compile.sh
	check_status "ATA parser files are not in automation/ata_log_parser/, you might want to check the load rules"
	cd ./ata_log_parser && ./compile.sh || check_status "ATAparser couldn't compile!!"
	#test -f ATAparser.exe || check_status "ATAparser couldn't compile!!"
	cd -
}

#==============================================================================================================================================
#not active because we call the software straight from the view
install_ATA_software(){
	TAR_DIR="$VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/"
	OUT_DIR=/tmp/ATA-analyzer
	LOG_DIR=$LOG_DEST_DIR
	test -d $OUT_DIR && rm -rf $OUT_DIR
	$VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/ATA_install.sh $TAR_DIR $OUT_DIR $LOG_DIR
	check_status "installing ATA software"
}

#==============================================================================================================================================
compile_gnuplot(){
	TAR_DIR="$VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation"
	OUT_DIR=/tmp/gnuplot
	LOG_DIR=$LOG_DEST_DIR
	$VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/gnuplot_install.sh $TAR_DIR $OUT_DIR $LOG_DIR
	check_status "installing gnuplot"
	GNUPLOT_ROOT_DIR=$OUT_DIR
}

#==============================================================================================================================================
validate_dependencies(){
	#validate mono is reachable from CI snapshot view
	if [[ "`uname -p`" == *64* ]];then
		#check for 64bit
		test -f $VIEW_ROOT/SYSTEM_BIN_3/mono_linux_64bit/mono-2.10.2/bin/mono || check_status "validating mono is reachable from CI view"
		PATH=$VIEW_ROOT/SYSTEM_BIN_3/mono_linux_64bit/mono-2.10.2/bin:$PATH
	else
		#check for 32bit
		test -f $VIEW_ROOT/SYSTEM_BIN/mono/mono_2.10.2/bin/mono || check_status "validating mono is reachable from CI view"
		PATH=$VIEW_ROOT/SYSTEM_BIN/mono/mono_2.10.2/bin:$PATH
	fi
	echo -e "\n\n"
	
	#validate java
	/usr/bin/java -version
	echo -e "\n\n"
	
	#validate python is installed
	python -V || check_status "validate python is installed"
	echo -e "\n\n"
}

#===================================================================================================================================
ATA_prepare_capture(){
	echo -e "\n\nPreparing ATA...\n\n"
	#busxpert (ATA analyzer software) looks for a dir ~/SerialTek which contains the Trigger libs
	#test -d ~/SerialTek && rm -rf ~/SerialTek
	#mkdir ~/SerialTek
	#cp -r $VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/busxpert_3.0.833.i386/busxpert-3.0.833/usr/share/busxpert-3.0.833/SasHeaderSchemas/ ~/SerialTek
	#cp -r ~/ATA/busxpert-4.0.860/usr/share/busxpert-4.0.860/SasHeaderSchemas/ ~/SerialTek
	#we want to activate and stop ATA capture to clean old commands to it
	#this is because sometimes in the second ATA is activated, it closes imidately like it got the command to stop
	test -d $LOG_DEST_DIR/spam && rm -rf $LOG_DEST_DIR/spam
	mkdir $LOG_DEST_DIR/spam
	
	ATA_start_capture $LOG_DEST_DIR/spam || check_status "ATA prepare capture, start capture (make sure ATA-Analyzer is pluged and on)"
	sleep 5
	
	#stop capture and delete ATA output logs
	ATA_stop_capture "/dev/null" || check_status "ATA prepare capture, stop capture"
	
	rm -rf $LOG_DEST_DIR/spam
	echo -e "\nATA analyzer is ready for work.\n"
}

#===================================================================================================================================
ATA_start_capture(){
	echo "Calling ATA software..."

	#export the java lib of ATA software
	export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:~/ATA/busxpert-4.0.860/usr/lib/ 

	#call the ATA analyzer and start capture
	fifoname=/tmp/ATAfifo.$$
	mkfifo "$fifoname"

	cd ~/ATA
	./ATA.sh	cli > "$fifoname" &
	cd -
	tee $LOG_DEST_DIR/ATA-control.log < "$fifoname" &

	sleep 2
	#get the pid of the capturing process (no need to kill tee because if java stops it stops too)
	#ATA_PID=`cat last_pid`
	#rm last_pid

	#hide debug to avoid the presenting the loops (annoying)
	set +x
	#set timeout to find the ATA analyzer
	FOUND=0
	TIMEOUT=30
	i=1
	while (($i <= $TIMEOUT))
	do
		sleep 1
		grep "Starting capture" $LOG_DEST_DIR/ATA-control.log > /dev/null && FOUND=1 && break
		grep "Analyzer(s) not found" $LOG_DEST_DIR/ATA-control.log > /dev/null  && break
		i=$(( i+1 ))
	done

	echo "ATA PID:$ATA_PID"
	set -x
	test $FOUND -eq 1 || return 1
}

#==============================================================================================================================================
ATA_stop_capture(){
	echo "stopping ATA capture..."
	DEST_DIR=$1
	#./labrat_cmd.sh $STB_IP /UPC_GW_Performance/ATA_stop_capture.lrs $LOG_DEST_DIR $VIEW_ROOT
	#python /users/mibenami/ATA/telnet.py 10.43.48.216 "hdparm -I /dev/sda;hdparm -t /dev/sda"
	python ./telnet.py $STB_IP "sleep 3; hdparm -I /dev/sda; hdparm -t /dev/sda" cs > /dev/null || check_status "stopping ATA capture..."

	#watch the file ATA-control.log to be sure that a log has been captured, saved and exported (this is the order)
	i=1
	TIMEOUT_FOR_EXPORT=6000 #seconds
	EXPORT=0
	set +x
	while (($i <= $TIMEOUT_FOR_EXPORT))
	do
		sleep 1
		#if you use -x option for csv file then you should look for "Exporting..." and not just "Saving..." (which happens for -s option)
		grep "exporting: 100% (Exporting...)" $LOG_DEST_DIR/ATA-control.log > /dev/null && EXPORT=1 && break
		i=$(( i+1 ))
	done

	set -x
	test $EXPORT -eq 1 || return 1

	#inside /script dir there are supposed to be 2 files from the capture
	if [[ $1 == /dev/null ]];then
		rm -f ./ATA.ccsas
		rm -f ./ATA.csv
	else
		mv ./ATA.ccsas $DEST_DIR
		mv ./ATA.csv $DEST_DIR
	fi
	#in case everything with ATA went good, there is no further need for ATA-control.log
	#if things went wrong, this file will be documented with all other logs
	rm $LOG_DEST_DIR/ATA-control.log
}

#==============================================================================================================================================
preparation(){
	######## NCQ ########
#	if [ "$NCQ" == "enable" ];then
#		echo -e "\n\nEnabling NCQ...\n\n"
#		./labrat_cmd.sh $STB_IP /UPC_GW_Performance/NCQ_Enable.lrs $LOG_DEST_DIR $VIEW_ROOT || check_status "changing ncq"
#	elif [ "$NCQ" == "disable" ];then
#		echo -e "\n\nDisabling NCQ...\n\n"
#		./labrat_cmd.sh $STB_IP /UPC_GW_Performance/NCQ_Disable.lrs $LOG_DEST_DIR $VIEW_ROOT || check_status "changing ncq"
#	else
#		echo "Undefined parameter for NCQ: $NCQ"
#		check_status terminate
#	fi
#	sleep 2

	######## Flushrate ########
#	if [ "$FLUSHRATE" == "0" ];then
#		echo -e "\n\nSetting XTVFS Flushrate to 0...\n\n"
#		./labrat_cmd.sh $STB_IP /UPC_GW_Performance/XTVFS_FLUSHRATE_setTo_0.lrs $LOG_DEST_DIR $VIEW_ROOT || check_status "changing flushrate"
#	elif [ "$FLUSHRATE" == "5" ];then
#		echo -e "\n\nSetting XTVFS Flushrate to 5...\n\n"
#		./labrat_cmd.sh $STB_IP /UPC_GW_Performance/XTVFS_FLUSHRATE_setTo_5.lrs $LOG_DEST_DIR $VIEW_ROOT || check_status "changing flushrate"
#	else
#		echo "Undefined parameter for FLUSHRATE: $FLUSHRATE"
#		check_status terminate
#	fi
#	sleep 2

	######## FRAGMENTATION ########
	if [ "$FRAGMENTATION" == "yes" ];then
		echo -e "\n\nFragmenting STB disk...\n\n"
		./labrat_cmd.sh $STB_IP /UPC_GW_Performance/fragmentation.lrs $LOG_DEST_DIR $VIEW_ROOT && sleep 5 || check_status "fragmentation"
	elif [ "$FRAGMENTATION" == "no" ];then
		echo -e "\n\n--- NO FRAGMENTATION!! ---\n\n"
	else
		echo "Undefined parameter for FRAGMENTATION: $FRAGMENTATION"
		check_status terminate
	fi

	sleep 30
	######## preparation LRS(es) ########
	if [ "$PREPARATION_LRS" != "0" ];then
		echo -e "\n\nExecuting preparation test:($PREPARATION_LRS)\n\n"
		./labrat_cmd.sh $STB_IP $PREPARATION_LRS $LOG_DEST_DIR $VIEW_ROOT || check_status "preparation test"
		sleep 5
	fi
}

#==============================================================================================================================================
run_gwp_test(){
	#run test for $ITERATIONS times
	n=1
	while (($n <= $ITERATIONS))
	do
		echo -e "\n\nCalling test for the $n time...\n\n"
		CURRENT_LOG_DIR=$LOG_DEST_DIR/"iteration_"$n
		mkdir $CURRENT_LOG_DIR 
		
		#start ATA capture
		#echo -e "\n\nStart Capture manually and press any key...\n\n"
		#read
		ATA_start_capture $CURRENT_LOG_DIR || check_status "ATA-Analyzer start at iter_$n"

		#start cpu_mon capture
		(tail -n 0 -f $MOUNT_POINT/scripts/stb_complete_log.txt > $CURRENT_LOG_DIR/CPU_MON_log.txt &) || check_status "tail on stb_complete.log for CPU_MON"
		echo $! >> pid_file
		
		#start test
		./labrat_cmd.sh $STB_IP $GWP_TEST $CURRENT_LOG_DIR $VIEW_ROOT || check_status "labrat in GWP test"

		#stop cpu_mon capturing
		kill $TAIL_TEST_PID || kill -9 $TAIL_TEST_PID
		TAIL_TEST_PID=""

		#stop ATA capture
		ATA_stop_capture $CURRENT_LOG_DIR || check_status "ATA-Analyzer stop at iter_$n"
		#echo -e "\n\nCheck the ATS was stopped Capture. copy the files and press any key...\n\n"
		#read

		#delete LabRat_Report.xml (created every labrat test, unnecessary duplication)
		rm -f $CURRENT_LOG_DIR/LabRat_Report.xml

		n=$(( n+1 ))	#increment $n
		sleep 5
	done
}

#==============================================================================================================================================
parse_cpu_mon_logs(){
	SCRIPTS_DIR=`pwd`
	cd $LOG_DEST_DIR
	cp $VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/scripts/split_log_by_strings.py $SCRIPTS_DIR
	python $SCRIPTS_DIR/split_log_by_strings.py $MOUNT_POINT/stb_complete_log.txt || check_status "split log to mini logs"
	cd -
	for i in `ls $LOG_DEST_DIR | grep iteration` #list only directories named with iteration
	do 
		if [ -f $LOG_DEST_DIR/$i/CPU_MON_log.txt ];then
			python parse_CPUMON.py $LOG_DEST_DIR/$i/CPU_MON_log.txt
			#cpu_mon parser works in 'scripts' dir so move the output to $LOG_DEST_DIR/$i
			mv *.csv $LOG_DEST_DIR/$i
		else
			echo -e "\n\n\n##### couldn't find CPU_MON_log.txt file in $LOG_DEST_DIR/$i !!!!!#####\n\n\n"
		fi
	done
}

#==============================================================================================================================================
parse_ATA_logs(){
	SCRIPTS_DIR=`pwd`
	#cd ./ata_log_parser
	for i in `ls $LOG_DEST_DIR | grep iteration`
	do 
		if [ -f $LOG_DEST_DIR/$i/ATA.csv ];then
			#first parse the file to several files.
			mono $SCRIPTS_DIR/ata_log_parser/ATAparser.exe $LOG_DEST_DIR/$i/ATA.csv
			#for graphs we need the ATA.post.csv and ATA.post.idle.csv files
			#	gnuplot doesn't recognize csv files so we convert them
			$SCRIPTS_DIR/csv2gnuplot.sh -i $LOG_DEST_DIR/$i/ATA.post.csv -o $LOG_DEST_DIR/$i/ATA.post.txt
			$SCRIPTS_DIR/csv2gnuplot.sh -i $LOG_DEST_DIR/$i/ATA.post.idle.csv -o $LOG_DEST_DIR/$i/ATA.post.idle.txt
			#convert ATA.post.idle.txt to ATA.post.usage.txt because we want to analyze usage and not idleness
			python $SCRIPTS_DIR/idle2usage.py -i $LOG_DEST_DIR/$i/ATA.post.idle.txt -o $LOG_DEST_DIR/$i/ATA.post.usage.txt
			#this one creates a file with two columns. 1st is seconds and the 2nd is cpu-usage, both in gnuplot desired style
			python $SCRIPTS_DIR/cpumon2gnuplot.py $LOG_DEST_DIR/$i/CPUMON.csv $LOG_DEST_DIR/$i/ATA.post.usage.txt

			#create graphs (gnuplot can be in other place but the files ATA.post.txt and ATA.post.idle.txt 
			#	need to be near create_graph_script.txt
			cp $SCRIPTS_DIR/create_graph_script.txt $LOG_DEST_DIR/$i
			cp $SCRIPTS_DIR/cpumon4gnuplot.txt $LOG_DEST_DIR/$i
			cd $LOG_DEST_DIR/$i
			chmod 777 ./create_graph_script.txt
			chmod 777 ./cpumon4gnuplot.txt
			$SCRIPTS_DIR/gnuplot_png ./create_graph_script.txt

			#parser works in 'scripts/ATAparser' dir so move the output to $LOG_DEST_DIR/$i
			#mv ./*.csv $LOG_DEST_DIR/$i
			#txt files appear in CI under "output" tab rather than "Main" tab
			#mv ./ATA.log ./ATA_log.txt
			#move all results to output directory
			#mv ./*.log $LOG_DEST_DIR/$i
			#mv ./*.txt $LOG_DEST_DIR/$i
			#mv ./*.png $LOG_DEST_DIR/$i
			#mv ./*.ccsas $LOG_DEST_DIR/$i
		else
			echo -e "\n\n\n##### couldn't find ATA.csv file in $LOG_DEST_DIR/$i !!!!!#####\n\n\n"
		fi
	done
	cd $SCRIPTS_DIR
}
#==============================================================================================================================================
#															 MAIN 
#==============================================================================================================================================
set -x

BTCS_FILE="linux-17.5.12.btcs"
validate_dependencies

#compile_ATA_parser

#compile_gnuplot

#kill every labrat client trying to reach to current stb
sh -x ./kill_labrat_per_ip.sh $STB_IP

#kill every busxpert client trying to reach the same analyzer
sh -x ./kill_busxpert_clients.sh 11510487

#create stb_complete_log.txt for anything comeing from the STB
echo "format:$FORMAT, frag:$FRAG, reboot:$REBOOT, ncq:$NCQ, flushrate:$FLUSHRATE" | tee $MOUNT_POINT/stb_complete_log.txt
#==============================================================================================================================================
# - 1 - # RUNNING unified_startup.sh through start.sh 

#mount NFS (not on CI) need to update every new build
if [[ "$MOUNT" == "true" ]];then
	echo "mounting NFS"
	python telnet.py $STB_IP "mkdir /host; mount -t nfs -o nolock,rw 10.63.7.58:/ms/stb_storage/7401_fs/build/rbrook/<your mount NFS build name>/debug/UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/ /host;/host/boot/copy_stb.sh" |tee -a $LOG_DEST_DIR/stb_complete_log.txt
	check_status mount NFS
	echo "NFS is mounted."
fi

#running start.sh on STB with/without FORMAT flag
if [ "$FORMAT" == "yes" ];then
	FORMAT="FORMAT"
	echo "Calling start.sh with FORMAT flag..."
else 
	FORMAT=""
	echo "Calling start.sh without FORMAT..."
fi


#start and stop ATAA
ATA_prepare_capture

###############
###########3###
#exit
python ./telnet.py $STB_IP "nohup /host/scripts/start.sh $FORMAT &> /host/scripts/stb_complete_log.txt &" || check_status "telnet.py start.sh $FORMAT, make sure the STB is already mounted!"

#tail and follow the log in the mount point to the output dir where CI documents everything
#echo "tail -n 100 -f $MOUNT_POINT/scripts/stb_complete.log >> $LOG_DEST_DIR/stb_complete_log.txt &"
#tail -n 100 -f $MOUNT_POINT/scripts/stb_complete.log >> $LOG_DEST_DIR/stb_complete_log.txt &
#check_status
#TAIL_MOUNT_PID=$! #pid of tail
sleep 60

# - 2 - #==================================================  preparation and setup  ==========================================================
preparation

# - 3 - #==================================================  run test  =======================================================================
run_gwp_test

# - 4 - #==================================================  Cleaning up things  ==============================================================
clean

#parse MS warnings from log
grep MS_WATCHDOG $MOUNT_POINT/stb_complete_log.txt > $LOG_DEST_DIR/MS_results.txt
grep "Overflow detected data has been discarded" $MOUNT_POINT/stb_complete_log.txt >> $LOG_DEST_DIR/MS_results.txt
grep "Got decoder event" $MOUNT_POINT/stb_complete_log.txt >> $LOG_DEST_DIR/MS_results.txt
grep "Missing I-frame in trick modes" $MOUNT_POINT/stb_complete_log.txt >> $LOG_DEST_DIR/MS_results.txt
grep "I-frame display is delayed by" $MOUNT_POINT/stb_complete_log.txt >> $LOG_DEST_DIR/MS_results.txt
grep "MS_PROCFS" $MOUNT_POINT/stb_complete_log.txt >> $LOG_DEST_DIR/MS_results.txt
cp $MOUNT_POINT/stb_complete_log.txt $LOG_DEST_DIR

# - 5 - #===================================================  parse logs and create graphs  ==================================================
echo -e "\n\nParsing:\n\n"
#parse CPU_MON_log.txt logs
parse_cpu_mon_logs

#parse ATA.csv logs
parse_ATA_logs

#==============================================================================================================================================
echo -e "\n\n########### test ended ############\n\n"
