#!/bin/sh
set -x
#===========================================  CI interface  ===========================================================================
NumOfArgs=5
if [[ $# -ne $NumOfArgs &&  $# -ne $((NumOfArgs-1)) ]];then
	echo ""
	echo "Error: Invalid Argument Count ($# instead of $NumOfArgs): $@"
	echo "Usage: `basename $0` <STB_IP> <LOG_DEST_DIR> <MOUNT_POINT> <VIEW_ROOT> [WORKER_IP]"
	echo ""
	exit 1
fi

STB_IP=$1
LOG_DEST_DIR=$2
MOUNT_POINT=$3
VIEW_ROOT=$4

if [[ $# -eq $NumOfArgs  ]];then
	WORKER_IP=$5
	if [ $WORKER_IP != `ip route get $STB_IP | grep src | awk '{print $NF}'` ];then echo "*****WORKER_IP Warning*****";fi
else
	WORKER_IP=`ip route get $STB_IP | grep src | awk '{print $NF}'`
fi

test -d $LOG_DEST_DIR || mkdir $LOG_DEST_DIR
#CI kills current proccess if it fails to complete during the scheduled timeout
#it kills the first row of the file so every other pid should be added to the same row
echo -n "$$" > $LOG_DEST_DIR/pid.txt

#===========================================  functions  ===========================================================================
check_status() { 
	if [[ $? != 0 || $1 == terminate ]];then
		pkill -TERM -P $NETCAT_PID
		#doc stdout log
		if [ -f $MOUNT_POINT/scripts/$STDOUT_LOG ];then
			mv -f $MOUNT_POINT/scripts/$STDOUT_LOG $LOG_DEST_DIR/
		fi
		#place original diagctl.cfg file back
		if [ -f $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg.bak ];then
			mv $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg.bak $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg
		fi
		echo "Terminating..."
		kill $$ #exit here will only return from inside the function
	fi
}

create_diag_log(){
	#scan for an available port to listen to
	#set +x
	MAX_PORT=65535
	for PORT in `seq 2000 $MAX_PORT`;do
		#check if port is already in use
		used=0
		for i in `netstat -lun | grep "udp" | grep -v "::" | awk '{print $4}' | cut -d":" -f2 | sort -n| uniq`;do 
			test $PORT -eq $i && used=1 && break
		done
		test $used -eq 0 && break
	done
	test $PORT -ne $MAX_PORT || check_status "couldn't find an available port"
	set -x
	
	#place a netcat listener on the available port. the perl is for timeout
	perl -e 'alarm shift @ARGV; exec @ARGV' 7200 "sh -c \"/usr/bin/nc -l -v -v -u $PORT | tee $1 > /dev/null\" " &
	sleep 1
	NETCAT_PID=$!
	echo `ps x` > ps_-x.log #debug
	
	echo -n " $NETCAT_PID" >> $LOG_DEST_DIR/pid.txt #add pid to the same row(CI kills first row)
	echo "Listening to port $PORT..."


	#check if there is already a diagctl.cfg file in config.override
	#if so, back-up it and later on get it back there, we want to be invisible
	if [ -f $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg ];then
		mv $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg.bak
	fi
	
	## --- config diag to the same port:
	cat > $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg << EOF
*.*
{
        socket
    {
        protocol = udp;
        host = $WORKER_IP;
        port = $PORT;
    };


}

EOF
	#cp -f $SCRIPTS_DIR/MSL_CI_diagctl.cfg ./diagctl.cfg
	#perl -p -i -e "s/host = XX.XX.XX.XX/host = $WORKER_IP/g" ./diagctl.cfg
	#perl -p -i -e "s/port = 0000/port = $PORT/g" ./diagctl.cfg
	#move the right diagctl to override dir
	#mv -f ./diagctl.cfg $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg || check_status "copy diag to NFS mount point"
}

#===========================================   Test  ========================================================
SCRIPTS_DIR=$VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/scripts

#kill every labrat client trying to reach to current stb
sh -x $SCRIPTS_DIR/kill_labrat_per_ip.sh $STB_IP

STDOUT_LOG="stb_log_STDOUT.txt"
DIAG_LOG="stb_log_DIAG.txt"

#direct diag to a netcat listener
create_diag_log $LOG_DEST_DIR/$DIAG_LOG

#make sure the stb is mounted
#I don't use cs option because CI boxes make troubles and I can't rely on it
$SCRIPTS_DIR/telnet.py $STB_IP "ls /host/scripts/" |grep "start.sh" >/dev/null || check_status "check stb is mounted"

#Run start.sh and direct the STDOUT log to the mount point
#don't check status because anyway it's the status of the nohup-background command
# if something wrong happens, we would see that in the log and the labrat test will fail anyway
python telnet.py $STB_IP "nohup /host/scripts/start.sh $FORMAT $cpu_mon &> host/scripts/$STDOUT_LOG &"

#give the processes some time to come up
sleep 45

#test by labrat call
sh $SCRIPTS_DIR/labrat_cmd.sh $STB_IP $LRS $LOG_DEST_DIR $VIEW_ROOT
#remove the duplicated report
rm $LOG_DEST_DIR/LabRat_Report.xml
rm $LOG_DEST_DIR/Labrat-Run.xsl

#kill netcat's parent process group 
pkill -TERM -P $NETCAT_PID

#mv the log from nfs mount point dir to CI doc point
mv -f $MOUNT_POINT/scripts/$STDOUT_LOG $LOG_DEST_DIR/

if [ -f $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg.bak ];then
	mv $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg.bak $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg
fi
