#!/bin/sh
usage()
{
	echo "`basename $0` [OPTION] [baseline name]"
	echo "Run Labrat or Python tests from an INI file on a given STB"
	echo ""
	echo "  -p, --target <target_name>     The type of STB being test. For B2B, the GW"
	echo "  -l, --log-dest-dir <dir>       Output directory for the logs. Default"
	echo "                                   is the current directory)."
	echo "  -m, --mount-point <dir>        The mount point (up to Endian/)."
	echo "  -i, --ini <INI file name>      INI file name. Either a full path or "
	echo "                                   just the name of the file. Don't"
	echo "                                   forget to include the .ini suffix."
	echo "      --ci                       This script is being called from CI."
	echo "  -g, --gw-ip <ip address>       IP of the Gateway."
	echo "  -1, --cl1-ip <ip address>      IP of the first client (if present)."
	echo "  -2, --cl2-ip <ip address>      IP of the second client (if present)."
	echo "  -s, --stream-store <ip>        IP of the stream storage server"
	echo "  -h, --help                     Help (you're reading it now...)."
	echo ""
	echo "Exit status is 0 if OK, 1 if arguments are wrong, 2 if anything fails."
	echo ""
	echo "Report bugs to <mmiller@nds.com>"
}

TEMP=`getopt -o p:l:m:i:g:1:2:s:h --long target:,log-dest-dir:,mount-point:,ini:,gw-ip:,cl1-ip:,cl2-ip:,stream-store:,ci,help -n "\`basename $0\`" -- "$@"`

if [ $? != 0 ]
then
	usage
	exit 1
fi

eval set -- "$TEMP"

# Default is to store the logs in the current directory
LOG_DEST_DIR="."
TARGET=""
MOUNT_POINT=""
INI_FILE=""
GW_IP=""
CL1_IP=""
CL2_IP=""
STREAM_STORE=""
CI=false

while true; do
	case "$1" in
		-p | --target) TARGET="$2"; shift 2
			;;
		-l | --log-dest-dir) LOG_DEST_DIR="$2"; shift 2
			;;
		-m | --mount-point) MOUNT_POINT="$2"; shift 2
			;;
		-i | --ini) INI_FILE="$2"; shift 2
			;;
		-g | --gw-ip) GW_IP="$2"; shift 2
			;;
		-1 | --cl1-ip) CL1_IP="$2"; shift 2
			;;
		-2 | --cl2-ip) CL2_IP="$2"; shift 2
			;;
		-s | --stream-store) STREAM_STORE="$2"; shift 2
			;;
		--ci) CI=true; shift
			;;
		-h | --help) usage; exit 0
			;;
		-- ) shift; break 
			;;
		* ) break 
			;;
	esac
done

if [[ "x$LOG_DEST_DIR" == "x" ]]
then
	echo "No log destination specified!"
	echo ""
	usage
	exit 1
fi
if [[ "x$MOUNT_POINT" == "x" ]]
then
	echo "No mount point specified!"
	echo ""
	usage
	exit 1
fi
if [[ "x$INI_FILE" == "x" ]]
then
	echo "No INI file specified!"
	echo ""
	usage
	exit 1
fi
if [[ "x$GW_IP" == "x" ]]
then
	echo "No Gateway IP specified!"
	echo ""
	usage
	exit 1
fi

if [[ $CI == true ]]
then
	export PS4='+ $(date +"%s.%N") '
	date
	set -x
	echo "Target is $TARGET"
fi

# ${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
MOUNT_TO_BUILDROOT="../../"
# Edit INI_FILE to be a full path to the build root. This will work with either a relative or an absolute path
INI_FILE=`echo ${INI_FILE} | sed "s#^.*CMS_INTEGRATION/msa/build/integration/msl/CI/#${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/#"`
INI_FILE=`echo ${INI_FILE} | sed "s#^.*CMS_MEDIA_SERVICES/MSM/test/msm/test/CI/MSM_Test_Suite#${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/suites/MSM_CI#"`
if [[ ! -e $INI_FILE ]]
then
	INI_FILE=`find ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/ -name $INI_FILE -follow`
fi
if [[ ! -e $INI_FILE ]]
then
	echo "No INI file found (${INI_FILE})"
	exit 1
fi
echo "INI_FILE is ${INI_FILE}"

test ! -d $LOG_DEST_DIR && mkdir $LOG_DEST_DIR

