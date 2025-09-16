#!/bin/sh
export PS4='+ $(date +"%s.%N") '
echo "File info:"
stat ${PWD}/${BASH_SOURCE[0]}
set -x

#===========================================  CI interface  ===========================================================================
NumOfArgs=5
if [[ $# -ne $NumOfArgs ]];then
	set +x
	echo ""
	echo "Error: Invalid Argument Count ($# instead of $NumOfArgs):"
	for i in `seq 1 $#`;do
		echo -n "$i)"
		cut -d' ' -f$i <<< $@
	done
	echo "Usage: `basename $0` <STB_IP> <LOG_DEST_DIR> <VIEW_ROOT> <MOUNT_POINT> <INI_FILE>"
	echo ""
	exit 1
fi

STB_IP=$1
LOG_DEST_DIR=$2
VIEW_ROOT=$3
MOUNT_POINT=$4
INI_FILE=$5
WORKER_IP=`ip route get $STB_IP | grep src | awk '{print $NF}'`

# ${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
MOUNT_TO_BUILDROOT="../../"
# Edit INI_FILE to be a full path to the build root. This will work with either a relative or an absolute path
INI_FILE=`echo ${INI_FILE} | sed "s#^.*CMS_INTEGRATION/msa/build/integration/msl/CI/#${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/#"`
echo "INI_FILE is ${INI_FILE}"

test -d $LOG_DEST_DIR || mkdir $LOG_DEST_DIR
#CI kills current proccess if it fails to complete during the scheduled timeout
	#it kills the first row of the file so every other pid should be added to the same row
#echo -n "$$" > $LOG_DEST_DIR/pid.txt

#===========================================  functions  ===========================================================================
# Taken from DMS's make_scenario.sh except one fix in the row before _value=...
get_value()
{
    _ini_file=$1
    _section="$2"
    _keyword="$3"
    _value_name="$4"
    # The 7401 version of sed doesn't support \t and \r so use tr instead
    _line=`tr -d '\r' < $_ini_file |
           tr -d '\t' |
           sed -e 's/^[ ][ ]*//
                   s/[ ][ ]*$//' |
           awk '/^#/ {next}
                /\[.*\]/ {section=$1}
                (section != "['$_section']") {next}
                {printf("%s\n",$0)}' |
           grep "^$_keyword="`
    _value=`echo $_line | sed "s/${_keyword}[ ]*=[ ]*//"`

    eval "$_value_name=\"$_value\""
}
check_status() { 
	if [[ $? != 0 || $1 == terminate ]];then
		#pkill -TERM -P $NETCAT_PID
		echo "Terminating..."
		kill $$ #exit here will only return from inside the function
	fi
}

#NC create_diag_log(){
	#NC #scan for an available port to listen to
	#NC #set +x
	#NC MAX_PORT=65535
	#NC for PORT in `seq 2000 $MAX_PORT`;do
		#NC #check if port is already in use
		#NC used=0
		#NC for i in `netstat -lun | grep "udp" | grep -v "::" | awk '{print $4}' | cut -d":" -f2 | sort -n| uniq`;do 
			#NC test $PORT -eq $i && used=1 && break
		#NC done
		#NC test $used -eq 0 && break
	#NC done
	#NC test $PORT -ne $MAX_PORT || check_status "couldn't find an available port"
	#NC set -x
	
	#NC #place a netcat listener on the available port. the perl is for timeout
	#NC sleep 1
	#NC #$1 is the file name and we get it as an argument to this function
	#NC nohup sh -c "/usr/bin/nc -l -v -v -u $PORT | tee $LOG_DEST_DIR/stb_diag_log-$STB_IP.txt > /dev/null"  &
	#NC test $? -eq 0 && echo "Listening to port $PORT..."
	#NC NETCAT_PID=$!
	#NC #add netcat pid to pid.txt so at the end of the test post_run.sh will kill it
	#NC echo $NETCAT_PID > $LOG_DEST_DIR/netcat_pid.txt
	#NC if [ -f pid.txt ];then
		#NC echo "`cat $LOG_DEST_DIR/pid.txt` $NETCAT_PID" > $LOG_DEST_DIR/pid.txt
	#NC else
		#NC echo $NETCAT_PID > $LOG_DEST_DIR/pid.txt
	#NC fi
	
	#NC echo `ps x` > ps_-x.log #debug
	
	#NC #check if there is already a diagctl.cfg file in config.override
	#NC #if so, back-up it and later on get it back there, we want to be invisible
	#NC if [ -f $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg ];then
		#NC mv $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg.bak
	#NC fi
	
	#NC ## --- config diag to the same port:
	#NC cat > $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg << EOF
#NC *.*
#NC {
        #NC socket
    #NC {
        #NC protocol = udp;
        #NC host = $WORKER_IP;
        #NC port = $PORT;
    #NC };


#NC }

#NC EOF
#NC }

#==============================================================================================================================================
compile_ATA_parser(){
	# automation/scripts/XTVFS_ATA_LOG_PARSER is copied from vobs/UTILS_ETC/XTVFS_ATA_LOG_PARSER
	cd $BUILD_SCRIPTS/XTVFS_ATA_LOG_PARSER && ./compile.sh || check_status "ATAparser couldn't compile!!"
	test -f ATAparser.exe || check_status "ATAparser couldn't compile!!"
	cd -
}

#==============================================================================================================================================
compile_gnuplot(){
	#currently not active because we use a binary file from the view
	return
	# TODO: update from $VIEW_ROOT to $BUILD_ROOT
	TAR_DIR="$VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation"
	OUT_DIR=/tmp/gnuplot
	LOG_DIR=$LOG_DEST_DIR
	if [ "$CLEAN_UP" == "yes" ];then
		test -d $OUT_DIR && rm -rf $OUT_DIR
		$VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/gnuplot_install.sh $TAR_DIR $OUT_DIR $LOG_DIR
		check_status "installing gnuplot"
	fi
	GNUPLOT_ROOT_DIR=$OUT_DIR
}

#==============================================================================================================================================
configure_ncq_flushrate_frag(){
	######## NCQ ########
	if [ "$NCQ" == "enable" ];then
		echo -e "\n\nEnabling NCQ...\n\n"
		./labrat_cmd.sh $STB_IP /UPC_GW_Performance/NCQ_Enable.lrs $LOG_DEST_DIR ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/ || check_status "changing ncq"
	elif [ "$NCQ" == "disable" ];then
		echo -e "\n\nDisabling NCQ...\n\n"
		./labrat_cmd.sh $STB_IP /UPC_GW_Performance/NCQ_Disable.lrs $LOG_DEST_DIR ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/ || check_status "changing ncq"
	elif [ "$NCQ" == "None" ];then
		echo -e "\n\nIgnoring NCQ!\n\n"
	else
		echo "Undefined parameter for NCQ: $NCQ"
		check_status terminate
	fi
	sleep 2

	######## Flushrate ########
	if [ "$FLUSHRATE" == "0" ];then
		echo -e "\n\nSetting XTVFS Flushrate to 0...\n\n"
		./labrat_cmd.sh $STB_IP /UPC_GW_Performance/XTVFS_FLUSHRATE_setTo_0.lrs $LOG_DEST_DIR ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/ || check_status "changing flushrate"
	elif [ "$FLUSHRATE" == "5" ];then
		echo -e "\n\nSetting XTVFS Flushrate to 5...\n\n"
		./labrat_cmd.sh $STB_IP /UPC_GW_Performance/XTVFS_FLUSHRATE_setTo_5.lrs $LOG_DEST_DIR ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/ || check_status "changing flushrate"
	elif [ "$FLUSHRATE" == "None" ];then
		echo -e "\n\nIgnoring FLUSHRATE!\n\n"
	else
		echo "Undefined parameter for FLUSHRATE: $FLUSHRATE"
		check_status terminate
	fi
	sleep 2

	######## FRAGMENTATION ########
	if [ "$FRAGMENTATION" == "yes" ];then
		echo -e "\n\nFragmenting STB disk...\n\n"
		./labrat_cmd.sh $STB_IP /UPC_GW_Performance/fragmentation.lrs $LOG_DEST_DIR ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/ && sleep 5 || check_status "fragmentation"
	elif [ "$FRAGMENTATION" == "no" ];then
		echo -e "\n\n--- NO FRAGMENTATION!! ---\n\n"
	else
		echo "Undefined parameter for FRAGMENTATION: $FRAGMENTATION"
		check_status terminate
	fi
}
#===================================================================================================================================
ATA_prepare_capture(){
	# TODO: add 64 bit mono to build_root, update this function
	#make sure mono is reachable from the view
	if [[ "`uname -p`" == *64* ]];then
		#check for 64bit
		test -f $VIEW_ROOT/SYSTEM_BIN_3/mono_linux_64bit/mono-2.10.2/bin/mono || check_status "validating mono is reachable from CI view"
		PATH=$VIEW_ROOT/SYSTEM_BIN_3/mono_linux_64bit/mono-2.10.2/bin:$PATH
	else
		#check for 32bit
		test -f $VIEW_ROOT/SYSTEM_BIN/mono/mono_2.10.2/bin/mono || check_status "validating mono is reachable from CI view"
		PATH=$VIEW_ROOT/SYSTEM_BIN/mono/mono_2.10.2/bin:$PATH
	fi
	
	echo -e "\n\nPreparing ATA...\n\n"
	#busxpert (ATA analyzer software) looks for a dir ~/SerialTek which contains the Trigger libs
	if [ "$CLEAN_UP" == "yes" ];then
		test -d ~/SerialTek && rm -rf ~/SerialTek
	fi
	test ! -d ~/SerialTek && mkdir ~/SerialTek && cp -r $VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/busxpert_3.0.833.i386/busxpert-3.0.833/usr/share/busxpert-3.0.833/SasHeaderSchemas/ ~/SerialTek
	
	#we want to activate and stop ATA capture to clean old commands to it
	#this is because sometimes in the second ATA is activated, it closes immediately like it got the command to stop
	test -d $LOG_DEST_DIR/spam && rm -rf $LOG_DEST_DIR/spam
	mkdir $LOG_DEST_DIR/spam
	
	ATA_start_capture || check_status "ATA prepare capture, start capture (make sure ATA-Analyzer is pluged and on)"
	sleep 10
	
	#stop capture and delete ATA output logs
	ATA_stop_capture "/dev/null" || check_status "ATA prepare capture, stop capture"
	
	rm -rf $LOG_DEST_DIR/spam
	echo -e "\nATA analyzer is ready for work.\n"
}

#===================================================================================================================================
ATA_start_capture(){
	echo "Calling ATA software..."

	#export the java lib of ATA software
	export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/busxpert_3.0.833.i386/busxpert-3.0.833/usr/lib/ 

	#call the ATA analyzer and start capture
	#(/usr/bin/java -jar $VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/busxpert_3.0.833.i386/busxpert-3.0.833/usr/share/java/busxpert-3.0.833/Maguro.jar -a 11510487 -g -cs ./ATA-cli-trig-ident.btcs -s ATA.ccsas -x ATA.csv & ;echo $! > last_pid) | tee  $LOG_DEST_DIR/ATA-control.log &

	sleep 2
	#get the pid of the capturing process (no need to kill tee because if java stops it stops too)
	ATA_PID=`cat last_pid`
	rm last_pid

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
	python ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/scripts/telnet.py $STB_IP "hdparm -I /dev/sda;hdparm -t /dev/sda" > /dev/null || check_status "stopping ATA capture..."

	#watch the file ATA-control.log to be sure that a log has been captured, saved and exported (this is the order)
	i=1
	TIMEOUT_FOR_EXPORT=1800 #seconds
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
	#in case everything with ATA is good, there is no further need for ATA-control.log
	#if things went wrong, this file will be documented with all other logs
	rm $LOG_DEST_DIR/ATA-control.log
}

#===========================================   main  ========================================================
VIEW_SCRIPTS=${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/scripts
BUILD_SCRIPTS=`pwd`/../scripts

#kill every labrat client trying to reach to current stb
if [ -f $VIEW_SCRIPTS/kill_labrat_per_ip.sh ];then
	sh -x $VIEW_SCRIPTS/kill_labrat_per_ip.sh $STB_IP $$
else
	echo "Warning!!! Couldn't find $VIEW_SCRIPTS/kill_labrat_per_ip.sh!!!"
	echo "Warning!!! Running withtout killing potenial labrat clients first!!!"
fi

#load ata_analyzer value from INI_FILE and assign it to ATA
get_value $INI_FILE MSL_TEST ata_analyzer ATA
test -z $ATA && echo "Not using ATA Analyzer!" || echo "\$ATA=$ATA"
if [ ! -z $ATA ];then
	#compile_ATA_parser		#parses the raw output from the ATA
	#compile_gnuplot		#not active, currently use a bin file from view
	# kill every busxpert client trying to reach the same analyzer
	#sh -x $VIEW_SCRIPTS/kill_busxpert_clients.sh 11510487
	#export mono path, start capture and stop immediately. 
		#sometimes at the first time it closes unexpectedly
	#ATA_prepare_capture
	#configure_ncq_flushrate_frag
	echo
fi

#direct diag log to a netcat listener on the worker
#NC create_diag_log

# Prepare for CDI Tracker files
chmod 777 $MOUNT_POINT

set +x