# This is all commented out, since it doesn't work. 7/11/12
##===========================================  functions  ===========================================================================
##need to change this to be inside the lrs as a part of the test
#configure_ncq_flushrate_frag(){
## TODO: update this function to call labrat directly
######### NCQ ########
#if [ "$NCQ" == "enable" ];then
#echo -e "\n\nEnabling NCQ...\n\n"
#./labrat_cmd.sh $STB_IP /UPC_GW_Performance/NCQ_Enable.lrs $LOG_DEST_DIR ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/ || check_status "changing ncq"
#elif [ "$NCQ" == "disable" ];then
#echo -e "\n\nDisabling NCQ...\n\n"
#./labrat_cmd.sh $STB_IP /UPC_GW_Performance/NCQ_Disable.lrs $LOG_DEST_DIR ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/ || check_status "changing ncq"
#elif [ "$NCQ" == "None" ];then
#echo -e "\n\nIgnoring NCQ!\n\n"
#else
#echo "Undefined parameter for NCQ: $NCQ"
#check_status terminate
#fi
#sleep 2

######### Flushrate ########
#if [ "$FLUSHRATE" == "0" ];then
#echo -e "\n\nSetting XTVFS Flushrate to 0...\n\n"
#./labrat_cmd.sh $STB_IP /UPC_GW_Performance/XTVFS_FLUSHRATE_setTo_0.lrs $LOG_DEST_DIR ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/ || check_status "changing flushrate"
#elif [ "$FLUSHRATE" == "5" ];then
#echo -e "\n\nSetting XTVFS Flushrate to 5...\n\n"
#./labrat_cmd.sh $STB_IP /UPC_GW_Performance/XTVFS_FLUSHRATE_setTo_5.lrs $LOG_DEST_DIR ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/ || check_status "changing flushrate"
#elif [ "$FLUSHRATE" == "None" ];then
#echo -e "\n\nIgnoring FLUSHRATE!\n\n"
#else
#echo "Undefined parameter for FLUSHRATE: $FLUSHRATE"
#check_status terminate
#fi
#sleep 2

######### FRAGMENTATION ########
#if [ "$FRAGMENTATION" == "yes" ];then
#echo -e "\n\nFragmenting STB disk...\n\n"
#./labrat_cmd.sh $STB_IP /UPC_GW_Performance/fragmentation.lrs $LOG_DEST_DIR ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/ && sleep 5 || check_status "fragmentation"
#elif [ "$FRAGMENTATION" == "no" ];then
#echo -e "\n\n--- NO FRAGMENTATION!! ---\n\n"
#else
#echo "Undefined parameter for FRAGMENTATION: $FRAGMENTATION"
#check_status terminate
#fi
#}
##==============================================================================================================================================
#ATA_start_capture(){
#echo "Calling ATA software..."

##export the java lib of ATA software
#export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/busxpert_3.0.833.i386/busxpert-3.0.833/usr/lib/ 

##call the ATA analyzer and start capture
#perl -e 'alarm shift @ARGV; exec @ARGV' $((DURATION*60 +180)) "sh -c \"/usr/bin/java -jar $VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/busxpert_3.0.833.i386/busxpert-3.0.833/usr/share/java/busxpert-3.0.833/Maguro.jar -a 11510487 -g -cs ./ATA-cli-trig-ident.btcs -s ATA.ccsas -x ATA.csv | tee $LOG_DEST_DIR/ATA-control.log\" " &
##(/usr/bin/java -jar $VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/busxpert_3.0.833.i386/busxpert-3.0.833/usr/share/java/busxpert-3.0.833/Maguro.jar -a 11510487 -g -cs ./ATA-cli-trig-ident.btcs -s ATA.ccsas -x ATA.csv & ; echo $! > last_pid) | tee  $LOG_DEST_DIR/ATA-control.log &

#sleep 2
##get the pid of the capturing process (no need to kill tee because if java stops it stops too)
##ATA_PID=`cat last_pid`
#ATA_PID=$!
##rm last_pid

##hide debug to avoid the presenting the loops (annoying)
#set +x
##set timeout to find the ATA analyzer
#FOUND=0
#TIMEOUT=30
#i=1
#while (($i <= $TIMEOUT))
#do
#sleep 1
#grep "Starting capture" $LOG_DEST_DIR/ATA-control.log > /dev/null && FOUND=1 && break
#grep "Analyzer(s) not found" $LOG_DEST_DIR/ATA-control.log > /dev/null  && break
#i=$(( i+1 ))
#done

#echo "ATA PID:$ATA_PID"
#set -x
#test $FOUND -eq 1 || return 1
#}

##==============================================================================================================================================
#ATA_stop_capture(){
#echo "stopping ATA capture..."
#DEST_DIR=$1
##./labrat_cmd.sh $STB_IP /UPC_GW_Performance/ATA_stop_capture.lrs $LOG_DEST_DIR $VIEW_ROOT
#python $VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/automation/scripts/telnet.py $STB_IP "hdparm -I /dev/sda;hdparm -t /dev/sda" > /dev/null || check_status "stopping ATA capture..."

##watch the file ATA-control.log to be sure that a log has been captured, saved and exported (this is the order)
#i=1
#TIMEOUT_FOR_EXPORT=1800 #seconds
#EXPORT=0
#set +x
#while (($i <= $TIMEOUT_FOR_EXPORT))
#do
#sleep 1
##if you use -x option for csv file then you should look for "Exporting..." and not just "Saving..." (which happens for -s option)
#grep "exporting: 100% (Exporting...)" $LOG_DEST_DIR/ATA-control.log > /dev/null && EXPORT=1 && break
#i=$(( i+1 ))
#done

#set -x
#test $EXPORT -eq 1 || return 1

##inside /script dir there are supposed to be 2 files from the capture
#if [[ $1 == /dev/null ]];then
#rm -f ./ATA.ccsas
#rm -f ./ATA.csv
#else
#mv ./ATA.ccsas $DEST_DIR
#mv ./ATA.csv $DEST_DIR
#fi
##in case everything with ATA is good, there is no further need for ATA-control.log
##if things went wrong, this file will be documented with all other logs
#rm $LOG_DEST_DIR/ATA-control.log
#}
#===================================================================================================
# Taken from DMS's make_scenario.sh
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
	/\[.*\]$/ {section=$1}
	(section != "['$_section']") {next}
	{printf("%s\n",$0)}
	' |
	grep "^$_keyword="`
	_value=`echo $_line | sed "s/${_keyword}[ ]*=[ ]*//"`

	eval "$_value_name=\"$_value\""
}

# Similar to get_value, but we can specify a default section as well as a custom section that will override the value in the default section, if present
get_value_default()
{
	__ini_file=$1
	__keyword="$2"
	__value_name="$3"
	shift
	shift
	shift
	for __arg in "$@"
	do
		__reverse_args="$__arg $__reverse_args"
	done
	for __arg in $__reverse_args
	do
		get_value $__ini_file $__arg $__keyword __value
		if [ "x$__value" != "x" ]
		then
			break
		fi
	done
	eval "$__value_name=\"$__value\""
}

cleanup()
{
	if [[ "x$IRON_PYTHON" != "x" ]]
	then
		for IRON_SERVER in ${IRON_PYTHON[@]}
		do
			if [[ -e $LOG_DEST_DIR/$IRON_SERVER.pid ]]
			then
				kill -9 `cat $LOG_DEST_DIR/$IRON_SERVER.pid`
			fi
		done
	fi
}
set_failure()
{
	_reason="$@"
	echo "run_test2 failure: $_reason" >> $LOG_DEST_DIR/FailureReason.txt
}
#===========================================   Test  ========================================================
SCRIPTS_DIR=${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/scripts

cat ci_vars.run
cat ci_vars.txt
if [ -f ci_vars.txt ];then
    . ci_vars.txt
fi

##load ata_analyzer value from INI_FILE and assign it to ATA
#get_value $INI_FILE MSL_TEST ata_analyzer ATA
#test -z $ATA && echo "Not using ATA Analyzer!" || echo "\$ATA=$ATA"

#assign lrs_postfix from $INI_FILE to LRS_POSTFIX
get_value $INI_FILE MSL_TEST lrs_postfix LRS_POSTFIX
echo "LRS_POSTFIX=$LRS_POSTFIX"

TARGETS_INI_PATH=`find ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/ -iname "Targets.ini" -follow`
get_value $TARGETS_INI_PATH "target:${TARGET}" "Fusion-Project" "FUSION_PROJECT"
#assign lrs_postfix from $INI_FILE to LRS_POSTFIX
get_value_default $INI_FILE py_postfix PY_POSTFIX MSL_TEST "Fusion-Project:${FUSION_PROJECT}" "Fusion-Target:${TARGET}"
echo "PY_POSTFIX=$PY_POSTFIX"
get_value $INI_FILE MSL_TEST py_standalone PY_STANDALONE
echo "PY_STANDALONE=$PY_STANDALONE"

#assign lrs_postfix from $INI_FILE to LRS_POSTFIX
get_value $INI_FILE MSL_TEST iron-python IRON_PYTHON
echo "IRON_PYTHON=$IRON_PYTHON"

CONTINUE_ON_FAILURE=0
get_value $INI_FILE MSL_TEST continue-on-failure CONTINUE_ON_FAILURE
echo "CONTINUE_ON_FAILURE=$CONTINUE_ON_FAILURE"

test -z `echo $LRS_POSTFIX|cut -d' ' -f -1` && test -z `echo $PY_POSTFIX|cut -d' ' -f -1` && echo "Error!! Couldn't get lrs or py test postfix to run!" && exit 1
test ! -z `echo $LRS_POSTFIX|cut -d' ' -f -1` && test ! -z `echo $PY_POSTFIX|cut -d' ' -f -1` && echo "Error!! Found both lrs and py test postfix to run!" && exit 1

#if [ ! -z $ATA ];then
#ATA_start_capture 
#fi

if [ ! -z `echo $LRS_POSTFIX|cut -d' ' -f -1` ];then
	#Read the postfix from labrat_cmd_path.txt to obtain the exact location of labrat_cmd.exe (labrat dir)
	#this file is created during the build and located always under the build name dir (near automation)
	if [ -f ../../labrat/bin/linux/labrat_cmd.exe ];then
		LABRAT_DIR=`pwd |xargs dirname |xargs dirname`/labrat/bin/linux
	else
		echo -e "\n\nWarning!!! Couldn't find `pwd |xargs dirname |xargs dirname`/labrat_cmd_path.txt!!!"
		echo "Trying to find labrat_cmd.exe location anyway..."
		LABRAT_DIR=`find ../../ -name labrat_cmd.exe | xargs dirname 2>/dev/null`
		test -z $LABRAT_DIR && echo "Error!! -- couldn't find labrat_cmd.exe --" && exit 1 || echo "Found at $LABRAT_DIR"
	fi

	if [ -f $LABRAT_DIR/labrat_cmd.exe ];then
		#export the dll(s) of labrat
		#if labrat fails to load its dll(s) it might be a compitability problem between 64bit and 32bit processors
		export LD_LIBRARY_PATH=$LABRAT_DIR:$LD_LIBRARY_PATH

		##debug
		#show mono version
		#set +x
		#echo "#=========== mono version ==========#"
		#which mono
		#mono -V
		#echo "#===================================#"
		#set -x

		#evaluate the list of ip addresses for several clients
		IP_idx=0
		IP_LIST=""
		for IP in $GW_IP $CL1_IP $CL2_IP
		do
			IP_LIST="$IP_LIST -ip$IP_idx $IP -ip$((IP_idx+1)) $IP"
			IP_idx=$((IP_idx+2))
		done
		echo "IP_LIST:$IP_LIST"
		#run labrat test but first cd to its dir because it tries to load the dlls from where it runs
		ERR=0
		cd $LABRAT_DIR

		LRS_FULL_PATH=${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/Common/signal_start_of_test_to_CI.lrs
		# Labrat retries are less reliable; we'll put one sleep to match what the CI used to do (180 -> 20, but 120 + 20 ought to be enough)
		sleep 120
		${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/mono-32bit/bin/mono ./labrat_cmd.exe $IP_LIST -p 30000 -r $LOG_DEST_DIR $LRS_FULL_PATH
		test $? -ne 0 &&  ERR=1 && echo fail >> $LOG_DEST_DIR/summary.txt || echo pass >> $LOG_DEST_DIR/summary.txt

		#if B2B configuration, call a special lrs on the client to signal CI about the start of test
		if [ "x$CL1_IP" != "x" ];then
			date
			LRS_FULL_PATH=${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/Common/signal_start_of_test_to_CI-client.lrs
			${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/mono-32bit/bin/mono ./labrat_cmd.exe $IP_LIST -p 30000 -r $LOG_DEST_DIR $LRS_FULL_PATH
			test $? -ne 0 &&  ERR=1 && echo fail >> $LOG_DEST_DIR/summary.txt || echo pass >> $LOG_DEST_DIR/summary.txt
		fi

		date
		for i in $LRS_POSTFIX
		do
			LRS_FULL_PATH=${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/$i
			${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/mono-32bit/bin/mono ./labrat_cmd.exe $IP_LIST -p 30000 -r $LOG_DEST_DIR $LRS_FULL_PATH
			TEST_RESULT=$?
			echo "# $LRS_FULL_PATH" >> $LOG_DEST_DIR/summary.txt
			if [[ $TEST_RESULT -ne 0 ]]; then
				ERR=1
				echo fail >> $LOG_DEST_DIR/summary.txt
				if [[ "$CONTINUE_ON_FAILURE" == "yes" ]]; then
					echo "Test $LRS_FULL_PATH failed; continuing anyway"
				else
					echo "Test $LRS_FULL_PATH failed; exiting"
					break;
				fi
			else 
				echo pass >> $LOG_DEST_DIR/summary.txt
			fi
		done

		#call MSL_SRV_UTIL_PrintString with the string "ABZZ99CD12" to sinal CI about the end of test.
		date
		LRS_FULL_PATH=${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/Common/signal_end_of_test_to_CI.lrs
		${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/mono-32bit/bin/mono ./labrat_cmd.exe $IP_LIST -p 30000 -r $LOG_DEST_DIR $LRS_FULL_PATH
		test $? -ne 0 &&  ERR=1 && echo fail >> $LOG_DEST_DIR/summary.txt || echo pass >> $LOG_DEST_DIR/summary.txt

		#if B2B configuration, call a special lrs on the client to signal CI about the end of test
		if [ "x$CL1_IP" != "x" ];then
			date
			LRS_FULL_PATH=${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/tests/Common/signal_end_of_test_to_CI-client.lrs
			${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/mono-32bit/bin/mono ./labrat_cmd.exe $IP_LIST -p 30000 -r $LOG_DEST_DIR $LRS_FULL_PATH
			test $? -ne 0 &&  ERR=1 && echo fail >> $LOG_DEST_DIR/summary.txt || echo pass >> $LOG_DEST_DIR/summary.txt
		fi

		cd -

		#remove the duplicated reports
		test -f $LOG_DEST_DIR/LabRat_Report.xml && rm $LOG_DEST_DIR/LabRat_Report.xml
		#test -f $LOG_DEST_DIR/Labrat-Run.xsl && rm $LOG_DEST_DIR/Labrat-Run.xsl #deactivated because CI claim it cuts the logs somehow :-S
	else
		echo "else"
		echo "Error!! -- couldn't find labrat_cmd.exe --"
		exit 1
	fi

elif [ ! -z `echo $PY_POSTFIX|cut -d' ' -f -1` ];then
	echo "testing with python"

	if [[ "x$IRON_PYTHON" != "x" ]]
	then
		cd ${LOG_DEST_DIR}
		for IRON_SERVER in ${IRON_PYTHON[@]}
		do
			${MOUNT_POINT}/fs/NDS/python/py/cerberus/start_server.sh $IRON_SERVER Cerberus ${MOUNT_POINT} ${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}

			for (( i=1; i<=30; i++ ))
			do
				echo "Waiting for $IRON_SERVER.conf to be created ($i)"
				if [[ -f $IRON_SERVER.conf ]] 
				then
					break 
				fi
				sleep 1
			done
		done
		# make a directory for Cerberus logs
		# TODO: ask Avi.H for a proper way to setup where the logs go 
		mkdir ./Logs

		#TODO: see if this can be removed, sleeping a bit for IronPython to be ready
		sleep 5

		if [[ "x$STREAM_STORE" == "x" ]]
		then
			export STREAM_STORE=$MOUNT_POINT/${MOUNT_TO_BUILDROOT}/automation
			wget -c "http://10.43.49.8:8080/media/big/Media_Content/DLNAVideoReferenceContent/MPEG_PS_PAL/B-MP2PS_P-98.mpg"
			mkdir ${STREAM_STORE}/content
			mv B-MP2PS_P-98.mpg ${STREAM_STORE}/content/sample.mpg
		fi

	fi # IRON_PYTHON

	cd ${MOUNT_POINT}/fs/NDS/python/py

	if [[ "x$PY_STANDALONE" == "x" ]]
	then
		chmod +w config.json       
		echo "{" > config.json
		echo "\"GW\"  : { \"hostname\":\"${GW_IP}\", \"port\":10101 }," >> config.json
		echo "\"CL1\" : { \"hostname\":\"${CL1_IP}\", \"port\":10101 }" >> config.json
		#echo "\"CL2\" : { \"hostname\":\"${CL2_IP}\", \"port\":10101 }" >> config.json 
		if [[ "x$IRON_PYTHON" != "x" ]]
		then
			for IRON_SERVER in ${IRON_PYTHON[@]}
			do
				# TODO: replace this with a shell script that can be run
				CERBERUS_CONF=`cat ${LOG_DEST_DIR}/${IRON_SERVER}.conf `
				echo "," >> config.json
				echo "${CERBERUS_CONF}" >> config.json
			done
		fi
        if [[ "$MSL_MIDDLEMAN_ADDRESS" != "\$" && "x$MSL_MIDDLEMAN_ADDRESS" != "x" ]]
        then
		    echo "," >> config.json
		    echo "\"QOS\" : { \"hostname\":\"${MSL_MIDDLEMAN_ADDRESS}\", \"port\":23 }" >> config.json
        fi
        echo "}" >> config.json
		cat config.json

		${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/python2.7_linux/bin/python2.7 -B unit_tests.py --ci-start-marker
		TEST_RESULT=$?
		echo "# Startup" >> $LOG_DEST_DIR/summary.txt
		if [[ $TEST_RESULT -ne 0 ]]; then
			ERR=1
			echo fail >> $LOG_DEST_DIR/summary.txt
			set_failure "Couldn't start heartbeats"
			cleanup
			exit $ERR
		else 
			echo pass >> $LOG_DEST_DIR/summary.txt
		fi
		# Test name format is foo.py:Class.Func@ ; foo2.py etc
		OIFS=$IFS
		IFS=';'
		for t in ${PY_POSTFIX[@]}
		do
			# extract the test name, and parameters
			# Although the config file format doesn't allow spaces, we'll be prepared just in case
			TEST_NAME=`echo $t | sed -rne 's/\s*?(.*)\s*?@\s*?(.*)\s*?/\1/gip'`
			PARAMS=`echo $t | sed -rne 's/\s*?(.*)\s*?@\s*?(.*)\s*?/\2/gip'`

			echo "TEST_NAME = [ ${TEST_NAME} ]"
			echo "PARAMS = [ ${PARAMS} ]"

			# run python
			TEST_STEPS_XML=${LOG_DEST_DIR}/Labrat-Run_`basename ${TEST_NAME}`.xml
			${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/python2.7_linux/bin/python2.7 -B unit_tests.py ${TEST_NAME} --with-steps --steps-file="${TEST_STEPS_XML}" ${PARAMS}

			TEST_RESULT=$?
			echo "# $TEST_NAME" >> $LOG_DEST_DIR/summary.txt
			if [[ $TEST_RESULT -ne 0 ]]; then
				ERR=1
				echo fail >> $LOG_DEST_DIR/summary.txt
				FAILURE_REASON=`grep "MSL_TEST_FAIL:" ${TEST_STEPS_XML} | tail -n 1 | sed 's/^.*MSL_ASSERT([^,]*, \"\(.*\)\") .*$/\1/'`
				if [[ "x$FAILURE_REASON" == "x" ]]
				then
					FAILURE_REASON="Unknown failure in test \"`echo ${TEST_NAME} | sed \"s/^.*\.test_//\"`\""
				fi
				set_failure $FAILURE_REASON
				if [[ "$CONTINUE_ON_FAILURE" == "yes" ]]; then
					echo "Test $TEST_NAME failed; continuing anyway"
				else
					echo "Test $TEST_NAME failed; exiting"
					break
				fi
			else 
				echo pass >> $LOG_DEST_DIR/summary.txt
			fi

		done
		IFS=$OIFS

		# print the CI end marker on the serial log
		${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/python2.7_linux/bin/python2.7 -B unit_tests.py --ci-end-marker
        # Ignore if this fails; what's the risk?
		#test $? -ne 0 &&  ERR=1 && echo fail >> $LOG_DEST_DIR/summary.txt || echo pass >> $LOG_DEST_DIR/summary.txt

		cleanup

	else
		echo "The STB will be running its own test... waiting for done.txt to be created"
		while [ ! -f ${MOUNT_POINT}/fs/NDS/results/done.txt ] ;
		do
			sleep 1
		done
		echo "Test is done!"
	fi

	echo "Sleeping for 5 seconds to make sure all UDP debug is received..."
	sleep 5


fi #labrat/python 

#if [ ! -z $ATA ];then
#ATA_stop_capture $LOG_DEST_DIR
#fi

set +x
exit $ERR
