#!/bin/sh

################################################################################
# This script is for use on a STB.
#
# This script assumes that the $HOME/output/${NDS_PLATFORM} directory on the
# host is mounted as $host_root on the STB via NFS.
#
# This script is a wrapper around the unified startup script for DMS.
# It can be used by integration teams and CI in order to start tests.
#
# The first argument to this script is the target. E.g. 7401, 7401BE. This
# will be used to lookup target specific attributes within the INI file.
# (really should be 'profile' not target attributes)
#
# The second argument to this script is expected to be the scenario INI file
# name (e.g. DMS_0999.ini) or any unique abbreviated form of the name such
# as DMS999 or just 999.
#
# The remaining parameters are passed on to the unified start script.
#
################################################################################

# Record the start time of this script (logged to file later, after the
# /NDS directory has been wiped by the start script).

# <MSL>
TARGET="$1"

if [[ "x$2" != "xNOT_IN_CI_SO_NO_TEST_INI" ]]
then
	export PS4='+ '
	set -x
fi
# </MSL>
clock_get_time()
{
    echo "" | awk '{print systime()}'
}
dms_startup_start=`clock_get_time`

# Shell function to extract a value matching a keyword from an ini file.

get_value()
{
    _ini_file=$1
    _section="$2"
    _keyword="$3"
    _value_name="$4"
    _test_run="$5"

    # If requested, search first for a keyword with a test run qualifier,
    # e.g. stream-window-start.0, stream-window-start.1.
    # The 7401 version of sed doesn't support \t and \r so use tr instead

    _line=""

    if [ "$_test_run" != "" ]
    then
        _qualified_keyword="$_keyword\\.$_test_run"
        _line=`tr -d '\r' < $_ini_file |
               tr -d '\t' |
               sed -e 's/^[ ][ ]*//
                       s/[ ][ ]*$//' |
               awk '/^#/ {next}
                    /\[.*\]/ {section=$1}
                    (section != "['$_section']") {next}
                    {printf("%s\n",$0)}' |
               grep "^$_qualified_keyword[ ]*="`

        _value=`echo $_line | sed "s/${_qualified_keyword}[ ]*=[ ]*//"`
    fi

    if [ "$_line" = "" ]
    then
        _line=`tr -d '\r' < $_ini_file |
               tr -d '\t' |
               sed -e 's/^[ ][ ]*//
                       s/[ ][ ]*$//' |
               awk '/^#/ {next}
                    /\[.*\]/ {section=$1}
                    (section != "['$_section']") {next}
                    {printf("%s\n",$0)}' |
               grep "^$_keyword[ ]*="`

        _value=`echo $_line | sed "s/${_keyword}[ ]*=[ ]*//"`
    fi

    eval "$_value_name=\"$_value\""
}

# <MSL>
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
# </MSL>

fail_initialization() {
    echo CI_CHECKPOINT TEST INITIALIZATION FAILED
    exit 1
}

mask_ip_address() {
    ip_addr=$1
    netmask=$2
    DEST_IP_MSKED_1=$((`echo $ip_addr | cut -d . -f 1`&`echo $netmask  | cut -d . -f 1`))
    DEST_IP_MSKED_2=$((`echo $ip_addr | cut -d . -f 2`&`echo $netmask  | cut -d . -f 2`))
    DEST_IP_MSKED_3=$((`echo $ip_addr | cut -d . -f 3`&`echo $netmask  | cut -d . -f 3`))
    DEST_IP_MSKED_4=$((`echo $ip_addr | cut -d . -f 4`&`echo $netmask  | cut -d . -f 4`))
    echo "$DEST_IP_MSKED_1.$DEST_IP_MSKED_2.$DEST_IP_MSKED_3.$DEST_IP_MSKED_4"
}

add_host_route_if_needed() {
    local_ip_addr=$1
    netmask=$2
    gateway=$3
    route_cmd=$4
    dest_addr=$5
    comment=$6

    DEST_IP_MSKED=`mask_ip_address $dest_addr $netmask`
    LOCAL_IP_MSKED=`mask_ip_address $local_ip_addr $netmask`
    if [ "$DEST_IP_MSKED" = "$LOCAL_IP_MSKED" ]
    then
       echo "Sub network is the same, don't add route."
    else
       CMDS="${route_cmd} add -host ${dest_addr} gw ${gateway}"
       echo "${comment}: ${CMDS}"
       ${CMDS}
    fi
}

# Run the unified startup script to get the box into the right state to
# run our test (partitioning/formatting the disk, loading the kernel
# modules, creating the directory structure and installing the binaries).
#store the path where ini resides
INI_PATH=/host/ini/
norun=false
no_stream_sync=false
format=false
noclean_nvram0=false
noclean_nvram1=false
HC_stream=""
hc_test_pdl=false #Health Check(hc) test PDL
run_from_flash=false
test_run=0
update_panorama_configuration=false
is_xbmc_needed=false
nocmdc=false
loader=''
shared_extension=''
config_bin_path=''

# this is to support the use of GCOV in ensuring that the path for the output files is available
if [[ -e /host/gcovpath.sh ]]; then
    echo "GCOV DETECTED SO RUN gcovpath.sh"
    . /host/gcovpath.sh
    mount
fi


FUSION_TEST_ROLE=`echo $FUSION_TEST_ROLE | tr a-z A-Z`
FUSION_IS_MASTER=`echo $FUSION_IS_MASTER | tr a-z A-Z`
echo initially: FUSION_TEST_ROLE=$FUSION_TEST_ROLE
echo initially: FUSION_IS_MASTER=$FUSION_IS_MASTER

if [[ -e /host/BUILD_INFO.sh ]]; then
    . /host/BUILD_INFO.sh
fi
if [[ "$FUSION_TEST_ROLE" = "" ]]; then
    # getting the OLD interface (i.e. BUILD_INFO not found), we need to map it to the new interface
    # FUSION_IS_MASTER = TRUE  <=> FUSION_TEST_ROLE = MASTER
    # FUSION_IS_MASTER = FALSE  <=> FUSION_TEST_ROLE = SLAVE
    # FUSION_IS_MASTER = ""  <=> FUSION_TEST_ROLE = STANDALONE
    if [[ "$FUSION_IS_MASTER" == "FALSE" ]] ; then
    FUSION_TEST_ROLE=SLAVE
    elif [[ "$FUSION_IS_MASTER" == "TRUE" ]] ; then
    FUSION_TEST_ROLE=MASTER
    else
    FUSION_TEST_ROLE=STANDALONE
    fi
fi

if [[ "$FUSION_TEST_ROLE" = "MASTER" ]] ; then
    # new interface, don't count on FUSION_IS_MASTER being set, needed for set_test_network.sh
    FUSION_IS_MASTER=TRUE
fi
if [[ "$FUSION_TEST_ROLE" = "SLAVE" ]] ; then
    # new interface, don't count on FUSION_IS_MASTER being set, needed for set_test_network.sh
    FUSION_IS_MASTER=FALSE
fi
echo FUSION_TEST_ROLE is $FUSION_TEST_ROLE
echo FUSION_TARGET is $FUSION_TARGET
echo FUSION_SLAVE_NUMBER is $FUSION_SLAVE_NUMBER
echo FUSION_IS_MASTER is $FUSION_IS_MASTER


for param in $*
do
   case $param in
        PAN_CONF )
        update_panorama_configuration=true
            echo "update_panorama_configuration $update_panorama_configuration"
        ;;
        NORUN )
        norun=true
            echo norun=$norun
        ;;
        NO_STREAM_SYNC )
        no_stream_sync=true
            echo no_stream_sync=$no_stream_sync
        ;;
        FORMAT )
          format=true
            echo format=$format
        ;;
        NOCLEAN|NOCLEAN_NVRAM)
            noclean_nvram0=true
            noclean_nvram1=true
        ;;
        NOCLEAN_NVRAM0)
            noclean_nvram0=true
        ;;
        NOCLEAN_NVRAM1)
            noclean_nvram1=true
        ;;
        HC_PDL )
        hc_test_pdl=true
            echo hc_test_pdl=$hc_test_pdl
        ;;
        HC_* )
            HC_stream=`echo "$param" | sed -e "s/HC_//"`
            echo HC_stream=$HC_stream
        ;;
        migpath_* )
            migration_disk=`echo "$param" | sed -e "s/migpath_//"`
            echo migration_disk=$migration_disk
        ;;
        RUN_FROM_FLASH )
            run_from_flash=true
            echo RUN_FROM_FLASH = $run_from_flash
        ;;
        RUN=* )
            test_run=`echo "$param" | sed -e "s/RUN=//"`
            echo test_run=$test_run
        ;;
        FAKE_CNR=* )
            fake_cnr=`echo "$param" | sed -e "s/FAKE_CNR=//"`
            echo fake_cnr=$fake_cnr
            echo "export FAKE_CNR=\"$fake_cnr\"" >> /root/run.sh
        ;;
        fugw-pac0302 | fug1-sam0601 | fugm-pac0302 | upgw-pac0301 | upgm-pac0301 | upgw-sam0601 | upgm-sam0601 | fugm-sam0601 | upph-sam0501 | upph-sam0502)
            is_xbmc_needed=true
            echo "XBMC will be activated for profile $param"
        ;;
        skpd-flp0101)
           echo "Flip target"
           loader='fliploader'
           shared_extension='.so'
           config_bin_path=/NDS/config/
        ;;
        NOCMDC )
            nocmdc=true
            echo NOCMDC = $nocmdc
        ;;

esac
done

# Initialise the results directory on the host.

rm -r /host/fs/NDS/results
mkdir /host/fs/NDS/results
chmod 777 /host/fs/NDS/results

# <MSL>
# These two values will be set by the script, but we need some information before we call unified startup (such as CDI Tracker)
TARGET="$1"
TEST_INI="$2"

if [[ "$TEST_INI" != "NOT_IN_CI_SO_NO_TEST_INI" ]]; then
	TEST_INI_PATH=`find /host/suites -iname "$TEST_INI"`
	FUSION_TARGETS_INI_PATH=`find /host/suites -iname "Fusion_Targets.ini"`
	TARGETS_INI_PATH=`find /host/suites -iname "Targets.ini"`

	# Prepare the MSL Streams file
	get_value $FUSION_TARGETS_INI_PATH "target:${TARGET}" "Fusion-Project" "FUSION_PROJECT"
	get_value $TEST_INI_PATH "Fusion-Project:${FUSION_PROJECT}" "network-feed" "NETWORK_FEED"
	get_value $TEST_INI_PATH "Fusion-Project:${FUSION_PROJECT}" "gateway-feed" "GATEWAY_FEED"
	NETWORK_FEED=`echo ${NETWORK_FEED} | sed "s/:.*$//"`
	GATEWAY_FEED=`echo ${GATEWAY_FEED} | sed "s/:.*$//"`
	if [[ "x{$NETWORK_FEED}" == "x" && "x{$GATEWAY_FEED}" == "x" ]]
	then
		echo "Error: neither network-feed nor gateway-feed are defined in $TEST_INI_PATH!"
		exit 2
	fi
	MSL_STREAMS_N="msl_streams_CI_${NETWORK_FEED}.cfg"
	MSL_STREAMS_G="msl_streams_CI_${GATEWAY_FEED}.cfg"
	if [[ ! -e /host/fs/NDS/config.MSL/${MSL_STREAMS_N} && ! -e /host/fs/NDS/config.MSL/${MSL_STREAMS_G} ]]
	then
		echo "Error: no matching file for ${MSL_STREAMS_N} or ${MSL_STREAMS_G}  was found! Using the default for now..."
	else
		if [[ -e /host/fs/NDS/config.MSL/${MSL_STREAMS_N} ]]
		then
			echo "Copying /host/fs/NDS/config.MSL/${MSL_STREAMS_N} to /host/fs/NDS/config/msl_streams.cfg"
			cp -f /host/fs/NDS/config.MSL/${MSL_STREAMS_N} /host/fs/NDS/config.MSL/msl_streams.cfg
		else
			echo "Copying /host/fs/NDS/config.MSL/${MSL_STREAMS_G} to /host/fs/NDS/config.MSL/msl_streams.cfg"
			cp -f /host/fs/NDS/config.MSL/${MSL_STREAMS_G} /host/fs/NDS/config.MSL/msl_streams.cfg
		fi
		chmod 666 /host/fs/NDS/config.MSL/msl_streams.cfg
	fi

	# Check if we need to create a file for standalone execution
	get_value $TEST_INI_PATH "MSL_TEST" "py_standalone" "PY_STANDALONE"
	get_value_default $TEST_INI_PATH "py_postfix" "PY_POSTFIX" "MSL_TEST" "Fusion-Project:$FUSION_PROJECT" "Fusion-Target:$TARGET"
	if [[ "x$PY_STANDALONE" != "x" ]]
	then
		if [[ "x$FUSION_HN_NODE_NUMBER" == "x1" ]]
		then
			# TODO: Home network support
			echo "{" > /host/config.json
			echo "\"GW\"  : { \"hostname\":\"127.0.0.1\", \"port\":10101 }," >> /host/config.json
			echo "\"CL1\" : { \"hostname\":\"\", \"port\":10101 }," >> /host/config.json
			echo "\"CL2\" : { \"hostname\":\"\", \"port\":10101 }" >> /host/config.json
			echo "}" >> /host/config.json
			chmod 666 /host/config.json

			echo "#!/bin/sh -x" > /host/run_via_python.sh
			echo "mv /host/config.json /NDS/python/py/config.json" >> /host/run_via_python.sh
			echo "export PYTHONHOME=/NDS/python/" >> /host/run_via_python.sh
			echo "export LD_LIBRARY_PATH=/NDS/lib/:/NDS/python/non_mw_safe_lib/" >> /host/run_via_python.sh
			echo "rm /host/fs/NDS/results/done.txt" >> /host/run_via_python.sh
			echo "touch /host/fs/NDS/results/summary.txt" >> /host/run_via_python.sh
			echo "chmod 666 /host/fs/NDS/results/summary.txt" >> /host/run_via_python.sh
			echo "cd /NDS/python/py/" >> /host/run_via_python.sh
			echo "echo \"# startup\" >> /host/fs/NDS/results/summary.txt" >> /host/run_via_python.sh 
			echo "/NDS/python/bin/python2.6 -B unit_tests.py --ci-start-marker" >> /host/run_via_python.sh
			echo "test \$? -ne 0 &&  ERR=1 && echo fail >> /host/fs/NDS/results/summary.txt || echo pass >> /host/fs/NDS/results/summary.txt" >> /host/run_via_python.sh
			OIFS=$IFS
			IFS=';'
			for t in ${PY_POSTFIX[@]}
			do
				TEST_NAME=`echo $t | sed -rne 's/\s*?(.*)\s*?@\s*?(.*)\s*?/\1/p'`
				PARAMS=`echo $t | sed -rne 's/\s*?(.*)\s*?@\s*?(.*)\s*?/\2/p'`
				TEST_STEPS_XML=/host/fs/NDS/results/Labrat-Run_`basename ${TEST_NAME}`.xml
				echo "echo \"# $TEST_NAME\" >> /host/fs/NDS/results/summary.txt" >> /host/run_via_python.sh 
				echo "/NDS/python/bin/python2.6 -B unit_tests.py ${TEST_NAME} --with-steps --steps-file="${TEST_STEPS_XML}" ${PARAMS}" >> /host/run_via_python.sh
				echo "test \$? -ne 0 &&  ERR=1 && echo fail >> /host/fs/NDS/results/summary.txt || echo pass >> /host/fs/NDS/results/summary.txt" >> /host/run_via_python.sh
			done
			IFS=$OIFS
			echo "echo \"# cleanup\" >> /host/fs/NDS/results/summary.txt" >> /host/run_via_python.sh 
			echo "/NDS/python/bin/python2.6 -B unit_tests.py --ci-end-marker" >> /host/run_via_python.sh
			echo "test \$? -ne 0 &&  ERR=1 && echo fail >> /host/fs/NDS/results/summary.txt || echo pass >> /host/fs/NDS/results/summary.txt" >> /host/run_via_python.sh
			echo "touch /host/fs/NDS/results/done.txt" >> /host/run_via_python.sh
			echo "chmod 666 /host/fs/NDS/results/done.txt" >> /host/run_via_python.sh
			chmod 777 /host/run_via_python.sh
			echo "run_via_python.sh contains"
			echo "====================================="
			cat /host/run_via_python.sh
			echo "====================================="
			echo "config.json contains"
			echo "====================================="
			cat /host/config.json
			echo "====================================="
		fi
	fi

	get_value_default $TEST_INI_PATH "cdi_tracker" "CDI_TRACKER" "MSL_TEST" "Fusion-Project:$FUSION_PROJECT" "Fusion-Target:$TARGET"
	ADDITIONAL_UNIFIED_STARTUP_PARAMS=""
	if [[ "$CDI_TRACKER" == "yes" ]]
	then
		ADDITIONAL_UNIFIED_STARTUP_PARAMS="$ADDITIONAL_UNIFIED_STARTUP_PARAMS WITH_CDI_TRACKER"
	fi
	ADDITIONAL_UNIFIED_STARTUP_PARAMS="$ADDITIONAL_UNIFIED_STARTUP_PARAMS FORMAT FORMAT_FLASH FOUR_K"
fi

/host/unified_startup.sh . /host $* NORUN $ADDITIONAL_UNIFIED_STARTUP_PARAMS
# </MSL>

if [ ]; then # <DMS>
/host/unified_startup.sh . /host $* NORUN
fi # </DMS>

if [ $? != 0 ]
then
    echo "unified_startup.sh FAILED - exiting test."
    fail_initialization
    exit 1
fi

# Wipe the NVRAM devices - this now our reponsibility and anything
# done by the unified start scripts is obsolete and overridden here.
# The middleware is expected to re-create the NVRAM filesystems from
# scratch.

if [ "$1" = "f2pd-pac0103" ] || [ "$1" = "siph-pac0103" ]; # workaround: see CQ386300
then
    echo "Preserving ${nvram_device}..."
else
    for nvram_id in 0 1
    do
        eval nvram_flag='$noclean_nvram'${nvram_id}
        nvram_device="/dev/nds/nvram${nvram_id}"
        if [ "$nvram_flag" = "false" -a -e "${nvram_device}" ]
        then
            echo "Wiping ${nvram_device}..."
            /NDS/bin/wipe_nvram ${nvram_device}
            if [ $? -ne 0 ]
            then
                echo "Failed to wipe ${nvram_device}"
        fail_initialization
                exit 1
            fi
        fi
    done
fi

if [ "$1" = "updl-sam0401" ] || [ "$1" = "upze-sam0401" ] || [ "$1" = "cgip-sam0601" ] || [ "$1" = "fuze-sam0401" ]
then
    echo "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"
    echo "X WARNING: WP1550 simulation : Removing few devices! X"
    echo "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"
#    rm /dev/nds/fptextdisplay*
    rm /dev/nds/tuner*
#    rm /dev/nds/iframedecoder*
#    rm /dev/nds/gpdma*
#    rm /dev/nds/screader*
#    rm /dev/nds/nvram*
#    rm /dev/nds/power
#    rm -rf /dev/nds/rf4ce
#    rm /dev/nds/rtc
#    rm /dev/nds/screader
#    rm /dev/nds/secondaryscrambling
#    rm /dev/nds/userinputfp
fi
# Make sure dms_startup.sh runs at linux priority 5
/NDS/bin/change_parent_priority 5

# Temporary fix: kill the dhcp process created by micro kernel because DHCP component will start it again.
#in future kenel will kill this process after acuiring the IP address of the STB
RID=`ps -ed | grep dhcp | grep -v grep | awk '{print $1}'`
kill -9 $RID

# Assume that the first argument target {string}.

if [ "$1" = "-h" ]; then
    echo "Usage: dms_startup.sh [target] [scenario number] [options]"
    echo ""
    echo "Target:"
    echo "   7401 / 7401BE / 7401GPVR / PACE_7401BE / GPVR_PACE_7401BE / skpd-ams0101 / skpd-sam0203 / skpd-ams0201 / TMMBE / pmpv-pac0301"
    echo ""
    echo "Scenario number:"
    echo ""
    echo "   NNNN           where NNNN e.g. 0002_1"
    echo ""
    echo "Options:          Are args passed onwards to unified startup script"
    exit
fi
TARGET="$1"
shift
export TARGET
if [ ]; then # <DMS>
if [ "$TARGET" != "$FUSION_TARGET" ]; then
    echo "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"
    echo "     WARNING: Build target ($FUSION_TARGET) not the same as run-time target ($TARGET)!"
    echo "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"
fi

# Assume the second argument is a scenario INI file name and see if the file
# exists in /host/ini. If it's not there, fail the test.
# First, convert an abbreviated ini file name to the form DMSNNNN_N.ini.

if [ "$1" = "DMS_ZAPPER" ] # interactive zapper for debugging only
then
    ini_file="DMS_ZAPPER.ini"
else
    ini_file=`echo "$1" | sed -e 's/DMS_*//;s/\.ini//;s/\./_/g;s/$/_/g;s/^[0-9]_/000&/g;s/^[0-9][0-9]_/00&/g;s/^[0-9][0-9][0-9]_/0&/g;s/^/DMS_/;s/_$/.ini/'`
fi

# Update health check ini file
if [ "$HC_stream" != "" ]
then

    INI_PATH=/NDS/ini/
    mkdir /NDS/ini
    cp /host/ini/${ini_file} /NDS/ini/
    cp /host/ini/Targets.ini /NDS/ini/
    sed -e "s/network-feed=.*\$/network-feed=${HC_stream}:/" ${INI_PATH}${ini_file} > $$.ini
    mv -f $$.ini ${INI_PATH}${ini_file}
    get_value ${INI_PATH}${ini_file} "DMS_TEST" "testlist" "value"
    sed -e "s/HC_PLAYOUT_STREAM=.*\$/HC_PLAYOUT_STREAM=${HC_stream}/" /NDS/test_data_files/DMS_997.dat > $$.dat
    mv -f $$.dat /NDS/test_data_files/DMS_997.dat
    get_value /NDS/test_data_files/DMS_997.dat "$HC_stream" "test-config" "value"
    sed -e "s/test-config=.*\$/& $value/" ${INI_PATH}${ini_file} > $$.ini
    mv -f $$.ini ${INI_PATH}${ini_file}

    sed -e "s/HC_TEST_PDL=.*\$/HC_TEST_PDL=${hc_test_pdl}/" /NDS/test_data_files/DMS_997.dat > $$.dat
    mv -f $$.dat /NDS/test_data_files/DMS_997.dat

fi

# Initialise the job stats file. This is used to monitor the throughput of CI.
# Times and settings are added to this file later in this script.

mkdir /tmp/dms
chmod 777 /tmp/dms

JOB_STATS_FILE="/tmp/dms/job_stats.csv"
rm -f $JOB_STATS_FILE
echo "[JOB_STATS]" >> $JOB_STATS_FILE
echo "dms-startup-start=\"$dms_startup_start\"" >> $JOB_STATS_FILE
get_value ${INI_PATH}${ini_file} "DMS_TEST" "scenario-name" "value"
echo "scenario-name=\"$value\"" >> $JOB_STATS_FILE
get_value ${INI_PATH}${ini_file} "DMS_TEST" "duration" "value"
value=$((value * 60))
echo "duration=\"$value\"" >> $JOB_STATS_FILE


get_value ${INI_PATH}"Fusion_Targets.ini" "target:$TARGET" "Fusion-Project" "PROJECT"
get_value ${INI_PATH}"Fusion_Targets.ini" "target:$TARGET" "Parent-Project" "PARENT_PROJECT"
if [ "$PARENT_PROJECT" != "" ]
then
    echo "Overriding Project with Parent Project for target $TARGET ($PARENT_PROJECT supersceedes $PROJECT)"
    PROJECT=$PARENT_PROJECT
fi
echo "Project for target $TARGET is $PROJECT"


get_value ${INI_PATH}${ini_file} "Fusion-Project:$PROJECT" "stream-window-start" "value" "$test_run"
echo "stream-window-start=\"$value\"" >> $JOB_STATS_FILE
get_value ${INI_PATH}${ini_file} "Fusion-Project:$PROJECT" "stream-window-end" "value" "$test_run"
echo "stream-window-end=\"$value\"" >> $JOB_STATS_FILE
get_value ${INI_PATH}${ini_file} "Fusion-Project:$PROJECT" "network-feed" "value"
echo "network-feed=\"$value\"" >> $JOB_STATS_FILE
echo "no-stream-sync=\"$no_stream_sync\"" >> $JOB_STATS_FILE

# Now get the scenario details from the scenario INI file.

#Get Requirements
get_value ${INI_PATH}${ini_file} "Fusion-Project:$PROJECT" "requires" "requires_data"
if [ "$requires_data" = "" ]
then
    get_value  ${INI_PATH}${ini_file} "DMS_TEST" "requires" "requires_data"
fi

if [ -r "${INI_PATH}${ini_file}" ]
then
    # Create the testlist and Autorun.txt files to the CUnit/HFL suites
    # know which scenario to run (TODO: rationalise these to one file/arg).

    get_value ${INI_PATH}${ini_file} "DMS_TEST" "testlist" "testlist"
    if [ "$testlist" = "" ]
    then
        echo "testlist keyword not found in ${INI_PATH}${ini_file}"
        echo "giving up"
    fail_initialization
        exit 1
    fi

    get_value ${INI_PATH}${ini_file} "Fusion-Project:$PROJECT" "network-feed" "networkFeed"

    if [ "$networkFeed" = "" ]
    then
        echo "network-feed keyword not found in ${INI_PATH}${ini_file}"
        echo "giving up"
    fail_initialization
    exit 1
    fi

    get_value ${INI_PATH}${ini_file} "Fusion-Project:$PROJECT" "stream-window-start" "streamWindowStart" "$test_run"
    if [ "$streamWindowStart" = "" ]
    then
        echo "stream-window-start keyword not found in ${INI_PATH}${ini_file}"
        echo "stream-window-start defaulted to 0"
        streamWindowStart=0
    fi

    get_value ${INI_PATH}${ini_file} "Fusion-Project:$PROJECT" "stream-window-end" "streamWindowEnd" "$test_run"
    if [ "$streamWindowEnd" = "" ]
    then
        echo "stream-window-end keyword not found in ${INI_PATH}${ini_file}"
        echo "stream-window-end defaulted to 0"
        streamWindowEnd=0
    fi

    get_value ${INI_PATH}${ini_file} "DMS_TEST" "duration" "duration"
    if [ "$duration" = "" ]
    then
        echo "duration defaulted to 30 minutes"
        duration=30
    else
        echo "duration is $duration"
    fi
    let "duration = $duration * 60"

    get_value ${INI_PATH}${ini_file} "DMS_TEST" "manual" "manual"
    if [ "$manual" = "yes" ]
    then
        echo "This is a manual test ..."
    fi

    rm -f /NDS/test_list.dat
    echo "# Created by dms_startup.sh" > /NDS/test_list.dat
    echo "[CUNIT_SUITE]" >> /NDS/test_list.dat
    echo "TEST_NAME=$testlist" >> /NDS/test_list.dat
    echo "TEST_RUN=$test_run" >> /NDS/test_list.dat
    chmod 777 /NDS/test_list.dat

    get_value ${INI_PATH}${ini_file} "DMS_TEST" "hfl-test" "hfl_test"
    rm -f /tmp/dms/Autorun.txt
    echo "$hfl_test" >> /tmp/dms/Autorun.txt
    chmod 777 /tmp/dms/Autorun.txt

    # Get the scenario title (just for logging).

    get_value ${INI_PATH}${ini_file} "DMS_TEST" "title" "title"

    # Get pre- and post-scripts.
    get_value ${INI_PATH}${ini_file} "DMS_TEST" "pre-script" "prescript"
    get_value ${INI_PATH}${ini_file} "DMS_TEST" "post-script" "postscript"

    # Get migration disk if available

    get_value ${INI_PATH}${ini_file} "DMS_TEST" "migration_disk" "migration_dir"

    # Get home network test role data for DMS_SOAP_GetTestRole service.
    # The default topology type is STANDALONE. There are no other defaults, so
    # if any other required data is missing, fail to create the file so that
    # calls to the service will fail. Note that CI guarantees that the first
    # node in topology (node 1) is always the master.

    if [ "$FUSION_HN_NODE_NUMBER" = "" -o "$FUSION_HN_NODE_NUMBER" = "$" ]
    then
        echo "###WARNING: FUSION_HN_NODE_NUMBER is not set (Mantis 15258)###"
        echo "###Setting FUSION_HN_NODE_NUMBER=1 as a workaround         ###"
        FUSION_HN_NODE_NUMBER=1
    fi

    if [ "$FUSION_SECOND_IP" = "" -o "$FUSION_SECOND_IP" = "$" ]
    then
        echo "###INFO: FUSION_SECOND_IP is not set###"
        echo "###Setting FUSION_SECOND_IP=0       ###"
        FUSION_SECOND_IP=0
    fi

    second_ip=${FUSION_SECOND_IP}

    test_role_file="/tmp/dms/dms_test_role.dat"
    rm -f ${test_role_file}

    get_value ${INI_PATH}${ini_file} "DMS_TEST" "topology" "topology"
    if [ "${topology}" = "" ]
    then
        echo "topology is not set in ${ini_file}, defaulting to STANDALONE"
        topology="STANDALONE"
        FUSION_HN_NODE_NUMBER=1
    fi

    echo "using topology $topology"
        if [ "${FUSION_HN_NODE_NUMBER}" = "" ]
        then
            echo "FUSION_HN_NODE_NUMBER is not set in ${target}.run file for test with topology $topology.  Please ensure that FUSION_HN_NODE_NUMBER is set and try again"
        fail_initialization
        else
            if [ ${FUSION_HN_NODE_NUMBER} -lt 1 ]
            then
                echo "FUSION_HN_NODE_NUMBER=${FUSION_HN_NODE_NUMBER} is less than 1, not creating ${test_role_file}"
                fail_initialization
            else
                node_index=${FUSION_HN_NODE_NUMBER}
                get_value ${INI_PATH}"Topologies.ini" "${topology}" "NUM_NODES" "num_nodes"
                if [ "${num_nodes}" = "" ]
                then
                    echo "can't get NUM_NODES for topology=${topology} in Topologies.ini, not creating ${test_role_file}"
            fail_initialization
                else
                    if [ ${node_index}  -gt  ${num_nodes} ]
                    then
                        echo "node index=${node_index} exceeds num_nodes=${num_nodes} for topology=${topology} in Topologies.ini, not creating ${test_role_file}"
            fail_initialization
                    else
                        get_value ${INI_PATH}"Topologies.ini" "${topology}" "NODE.${node_index}" "node_type"
                        if [ "${node_type}" = "" ]
                        then
                            echo "can't get NODE.${node_index} for topology=${topology} in Topologies.ini, not creating ${test_role_file}"
                fail_initialization
                        else
                            if [ "${num_nodes}" -eq 1 ]
                            then
                                is_standalone="TRUE"
                            else
                                is_standalone="FALSE"
                            fi
                            if [ "${node_index}" -eq 1 ]
                            then
                                is_master="TRUE"
                            else
                                is_master="FALSE"
                            fi
                DMS_NODE_TYPE=$node_type
                            echo "[TEST_ROLE]" >> ${test_role_file}
                            echo "NODE_TYPE=${node_type}" >> ${test_role_file}
                            echo "NODE_INDEX=${node_index}" >> ${test_role_file}
                            echo "NUM_NODES=${num_nodes}" >> ${test_role_file}
                            echo "IS_MASTER=${is_master}" >> ${test_role_file}
                if [ "$FUSION_TARGET"  = "cgdv-bcm0701" ] && ["$FUSION_TEST_ROLE" = "STANDALONE" ]; then
                echo "HEADLESS=0" >> ${test_role_file}
                else
                echo "HEADLESS=1" >> ${test_role_file}
                fi
                        echo "" >> ${test_role_file}
                        echo "[TOPOLOGY]" >> ${test_role_file}
                        node_index=1
                        while [ ${node_index} -le ${num_nodes} ]
                        do
                            get_value ${INI_PATH}"Topologies.ini" "${topology}" "NODE.${node_index}" "node_type"
                eval "DMS_NODE_$node_type=$node_index"
                            echo "NODE.${node_index}=\"${node_type}\"" >> ${test_role_file}
                            node_index=$((node_index + 1))
                        done

                        echo "" >> ${test_role_file}
                        echo "[ADDITIONAL_IP]" >> ${test_role_file}
                        echo "SECOND_IP=${second_ip}" >> ${test_role_file}

                            cat ${test_role_file} # for debug

                # set up the SYNC values
                get_value ${INI_PATH}"Topologies.ini" "${topology}" "SYNC_SLAVE_NODES" "SYNC_SLAVE_NODES"
                get_value ${INI_PATH}"Topologies.ini" "${topology}" "SYNC_MASTER_NODE" "SYNC_MASTER_NODE"
                if [ "$SYNC_MASTER_NODE" == "" ]
                then
                echo "NOTE -- Topology $topology has no SYNC_MASTER_NODE defined in file Topologies.ini.  Assuming node 1!"
                SYNC_MASTER_NODE=1
                fi
                echo "SYNC_MASTER_NODE=$SYNC_MASTER_NODE"
                echo "SYNC_SLAVE_NODES=$SYNC_SLAVE_NODES"
                echo "FUSION_HN_NODE_NUMBER=$FUSION_HN_NODE_NUMBER"
                if [ "${FUSION_HN_NODE_NUMBER}" -eq "$SYNC_MASTER_NODE" ]
                then
                if [ "${SYNC_SLAVE_NODES}" == "" ]
                then
                    echo "WARNING -- SYNC MASTER has no SYNC_SLAVE_NODES for Topology $topology in file Topologies.ini!  Assuming none required"
                    is_sync_master="FALSE"
                else
                    is_sync_master="TRUE"
                    # trim the input, trim initial and trailing spaces, and normalize
                    # to comma-separated (echo turns all whitespace into single spaces,
                    # sed first replaces all comma with spaces, then replaces all
                    # sequences of spaces with a comma)
                    SYNC_SLAVE_NODES=`echo $SYNC_SLAVE_NODES |sed -e 's/,/ /g' -e 's/ \{1,\}/,/g'`
                fi
                else
                is_sync_master="FALSE"
                is_sync_slave="TRUE"
                fi
                        fi
                    fi
                fi
            fi
        fi

else
    echo "*** TEST SCRIPT ERROR ***"
    echo "ini file not found or not specified on the test command line - exiting test."
    fail_initialization
    exit 1
fi
fi # </DMS>

#<MSL>
# Store these values for post_run.sh
echo $TARGET > /host/dms_platfrom_name 
/sbin/ifconfig 2>/dev/null | grep HWaddr | sed "s/.*HWaddr //" > /host/mac 2>/dev/null
/usr/sbin/ifconfig 2>/dev/null | grep HWaddr | sed "s/.*HWaddr //" >> /host/mac 2>/dev/null 
/bin/ifconfig 2>/dev/null | grep HWaddr | sed "s/.*HWaddr //" >> /host/mac 2>/dev/null 
/usr/bin/ifconfig 2>/dev/null | grep HWaddr | sed "s/.*HWaddr //" >> /host/mac 2>/dev/null

echo "Attempting to update the system clock from casper.il.nds.com"
rdate -s 10.63.3.13
echo "System time now is" `date` " " `date +"%s.%N"`
#</MSL>

################################################################################
# Start of configuration file setup (/NDS/ /NDS/etc and /NDS/config).
################################################################################
if [ -e /host/dms_startup_defaults.sh ]
then
    chmod 777 /host/dms_startup_defaults.sh
    . /host/dms_startup_defaults.sh # created by set_stb_xxx.sh
    # Remove this file as soon as we read the default configs.
    # This is because dms_startup_defaults.sh is now in a persistent storage and between running different
    # DMS tests if this file is present we may keep appending with values of previous run.
    rm -f /host/dms_startup_defaults.sh
fi

src_dir=/host/fs/NDS/config
dst_dir=/NDS

saved_current_dir=`pwd`

# Extract the list of config profiles from the scenario INI file.
# Add the platform-specific default profile automatically.
if [ ]; then # <DMS>
get_value ${INI_PATH}"Fusion_Targets.ini" "target:$TARGET" "target-config" "value1"
get_value ${INI_PATH}"Targets.ini" "target:$TARGET" "target-test-config" "value2"
get_value  ${INI_PATH}${ini_file} "Fusion-Project:$PROJECT" "test-config" "value3"
get_value  ${INI_PATH}${ini_file} "Fusion-Project:$PROJECT" "test-config.node.${FUSION_HN_NODE_NUMBER}" "value4"
fi # </DMS>

# <MSL>
if [[ "$TEST_INI" != "NOT_IN_CI_SO_NO_TEST_INI" ]]; then
	get_value $FUSION_TARGETS_INI_PATH "target:${TARGET}" "target-config" "value1"
	get_value $TARGETS_INI_PATH "target:${TARGET}" "target-test-config" "value2"
	get_value_default $TEST_INI_PATH "test-config" "value3" "MSL_TEST" "Fusion-Project:$FUSION_PROJECT" "Fusion-Target:$TARGET"
fi
# </MSL>
config_profiles=`echo $value1 $value2 $value3 $value4 $DMS_REGIONAL_CFG_PROFILE_OVERRIDE`
# <MSL>
config_profiles="$config_profiles MSL"
# </MSL>

if [ "$config_profiles"  = "" ]
then
    config_profiles="BASESET"
fi


# Files in config.NGI_MOCKS_PORT_MAPPING and config.NGI_MOCKS_NO_WAN copied from host unchanged.
for config_profile in $config_profiles
do
    # For historical reasons, the BASESET profile maps to ".default" here.

    if [ "$config_profile" = "BASESET" ]
    then
        config_profile="default"
    fi

    src_subdir=/host/config/config.$config_profile
    if [ -d $src_subdir ]
    then
        echo "Copying $src_subdir/* to $dst_dir/config..."
        cp -R -f $src_subdir/* $dst_dir/config/
    fi
done

#<MSL>
# NGI JSON files.
cp -f /host/fs/NDS/config.DMS/config.misc/*json $dst_dir/config/ > /dev/null 2>&1

# BEGIN DiagBinary.sh
if [[ -f /host/fs/NDS/DiagBinary.sh ]]
then
    echo "------------------- NFS diag binary process ---------------------"
    /host/fs/NDS/DiagBinary.sh
else
    echo "DiagBinary not found in /host/fs/NDS/DiagBinary.sh"
fi
# END DiagBinary.sh

cd $dst_dir/config
mv $dst_dir/config.MSL/* .
mkdir temp
mv diagctl.cfg ./temp/
/NDS/bin/FusionConfigImport CFG2BIN ./ *.{cfg,CFG}
mv ./temp/diagctl.cfg ./
rm -rf temp/
#</MSL>

cd $dst_dir/config

# patch dms_test_config.xml to binary file
if [ ]; then # <DMS>
echo $loader /NDS/bin/FusionConfigXmlPatch$shared_extension ${config_bin_path}bsysconfig.bin $src_dir/dms_test_config.xml $config_profiles
$loader /NDS/bin/FusionConfigXmlPatch$shared_extension ${config_bin_path}bsysconfig.bin $src_dir/dms_test_config.xml $config_profiles
else # </DMS> <MSL>
echo $loader /NDS/bin/FusionConfigXmlPatch$shared_extension ${config_bin_path}bsysconfig.bin $src_dir/msl_test_config.xml $config_profiles
$loader /NDS/bin/FusionConfigXmlPatch$shared_extension ${config_bin_path}bsysconfig.bin $src_dir/msl_test_config.xml $config_profiles
fi # </MSL>

# <MSL>
if [[ "$TEST_INI" != "NOT_IN_CI_SO_NO_TEST_INI" ]]; then
	get_value_default $TEST_INI_PATH "diag_info" "DIAG_INFO" "MSL_TEST" "Fusion-Project:$FUSION_PROJECT" "Fusion-Target:$TARGET"
	if [[ "x$DIAG_INFO" != "x" ]]
	then
		for COMP in $DIAG_INFO
		do
			/host/set_diag_level.sh $COMP 'I'
		done
	fi

	get_value_default $TEST_INI_PATH "skip_standard_diag" "SKIP_STANDARD_DIAG" "MSL_TEST" "Fusion-Project:$FUSION_PROJECT" "Fusion-Target:$TARGET"
	if [[ "x$SKIP_STANDARD_DIAG" != "xyes" ]]
	then
		# default when running in CI
		/host/set_diag_level.sh MCM 'I'
		/host/set_diag_level.sh MDM 'IP'
		/host/set_diag_level.sh MPM 'I'
		/host/set_diag_level.sh MSM 'I'
		/host/set_diag_level.sh PDM 'I'
		/host/set_diag_level.sh PDMC 'I'
		/host/set_diag_level.sh MSM_MS 'I'
	fi
else
	# default when running on desk
	/host/set_diag_level.sh MCM 'I'
	/host/set_diag_level.sh MDM 'IP'
	/host/set_diag_level.sh MPM 'I'
	/host/set_diag_level.sh MSM 'I'
	/host/set_diag_level.sh PDM 'I'
	/host/set_diag_level.sh PDMC 'I'
	/host/set_diag_level.sh MSM_MS 'I'
fi
# Create a symlink for MSCUnit's output files. If they already created it, don't.
if [ ! -e /stb_running_output ]
then
	ln -s /host/fs/NDS/results /stb_running_output
fi

# </MSL>

# Post-process /NDS/config/sysinit_component.cfg to set STB ID.

if [ "$DMS_STB_ID" != "" -a "$DMS_STB_ID" != "default" ]
then
    echo "Setting STB_ID to $DMS_STB_ID in sysinit_component.cfg..."
    $loader /NDS/bin/FusionConfigPatch$shared_extension  bsysconfig.bin sysinit_component.cfg HARDWARE_STRINGS STB_ID $DMS_STB_ID
fi

# Post-process /NDS/config/sysinit_component.cfg to set OPERATOR_SN.

if [ "$DMS_OPERATOR_SN" != "" -a "$DMS_OPERATOR_SN" != "default" ]
then
    echo "Setting OPERATOR_SN to $DMS_OPERATOR_SN in sysinit_component.cfg..."
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin sysinit_component.cfg HARDWARE_STRINGS OPERATOR_SN $DMS_OPERATOR_SN
fi

# Post-process /NDS/config/diag.cfg to set DIAG output destination.

if [ "$DMS_DIAG_OUTPUT" != "" -a "$DMS_DIAG_OUTPUT" != "default" ]
then
    echo "Setting DIAG output to $DMS_DIAG_OUTPUT in sysinit_component.cfg..."

    dest=`echo "$DMS_DIAG_OUTPUT" | sed 's/:.*//'`
    param=`echo "$DMS_DIAG_OUTPUT" | sed 's/^[a-z]*://'`

    if [ "${dest}" = "file" ]
    then
        echo "*.*" > diagctl.cfg
        echo "{" >> diagctl.cfg
        echo "    file" >> diagctl.cfg
        echo "    {" >> diagctl.cfg
        echo "        path = ${param};" >> diagctl.cfg
        echo "        size = 999999999;" >> diagctl.cfg
        echo "        format = 3/100;" >> diagctl.cfg
        echo "        zlevel = 0;" >> diagctl.cfg
        echo "    };" >> diagctl.cfg
        echo "}" >> diagctl.cfg
        echo  >> diagctl.cfg
    elif [ "${dest}" = "stdout" ]
    then
        echo "*.*" > diagctl.cfg
        echo "{" >> diagctl.cfg
        echo "    stdout" >> diagctl.cfg
        echo "    {" >> diagctl.cfg
        echo "        buffersz = ${param};" >> diagctl.cfg
        echo "    };" >> diagctl.cfg
        echo "}" >> diagctl.cfg
        echo  >> diagctl.cfg
    elif [ "${dest}" = "udp" ]
    then
        host=`echo ${param} | sed 's/:.*//'`
        port=`echo ${param} | sed 's/.*://'`

        echo "*.*" > diagctl.cfg
        echo "{" >> diagctl.cfg
        echo "    socket" >> diagctl.cfg
        echo "    {" >> diagctl.cfg
        echo "        protocol = udp;" >> diagctl.cfg
        echo "        host = ${host};" >> diagctl.cfg
        echo "        port = ${port};" >> diagctl.cfg
        echo "    };" >> diagctl.cfg
        echo "}" >> diagctl.cfg
        echo  >> diagctl.cfg
    fi
fi

# post-process diag.cfg if set_diag_level.sh was run, to adjust
# component logging levels

if [ -e /host/dms_diag_levels.sh ]; then
    . /host/dms_diag_levels.sh
    rm -f /host/dms_diag_levels.sh
fi


# Post-process region-specific configuration.
# CQ388650: this is an interim solution because it
# duplicates the functionality of the dms_tf_hiab
# and dms_cf_hiab profiles in config.xml - the long
# term aim is to get rid of those.

if [ "$FUSION_PDL_REGION" != "" ]

# The following is needed for the IPV6 PDL tests as theres a new IPV6 OIGs configured.This is to avoid overiding the CI PDL params for the IPV6 PDL tests and instead use whats confiured in the respective inis.

then

echo "REQUIRES=$requires_data"

    if ((echo $requires_data|grep -q "HTTP") && (echo $requires_data|grep -q "OIGC") && (echo $requires_data|grep -q "IPV6"))
    then
        echo "Use IPV6 OIG server configured in the ini"

    else
        echo "Overriding DOMAIN_NAME in oigc.cfg to $FUSION_PDL_SERVER_NAME for region $FUSION_PDL_REGION..."
        echo "Overriding IP in oigc.cfg to $FUSION_PDL_SERVER_ADDRESS for region $FUSION_PDL_REGION..."
        $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin oigc.cfg OIGC_DNS DOMAIN_NAME $FUSION_PDL_SERVER_NAME
        $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin oigc.cfg OIG_SERVER IP $FUSION_PDL_SERVER_ADDRESS
    fi

fi

# Region-specific return path configuration
if [ "" != "$FUSION_PHONE_NUMBER" ] && [ "" != "$FUSION_PHONE_NUMBER_NO_ANS" ] && [ "" != "$FUSION_OLS_SERVER_IP" ] & [ "" != "$FUSION_AUTH_SERVER_IP" ]
then
    echo "Setting return path configuration to $FUSION_PHONE_NUMBER, $FUSION_OLS_SERVER_IP, $FUSION_AUTH_SERVER_IP..."
    echo "[DMS_RETURNPATH]"                                 > /tmp/dms/DMS_ReturnPath.dat
    echo "PHONE_NUMBER=$FUSION_PHONE_NUMBER"               >> /tmp/dms/DMS_ReturnPath.dat
    echo "PHONE_NUMBER_NO_ANS=$FUSION_PHONE_NUMBER_NO_ANS" >> /tmp/dms/DMS_ReturnPath.dat
    echo "OLS_SERVER_IP=$FUSION_OLS_SERVER_IP"             >> /tmp/dms/DMS_ReturnPath.dat
    echo "AUTH_SERVER_IP=$FUSION_AUTH_SERVER_IP"           >> /tmp/dms/DMS_ReturnPath.dat
else
    echo "Not setting return path configuration"
fi

# handling variables for home-network syncronization and cerberus cmdc
get_value ${INI_PATH}${ini_file} "DMS_TEST" "cerberus_sim" "cerberussim"
num_cerberus_slaves=`echo $cerberussim | tr , ' ' | wc -w`
total_num_slaves=`echo $FUSION_SLAVE_LIST | tr , ' ' | wc -w`
num_box_slaves=`expr $total_num_slaves - $num_cerberus_slaves`
slave_info_array=$FUSION_SLAVE_LIST
SYNC_PORT=31415
SYNC_SLAVE_LIST=`echo $FUSION_SLAVE_LIST | sed -e "s/:[0-9]\+/:$SYNC_PORT/g"`
DMS_TC_PORT=4242
DMS_NTP_PORT=123
DMS_HTTP_PORT=1234
DMS_HNTEST=1024:65535
DMS_PORT_MAPPING=49501:49516
node_info_array=http://$FUSION_DMS_MASTER_NODE_IP:$SYNC_PORT,$SYNC_SLAVE_LIST
echo "node_info_array: $node_info_array"
get_node_type_ip() {
    _node_type=$1
    _rvariable=$2

    eval "_node_number=\$DMS_NODE_$_node_type"

    if [[ "$_node_number" == "" ]]; then
    echo "warning - trying to get unknown node type $_node_type for topology $topology"
    return
    #fail_initialization
    fi
    _addr=`echo $node_info_array | cut -f $_node_number -d , | sed -e 's#http://##' -e 's#:.*##'`
    eval "$_rvariable=$_addr"
}
if [[ "$topology" == "IPCLIENT-GATEWAY" ]]; then
    echo "### warning -- IPCLIENT-GATEWAY topology not completely supported in CI.  Please contact product team"
fi

# note -- until CI/DMS v2 comes along (or a separate mantis is
# raised), the full set of these values will only be available on the
# DMS_MASTER node -- on the slave nodes, only the DMS_MASTER's IP will
# be available (whatever role it has)

get_node_type_ip GATEWAY DMS_GATEWAY_IP
get_node_type_ip IPCLIENT DMS_IPCLIENT_IP
get_node_type_ip PVR DMS_PVR_IP
get_node_type_ip ZAPPER DMS_ZAPPER_IP
echo "got GATEWAY_IP of $DMS_GATEWAY_IP"
echo "got IPCLIENT_IP of $DMS_IPCLIENT_IP"
echo "got PVR_IP of $DMS_PVR_IP"
echo "got ZAPPER_IP of $DMS_ZAPPER_IP"
echo "DMS_NODE_TYPE = $DMS_NODE_TYPE"

extract_index() {
    # given a string representing an array, its separator, and a (1-based) index to extract, place it in the specified variable
    _array_string=$1
    _array_sep=$2
    _index=$3
    _variable=$4

    _outval=`echo $_array_string | cut -f $_index "-d$_array_sep"`
    eval "$_variable='$_outval'"
}
extract_range() {
    # given a string representing an array, its separator, and a (1-based) index to extract, place it in the specified variable
    _array_string=$1
    _array_sep=$2
    _start_index=$3
    _stop_index=$4
    _variable=$5

    _outval=`echo $_array_string | cut -f $_start_index-$_stop_index "-d$_array_sep"`
    eval "$_variable='$_outval'"
}

get_slave_address_and_port() {
    _index=$1
    _address_variable=$2
    _port_variable=$3

    extract_index $slave_info_array , $_index _slave_info
    _server_address=`echo $_slave_info | sed 's#http://##' | sed 's#:.*##'`
    _server_port=`echo $_slave_info | sed -e 's#.*:\([0-9][0-9]*\).*#\1#'`
    eval "$_address_variable=$_server_address"
    eval "$_port_variable=$_server_port"
}


echo cerberussim is $cerberussim

get_cerberus_info() {
   _index=$1
   _address_var=$2
   _port_var=$3
   echo "***************************************************************"
   echo "cerberus simulator $_index $_address_var $_port_var"
   echo "***************************************************************"
   get_slave_address_and_port `expr $_index + $num_box_slaves` $_address_var $_port_var
}

if ( echo $cerberussim | grep -q -i cmdc )
then
    echo "***************************************************************"
    echo "cmdc cerberus simulator"
    echo "***************************************************************"
        cmdc_sim_number=`echo $cerberussim | tr , '\n' | grep -n -i cmdc | cut -f 1 -d:`
    get_slave_address_and_port $cmdc_sim_number FUSION_CMDC_SERVER_ADDRESS FUSION_CMDC_SERVER_SOAP_PORT
        FUSION_CMDC_SERVER_PORT=$(($FUSION_CMDC_SERVER_SOAP_PORT + 1))
    #cmdc_slave_info=${slave_info_array[$cmdc_sim_number]}
    #FUSION_CMDC_SERVER_ADDRESS=`echo $cmdc_slave_info | sed 's#http://##' | sed 's#:.*##'`
    #FUSION_CMDC_SERVER_PORT=`echo $cmdc_slave_info | sed -e 's#.*:\([0-9][0-9]*\).*#\1#'`
        echo dms_startup: FUSION_CMDC_SERVER_ADDRESS is $FUSION_CMDC_SERVER_ADDRESS FUSION_CMDC_SERVER_PORT is $FUSION_CMDC_SERVER_PORT FUSION_CMDC_SERVER_SOAP_PORT is $FUSION_CMDC_SERVER_SOAP_PORT

    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg CMDC CMDC_SERVER $FUSION_CMDC_SERVER_ADDRESS:$FUSION_CMDC_SERVER_PORT

fi

# Post-process region-specific configuration for CMDC.
if [ "$FUSION_CMDC_REGION" != "" -a "echo $requires_data|grep -q "CMDC"" -a "$nocmdc" = "false" ]
then
    echo "Overriding CMDC simulator address in spm.cfg"
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg CMDC CMDC_SERVER $FUSION_CMDC_SERVER_ADDRESS:$FUSION_CMDC_SERVER_PORT
fi

if [ "$FUSION_CMDC_REGION" != "" -a "echo $requires_data|grep -q "CMDCv2"" -a "$nocmdc" = "false" ]
then
    echo "Overriding CMDC simulator address in spm.cfg"
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg CMDC CMDC_SERVER $FUSION_CMDC_SERVER_ADDRESS:$FUSION_CMDC_SERVER_PORT
fi

# handle VOD via "cerberus" -- this is temporary, until the CIDMSV2 interface gets delivered
if ( echo $cerberussim | grep -q -i vod )
then
    echo "***************************************************************"
    echo "vod simulator via cerberus interface"
    echo "***************************************************************"
    vod_cerb_sim_number=`echo $cerberussim | tr , '\n' | grep -n -i vod | cut -f 1 -d:`
    vod_sim_number=$(($vod_cerb_sim_number + $num_box_slaves))
    echo "vod_cerb_sim_number is $vod_cerb_sim_number num_box_slaves is $num_box_slaves vod_sim_number is $vod_sim_number"
    get_slave_address_and_port $vod_sim_number FUSION_VOD_IP FUSION_VOD_CONTROL_PORT
    FUSION_VOD_SRM_PORT=$(($FUSION_VOD_CONTROL_PORT + 1))
    FUSION_VOD_VOD_PUMP_PORT=$(($FUSION_VOD_CONTROL_PORT + 2))

    echo dms_startup: FUSION_VOD_IP is $FUSION_VOD_IP FUSION_VOD_CONTROL_PORT is $FUSION_VOD_CONTROL_PORT FUSION_SRM_PORT is $FUSION_VOD_SRM_PORT   FUSION_VOD_VOD_PUMP_PORT is $FUSION_VOD_VOD_PUMP_PORT  
    
    if [ `expr match "$PROJECT" UPC` -gt 0 ]; then
      /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_SERVER_URI $FUSION_VOD_IP:$FUSION_VOD_SRM_PORT
    else
      /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_SERVER_URI $FUSION_VOD_IP
    fi
    /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_ISA_GW_SERVER_URI $FUSION_VOD_IP
    /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_ISA_SERVICE_SERVER_URI $FUSION_VOD_IP
    /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_ISA_VBO_SERVER_URI $FUSION_VOD_IP

      # note - if the following project-specific values ever become *unsafe* for the other projects, we will need to rethink this:
      # cogeco needs this (but safe in UPC too)
    /NDS/bin/FusionConfigPatch bsysconfig.bin vrm.cfg VOD_SSP SEND_PORT $FUSION_VOD_SRM_PORT
    /NDS/bin/FusionConfigPatch bsysconfig.bin vrm.cfg VOD_SSP RECV_PORT $FUSION_VOD_SRM_PORT
fi


# handle VOD via "cerberus" -- this is temporary, until the CIDMSV2 interface gets delivered
if ( echo $cerberussim | grep -q -i vod )
then
    echo "***************************************************************"
    echo "vod simulator via cerberus interface"
    echo "***************************************************************"
    vod_cerb_sim_number=`echo $cerberussim | tr , '\n' | grep -n -i vod | cut -f 1 -d:`
    vod_sim_number=$(($vod_cerb_sim_number + $num_box_slaves))
    echo "vod_cerb_sim_number is $vod_cerb_sim_number num_box_slaves is $num_box_slaves vod_sim_number is $vod_sim_number"
    get_slave_address_and_port $vod_sim_number FUSION_VOD_IP FUSION_VOD_CONTROL_PORT
    FUSION_VOD_SRM_PORT=$(($FUSION_VOD_CONTROL_PORT + 1))
    FUSION_VOD_VOD_PUMP_PORT=$(($FUSION_VOD_CONTROL_PORT + 2))

    echo dms_startup: FUSION_VOD_IP is $FUSION_VOD_IP FUSION_VOD_CONTROL_PORT is $FUSION_VOD_CONTROL_PORT FUSION_SRM_PORT is $FUSION_VOD_SRM_PORT   FUSION_VOD_VOD_PUMP_PORT is $FUSION_VOD_VOD_PUMP_PORT  
    
    if [ `expr match "$PROJECT" UPC` -gt 0 ]; then
      /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_SERVER_URI $FUSION_VOD_IP:$FUSION_VOD_SRM_PORT
    else
      /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_SERVER_URI $FUSION_VOD_IP
    fi
    /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_ISA_GW_SERVER_URI $FUSION_VOD_IP
    /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_ISA_SERVICE_SERVER_URI $FUSION_VOD_IP
    /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_ISA_VBO_SERVER_URI $FUSION_VOD_IP

      # note - if the following project-specific values ever become *unsafe* for the other projects, we will need to rethink this:
      # cogeco needs this (but safe in UPC too)
    /NDS/bin/FusionConfigPatch bsysconfig.bin vrm.cfg VOD_SSP SEND_PORT $FUSION_VOD_SRM_PORT
    /NDS/bin/FusionConfigPatch bsysconfig.bin vrm.cfg VOD_SSP RECV_PORT $FUSION_VOD_SRM_PORT
fi


# handle VOD via "cerberus" -- this is temporary, until the CIDMSV2 interface gets delivered
if ( echo $cerberussim | grep -q -i vod )
then
    echo "***************************************************************"
    echo "vod simulator via cerberus interface"
    echo "***************************************************************"
    vod_cerb_sim_number=`echo $cerberussim | tr , '\n' | grep -n -i vod | cut -f 1 -d:`
    vod_sim_number=$(($vod_cerb_sim_number + $num_box_slaves))
    echo "vod_cerb_sim_number is $vod_cerb_sim_number num_box_slaves is $num_box_slaves vod_sim_number is $vod_sim_number"
    get_slave_address_and_port $vod_sim_number FUSION_VOD_IP FUSION_VOD_CONTROL_PORT
    FUSION_VOD_SRM_PORT=$(($FUSION_VOD_CONTROL_PORT + 1))
    FUSION_VOD_VOD_PUMP_PORT=$(($FUSION_VOD_CONTROL_PORT + 2))

    echo dms_startup: FUSION_VOD_IP is $FUSION_VOD_IP FUSION_VOD_CONTROL_PORT is $FUSION_VOD_CONTROL_PORT FUSION_SRM_PORT is $FUSION_VOD_SRM_PORT   FUSION_VOD_VOD_PUMP_PORT is $FUSION_VOD_VOD_PUMP_PORT  
    
    if [ `expr match "$PROJECT" UPC` -gt 0 ]; then
      /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_SERVER_URI rtsp://$FUSION_VOD_IP:$FUSION_VOD_SRM_PORT
    else
      /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_SERVER_URI $FUSION_VOD_IP
    fi
    /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_ISA_GW_SERVER_URI $FUSION_VOD_IP
    /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_ISA_SERVICE_SERVER_URI $FUSION_VOD_IP
    /NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg TEST_PS_DATA TEST_VOD_ISA_VBO_SERVER_URI $FUSION_VOD_IP

      # note - if the following project-specific values ever become *unsafe* for the other projects, we will need to rethink this:
      # cogeco needs this (but safe in UPC too)
    /NDS/bin/FusionConfigPatch bsysconfig.bin vrm.cfg VOD_SSP SEND_PORT $FUSION_VOD_SRM_PORT
    /NDS/bin/FusionConfigPatch bsysconfig.bin vrm.cfg VOD_SSP RECV_PORT $FUSION_VOD_SRM_PORT
fi


# Post-process configuration for SGW URL.
#This is a temp solution. The correct one should consider the possible change of the protocol (e.g. http -> https) or the target (DRMS).
if [ "$FUSION_SGW_SERVER_ADDRESS" != "" -a "$FUSION_SGW_SERVER_PORT" != "" ]
then
    echo "Overriding SGW address in spm.cfg"
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg AUTHENT SGW_SERVER_URI "http://$FUSION_SGW_SERVER_ADDRESS:$FUSION_SGW_SERVER_PORT/DRMS"
#<MSL>
else
	echo "Assuming a local STB (not in CI); forcibly setting the SGW server to http://10.43.49.29:5004/DRMS"
	$loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg AUTHENT SGW_SERVER_URI "http://10.43.49.29:5004/DRMS" #CI SGW
	echo "This might fail if the STB does not support a SGW and therefore does not include SGW_SERVER_URI in [AUTHENT]. That's OK."
#</MSL>
fi

# Post-process configuration of the VGV registration port, e.g. to the SGW simulator port
if [ "$FUSION_VGS_REGISTRATION_PORT" != "" -a "${FUSION_VGS_REGISTRATION_PORT:0:1}" != '$' ]
then
    echo "Overriding VGS registration port in vgv.cfg"
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin vgv.cfg VGS VGS_REGISTRATION_PORT "$FUSION_VGS_REGISTRATION_PORT"
fi

# Post-process region-specific configuration for PS SERVER URL.
if [ "$FUSION_PS_SERVER_ADDRESS" != "" -a "$FUSION_PS_SERVER_PORT" != "" -a "$FUSION_PS_SERVER_ADDRESS" != "$" -a "$FUSION_PS_SERVER_PORT" != "$" -a "$requires_data" != "DMZ_UPC" -a "$requires_data" != "DMS_UPC_PS_NEW_ADD_FOR_RESET" ] 
then
    echo "Overriding PS Server address in spm.cfg"
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg TEST_PS_DATA TEST_PS_SERVER_URI http://$FUSION_PS_SERVER_ADDRESS:$FUSION_PS_SERVER_PORT/
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg TEST_PS_DATA USE_TEST_VALUES TRUE
fi

# Post-process region-specific configuration for TMS Server URL.
echo "REQUIRES:$requires_data"
if (!(echo $requires_data|grep -q "TMS_SIMULATOR"))
then
echo "TMS_SERVER"
    if [ "$FUSION_TMS_SERVER_ADDRESS" != "" -a "$FUSION_TMS_SERVER_PORT" != "" -a "$FUSION_TMS_SERVER_ADDRESS" != "$" -a "$FUSION_TMS_SERVER_PORT" != "$" -a "$requires_data" != "DMZ_UPC" ]
    then
        echo "Overriding TMS Server address in spm.cfg"
        $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg TEST_PS_DATA TEST_TMS_SERVER_URI http://$FUSION_TMS_SERVER_ADDRESS:$FUSION_TMS_SERVER_PORT
        $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg TEST_PS_DATA USE_TEST_VALUES TRUE
    fi
fi

# Post-process region-specific configuration for TMS Simulator URL.
if (echo $requires_data|grep -q "TMS_SIMULATOR")
then
echo "TMS_SIM"
    if [ "$FUSION_TMS_SIM_ADDRESS" != "" -a "$FUSION_TMS_SIM_PORT" != "" -a "$FUSION_TMS_SIM_ADDRESS" != "$" -a "$FUSION_TMS_SIM_PORT" != "$" -a "$requires_data" != "DMZ_UPC" ]
    then
        echo "Overriding TMS Simulator address in spm.cfg"
        $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg TEST_PS_DATA TEST_TMS_SERVER_URI http://$FUSION_TMS_SIM_ADDRESS:$FUSION_TMS_SIM_PORT
        $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg TEST_PS_DATA USE_TEST_VALUES TRUE
    fi
fi

# Post-process region-specific configuration for SDMS URL.
if (( echo $cerberussim | grep -q -i cmdc ) && (echo " $requires_data " | grep -q " SDMS "))
then
    echo "Overriding SDMS address in spm.cfg"
    
    if [ "$FUSION_IS_MASTER" == "TRUE" ]
    then
        get_slave_address_and_port 2 FUSION_SDMS_SERVER_ADDRESS FUSION_SDMS_SERVER_SOAP_PORT
                FUSION_SDMS_SERVER_PORT=$(($FUSION_SDMS_SERVER_SOAP_PORT + 1))
       echo dms_startup: SDMS server address is $FUSION_SDMS_SERVER_ADDRESS SDMS server port is $FUSION_SDMS_SERVER_PORT

        $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg TEST_PS_DATA TEST_SDMS_SERVER_URI http://$FUSION_SDMS_SERVER_ADDRESS:$FUSION_SDMS_SERVER_PORT
    fi

    if [ "$FUSION_IS_MASTER" == "FALSE" ]
    then
        echo dms_startup: SDMS server address is $FUSION_CMDC_SERVER_ADDRESS SDMS server port is $FUSION_CMDC_SERVER_PORT
    
        $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg TEST_PS_DATA TEST_SDMS_SERVER_URI http://$FUSION_CMDC_SERVER_ADDRESS:$FUSION_CMDC_SERVER_PORT
        fi
fi

# Post-process AMS proxy URL for SPM.
if [ "$FUSION_AMS_PROXY_URL" != "" ]
then
    echo "Overriding AMS Server URI in spm.cfg with $FUSION_AMS_PROXY_URL"
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg PS AMS_SERVER_URI $FUSION_AMS_PROXY_URL
fi

# Post-process PPS server URL for SPM.
if [ "$FUSION_PPS_SERVER_ADDRESS" != "" ]
then
    echo "Overriding  Server URI in spm.cfg"
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg PS PPS_SERVER_URI http://$FUSION_PPS_SERVER_ADDRESS:$FUSION_PPS_SERVER_PORT
fi

# Post-process fusion house fold id for SPM.
if [ "$FUSION_HOUSE_HOLD_ID" != "" ]
then
    echo "Overriding  household id in spm.cfg"
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg CMDC HOUSEHOLD_ID $FUSION_HOUSE_HOLD_ID
fi

# Check if we need to use a local WSP simulator instance.
if [ -n "${FUSION_HOUSE_HOLD_ID}" ]
then
    mkdir -p /tmp/dms
    echo "[FUSION_PPS]" > /tmp/dms/DMS_PPS.dat
    echo "HOUSE_HOLD_ID=\"${FUSION_HOUSE_HOLD_ID}\"" >> /tmp/dms/DMS_PPS.dat
    echo >> /tmp/dms/DMS_PPS.dat
fi

# Post-process region-specific configuration for NTP.
if [ "$FUSION_NTP_SERVER_NAME" != "" ]
then
    # updating spm.cfg file
    echo "Overriding NTP Server IP address in spm.cfg"
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin spm.cfg NTP_TIME PRIMARY_URI $FUSION_NTP_SERVER_NAME

    # updating dms_ntp.dat file with NTP ip address
    rm -f /NDS/test_data_files/dms_ntp.dat
    echo "Overriding NTP Server IP address in /NDS/test_data_files/dms_ntp.dat"
    echo "[NTP]" > /NDS/test_data_files/dms_ntp.dat
    echo "FUSION_NTP_SERVER_NAME=\"$FUSION_NTP_SERVER_NAME\"" >> /NDS/test_data_files/dms_ntp.dat
fi

# Post-process region-specific configuration for OTT.
rm -f /NDS/test_data_files/dms_ott_abr.dat
if [ "$FUSION_OTT_ABR_IP" != "" ]
then
    echo "Overriding address in /NDS/test_data_files/dms_ott_abr.dat"
    echo "[OTT_ABR]" > /NDS/test_data_files/dms_ott_abr.dat
    echo "FUSION_OTT_ABR_IP=\"$FUSION_OTT_ABR_IP\"" >> /NDS/test_data_files/dms_ott_abr.dat
fi

#<MSL>
# Update the OTT/ABR paths
if [ "$FUSION_OTT_ABR_IP" != "" ]; then
	echo "Setting OTT ABR server address to $FUSION_OTT_ABR_IP"
	$loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin msl_streams.cfg MSL_OTT_ABR MSL_OTT_ABR_IP $FUSION_OTT_ABR_IP
fi

# Update Labrat for CI [odds are that manual runs were compiled with --client=X which selects the correct names already]
if [[ "x$FUSION_HN_NODE_NUMBER" != "x" ]]
then
	case "$FUSION_HN_NODE_NUMBER" in
		"1" )
			# Nothing to do; the default value is the gateway's value
			;;
		"2" )
			$loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin labrat.cfg LABRAT NAME_CA_PROCESS C1_CA
			$loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin labrat.cfg LABRAT NAME_MW_PROCESS C1_MW
			;;
		"3" )
			$loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin labrat.cfg LABRAT NAME_CA_PROCESS C2_CA
			$loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin labrat.cfg LABRAT NAME_MW_PROCESS C2_MW
			;;
		"*" )
			echo "Unknown FUSION_HN_NODE_NUMBER $FUSION_HN_NODE_NUMBER!"
			;;
	esac
fi

#</MSL>

# Post-process simulator information for PDL Simulator tests
if [ "$FUSION_PDL_SIM_IP" != "" ]
then
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin oigcsimulator.cfg OIG_SIMULATOR_SERVER IP $FUSION_PDL_SIM_IP
    $loader /NDS/bin/FusionConfigPatch$shared_extension bsysconfig.bin oigcsimulator.cfg OIG_SIMULATOR_SERVER PORT $FUSION_PDL_SIM_PORT
fi

# Set up DMS home networking if necessary.
if [ -n "$FUSION_SLAVE_LIST" -o -n "${FUSION_IS_MASTER}" ]
then
    /host/set_test_network.sh --master "${FUSION_IS_MASTER}" --slaves "${FUSION_SLAVE_LIST}" --port "${FUSION_SLAVE_SOAP_PORT}"
fi

# Check if we need to use a local WSP simulator instance.
if [ -n "${FUSION_WSP_URL}" ]
then
    mkdir -p /tmp/dms
    echo "[FUSION_WSP]" > /tmp/dms/DMS_WSP.dat
    echo "URL=\"${FUSION_WSP_URL}\"" >> /tmp/dms/DMS_WSP.dat
    echo >> /tmp/dms/DMS_WSP.dat
fi

# Create the CI callback interface file.

rm -f /NDS/dms_ci_callback.dat
if [ "$DMS_CI_CALLBACK_ADDRESS" != "" -a "$DMS_CI_CALLBACK_PORT" != "" ]
then
    echo "[DMS_CI_CALLBACK]" >> /NDS/dms_ci_callback.dat
    echo "IP_ADDRESS=\"$DMS_CI_CALLBACK_ADDRESS\"" >> /NDS/dms_ci_callback.dat
    echo "IP_PORT=$DMS_CI_CALLBACK_PORT" >> /NDS/dms_ci_callback.dat

    echo "Setting CI callback interface to ${DMS_CI_CALLBACK_ADDRESS}:${DMS_CI_CALLBACK_PORT}"
else
    echo "Not setting CI callback interface"
fi

if [ ]; then # <DMS>
# Get pre-script.
get_value ${INI_PATH}${ini_file} "DMS_TEST" "pre-script" "prescript"
if [ "$prescript" != "" ]
then
    echo "***************************************************************"
    echo "Running pre-script '$prescript'."
    echo "***************************************************************"
    eval $prescript
fi
fi # </DMS>

cd $saved_current_dir

# generate a config txt file
$loader /NDS/bin/FusionConfigDump$shared_extension /NDS/config/bsysconfig.bin > /host/fs/NDS/results/bsysconfig.txt

################################################################################
# End of configuration file setup.
################################################################################

# Create the AVDS address and port.

if [ "$DMS_AVDS_ADDRESS" != "" -a "$DMS_AVDS_PORT" != "" ]
then
    echo "[DMS_AVDS_INTERFACE]" >> /NDS/dms_ci_callback.dat
    echo "AVDS_IP_ADDRESS=\"$DMS_AVDS_ADDRESS\"" >> /NDS/dms_ci_callback.dat
    echo "AVDS_IP_PORT=$DMS_AVDS_PORT" >> /NDS/dms_ci_callback.dat

    echo "Setting AVDS interface to ${DMS_AVDS_ADDRESS}:${DMS_AVDS_PORT}"
else
    echo "Not setting AVDS interface"
fi

# Create the BARB_LOGGER address and port.

if [ "$DMS_BARB_LOGGER_ADDRESS" != "" -a "$DMS_BARB_LOGGER_PORT" != "" ]
then
    echo "[DMS_BARB_LOGGER_INTERFACE]" >> /NDS/dms_ci_callback.dat
    echo "BARB_LOGGER_IP_ADDRESS=\"$DMS_BARB_LOGGER_ADDRESS\"" >> /NDS/dms_ci_callback.dat
    echo "BARB_LOGGER_IP_PORT=$DMS_BARB_LOGGER_PORT" >> /NDS/dms_ci_callback.dat

    echo "Setting BARB_LOGGER interface to ${DMS_BARB_LOGGER_ADDRESS}:${DMS_BARB_LOGGER_PORT}"
else
    echo "Not setting BARB_LOGGER interface"
fi

# Migration disk copy
if [ "$format" = "true" ]
then
    if [ "$migration_disk" != "" ]
    then

        echo "CI_CHECKPOINT EXPECT REBOOT"

        echo "#####################################"
        echo "### Creating migration disk... from $migration_disk###"
        echo "#####################################"
        if [ "$TARGET" = "skpd-ams0102" ]
        then
            /host/create_migration_disk_ams0102.sh $migration_disk $migration_dir
        else
            /host/create_migration_disk.sh $migration_disk $migration_dir
        fi
    fi
    if [ "$TARGET" = "pmpv-pac0601" ] && [ "$1" = "DMS_1155_1" ]
    then
        /host/create_migration_disk_pac0601.sh
    fi
fi




##################################
# This next block is our first attempt at adding routes to support removal of the default gw
# when NCM starts up - and is intended to ensure the MW still works effectively in the test
# environment
##################################
# NOTE: IPv6 is not yet supported.
##################################

################################################################################################################
# NOTE: For cogeco we have two routes for eth0 & eth1 we need to remove eth1 route why because NFS in on eth0
################################################################################################################

route del default eth1;
echo" eth1 route is deleted"
    
ROUTE_CMD=`which route`
MOUNT_CMD=`which mount`
if [ -z "$ROUTE_CMD" ]; then
  ROUTE_CMD=route
fi
if [ -z "$MOUNT_CMD" ]; then
  MOUNT_CMD=mount
fi 
#Retrieve the default interface.
DEFAULT_INTERFACE=`route -n | grep ^0.0.0.0 | sed 's/.* \([a-zA-Z0-9]*\)$/\1/'`
#Retrieve the default gateway.
LOCAL_IPV4_ADDR=`ifconfig ${DEFAULT_INTERFACE}| sed -n '/inet / s/^.*addr:\([0-9.]*\) *Bcast.*/\1/p'`
IPV4_NETMASK=`ifconfig ${DEFAULT_INTERFACE}| sed -n '/inet / s/^.*Mask:\(.*\)$/\1/p'`
echo "The STB address on ${DEFAULT_INTERFACE} is : ${LOCAL_IPV4_ADDR} netmask ${IPV4_NETMASK}"
DEFAULT_IPV4_GATEWAY=`${ROUTE_CMD} -n | grep ^0.0.0.0 | sed -e 's/^0.0.0.0[ ]\+\([^ ]\+\)[ ]\+.*/\1/'`

#added to overwrite CPE real IP  in NGI json file which is hard coded
sed -e "s/10.201.76.198/$LOCAL_IPV4_ADDR/g" < /NDS/config/ngi_wanipconnection.json > /tmp/ngi_wanipconnection.json
mv -f /tmp/ngi_wanipconnection.json /NDS/config/ngi_wanipconnection.json

if [ "${DEFAULT_IPV4_GATEWAY}" != "" ]
then

    # Manage all NFS mounts over IP.  Have to look for hostname in address as well as the IP address (just in case)
    echo "***************************************************************"
    echo "Going to add host routes for each NFS servers via ${DEFAULT_IPV4_GATEWAY}."
    echo "***************************************************************"
    for mount_ipv4_addr in `${MOUNT_CMD} | grep addr= | sed -e 's/.*addr=\([0-9\.a-zA-Z]\+\))/\1/g'|uniq`
    do
        add_host_route_if_needed $LOCAL_IPV4_ADDR $IPV4_NETMASK $DEFAULT_IPV4_GATEWAY ${ROUTE_CMD} ${mount_ipv4_addr} "Add a route for NFS mount: "
    done

    # Manage the DIAG_OUTPUT if IP is used.  Straightforward . . .
    DIAG_DEST=`echo "${DMS_DIAG_OUTPUT}"|cut -f 1 -d':'`
    if [ "${DIAG_DEST}" == "udp" -o "${DIAG_DEST}" == "tcp" ]
    then
        DIAG_IPV4_ADDR=`echo "${DMS_DIAG_OUTPUT}"|cut -f 2 -d':'`
        echo "***************************************************************"
        echo "Going to add host routes for DIAG server via ${DEFAULT_IPV4_GATEWAY}."
        echo "***************************************************************"
        add_host_route_if_needed $LOCAL_IPV4_ADDR $IPV4_NETMASK $DEFAULT_IPV4_GATEWAY $ROUTE_CMD ${DIAG_IPV4_ADDR} "Add a route for DIAG: "
    fi

    # DMS_CI_CALLBACK_ADDRESS
    if [ "${DMS_CI_CALLBACK_ADDRESS}" != "" ]
    then
        echo "***************************************************************"
        echo "Going to add host routes for DMS CI CALLBACK via ${DEFAULT_IPV4_GATEWAY}."
        echo "***************************************************************"
        add_host_route_if_needed $LOCAL_IPV4_ADDR $IPV4_NETMASK $DEFAULT_IPV4_GATEWAY $ROUTE_CMD ${DMS_CI_CALLBACK_ADDRESS} "Add a route for DMS_CI_CALLBACK_ADDRESS: "
    fi

    # DMS_AVDS_ADDRESS
    if [ "${DMS_AVDS_ADDRESS}" != "" ]
    then
        echo "***************************************************************"
        echo "Going to add host routes for DMS AVDS via ${DEFAULT_IPV4_GATEWAY}."
        echo "***************************************************************"
        add_host_route_if_needed $LOCAL_IPV4_ADDR $IPV4_NETMASK $DEFAULT_IPV4_GATEWAY $ROUTE_CMD ${DMS_AVDS_ADDRESS} "Add a route for DMS_AVDS_ADDRESS: "
    fi

    # Telnet over TCPIPv4 (on Product Platforms)
    echo "/proc/net/tcp"
    if [ -e "/proc/net/tcp" ]
    then
        for hex_telnet_addr in `awk -F ' '  'NR != 1 {printf $2 " " $3 "\n"}' /proc/net/tcp | grep ':0017' | grep -v ':0000' | awk -F ' ' '{printf $2 "\n"}' | cut -f 1 -d':'`
        do
            echo "ip_address="
            ip_address=`echo $hex_telnet_addr | awk '{FS=""; printf "%d.%d.%d.%d","0x"$7$8,"0x"$5$6,"0x"$3$4,"0x"$1$2}' -`
            echo "***************************************************************"
            echo "Going to add host routes for telnet peer via ${DEFAULT_IPV4_GATEWAY}."
            echo "***************************************************************"
  	     echo "add_host_route_if_needed"
            add_host_route_if_needed $LOCAL_IPV4_ADDR $IPV4_NETMASK $DEFAULT_IPV4_GATEWAY $ROUTE_CMD ${ip_address} "Add a route for Telnet over TCPIP: "
        done
    fi

   # Telnet over TCPIPv6 (on Product Platforms)
    echo "/proc/net/tcp6"
    if [ -e "/proc/net/tcp6" ]
    then
        for hex_telnet_addr in `awk -F ' '  'NR != 1 {printf $2 " " $3 "\n"}' /proc/net/tcp6 | grep ':0017' | grep -v ':0000' | awk -F ' ' '{printf substr($2,25,8) "\n"}' | cut -f 1 -d':'`
        do
            echo "ip_address="
            ip_address=`echo $hex_telnet_addr | awk '{FS=""; printf "%d.%d.%d.%d","0x"$7$8,"0x"$5$6,"0x"$3$4,"0x"$1$2}' -`
            echo "***************************************************************"
            echo "Going to add host routes for telnet peer via ${DEFAULT_IPV4_GATEWAY}."
            echo "***************************************************************"
	     echo "add_host_route_if_needed"
            add_host_route_if_needed $LOCAL_IPV4_ADDR $IPV4_NETMASK $DEFAULT_IPV4_GATEWAY $ROUTE_CMD ${ip_address} "Add a route for Telnet over TCPIP: "
        done
    fi

    if [ "$FUSION_TARGET" = "cgip-arr0201" ]; then
	echo route del default
  	route del default
    fi
    echo "***************************************************************"
    echo " IPv4 routing table"
    echo "***************************************************************"
    ${ROUTE_CMD}
    echo "***************************************************************"
fi

OPEN_FIREWALL_PORT_SCRIPT=/host/drivers/open_firewall_port.sh
open_firewall_port() {
    echo $OPEN_FIREWALL_PORT_SCRIPT $1 $2
    $OPEN_FIREWALL_PORT_SCRIPT $1 $2
}

# open up firewall ports if the open_firewall_port.sh script is available
if [ -f $OPEN_FIREWALL_PORT_SCRIPT ]; then
   if [[ "$is_sync_slave" = "TRUE" ]]; then
      open_firewall_port tcp $SYNC_PORT
   fi
   if [[ "$FUSION_SLAVE_SOAP_PORT" != "" ]]; then
      open_firewall_port tcp $FUSION_SLAVE_SOAP_PORT
   fi
   open_firewall_port udp $DMS_TC_PORT

   # MSCQ1246054 ([UPC] Open port udp 123 for UPC box to box)

   # Note -- it seems the following two lines should be taken care of
   # by the MW, not the test harness, as they affect MW functioning
   # not test harness functioning.  Either the platform itself, or
   # perhaps even better via a "FIREWALL_HELPER" API that the MW can
   # call

   open_firewall_port udp $DMS_NTP_PORT
   #MSCQ01259248 Open port tcp 1234 for http connection between Gateway and IP Client
   open_firewall_port tcp $DMS_HTTP_PORT
   open_firewall_port tcp $DMS_HNTEST

   # MSCQ 1511139 : For DMS, we open ports pool of NCM port mapping
   open_firewall_port tcp $DMS_PORT_MAPPING
   open_firewall_port udp $DMS_PORT_MAPPING

   #<MSL>
	for port in 30000 30001 30002 30003 30004 30005;do
		echo "opening port $port in firewall..."
		open_firewall_port udp $port
	done
	# port for pushy
	open_firewall_port tcp 10101
    # port for RPyC (not used; we use pushy instead)
    # open_firewall_port tcp 18812
   #</MSL>
fi

if [ $is_xbmc_needed = true ]
then
    # Launch binary that will call XH_Init XBMC helper function (make this call blocking)
    /NDS/xbmc/xbmc_helper_tool.bin
fi

#  Retrieve EMM Data, if requested (Requires EMMs) from CI.

if (echo $requires_data|grep -q "EMM_INJECT")
then
    echo "EMM Injection required for test"

    # FUSION_CI_JOB_ID is optional but must be blank if not being used
    if [ "$FUSION_CI_JOB_ID" = "" -o "$FUSION_CI_JOB_ID" = "$" ]
    then
        echo "###INFO: FUSION_CI_JOB_ID is not set or is the default. This should be set when running in CI###"
        echo "###Using empty FUSION_CI_JOB_ID.###"
        FUSION_CI_JOB_ID=""
    fi

    # Generate a BLOB file containing any EMMs to be injected.
    get_value ${INI_PATH}${ini_file} "DMS_TEST" "emm-list" "emm_dat_file"
    if [ -n "${emm_dat_file}" ]
    then
        echo "Generating EMMs listed in $emm_dat_file..."
        /host/dms_generate_emms.sh $emm_dat_file $PROJECT $test_run $FUSION_CARD_ID $FUSION_CI_JOBSERVER_IP $FUSION_CI_JOB_ID
        if [ $? -ne 0 ]
        then
            echo "Failed to generate EMM data as dms_generate_emms.sh failed. Check the log history for more details."
            fail_initialization
        fi
    else
        echo "EMM test data file (${emm_dat_file}) not found. Check emm-list= in the test .ini file."
        fail_initialization
    fi
else
    echo "EMM Injection not required"
fi

# Synchronise the stream, if requested (this binary currently reads the
# stream window from the test data file, but this will shortly be moved
# to the INI file.

if [ "$no_stream_sync" = "true" ]
then
    echo " #####   NO_STREAM_SYNC Selected "
elif [ "$networkFeed" = "NONE:" ]
then
    echo " #####   No network required by this test"
else

if [ ]; then # <DMS>
B2B_SYNC_TIMEOUT=$duration

## If this is a MASTER, ensure that the slaves are ready prior to stream-sync
    if [ "$is_sync_master" = "TRUE" ]; then
# send the "SYNC" messages to be sure all the slaves are up
    sync_slaves=`echo $node_info_array | cut -f $SYNC_SLAVE_NODES -d,`
    #extract_range $slave_info_array , 1 $num_box_slaves box_slaves
    #echo "num_box_slaves = $num_box_slaves"
    echo "node_info_array = " $node_info_array
    echo "SYNC_SLAVE_NODES = " $SYNC_SLAVE_NODES
    echo "SYNC_SLAVE_LIST = " $SYNC_SLAVE_LIST
    echo "FUSION_SLAVE_LIST = " $FUSION_SLAVE_LIST
    echo "sync_slaves = " $sync_slaves
    echo " ##### Sending SYNC to slaves"
    echo /host/send_to_all_slaves.sh SYNC ACK $B2B_SYNC_TIMEOUT $sync_slaves
    /host/send_to_all_slaves.sh SYNC ACK $B2B_SYNC_TIMEOUT $sync_slaves
    if [ $? != 0 ]; then
        echo "Failed to get ACK from slaves!  exiting test."
        fail_initialization
        exit 1
    fi
    fi

    echo "stream-sync-start=\"`clock_get_time`\"" >> $JOB_STATS_FILE
    if [ "$is_sync_slave" = "TRUE" ]; then
    echo " #####   Waiting for MASTER box to stream-sync "
    echo "Listening to port $SYNC_PORT"
    /NDS/bin/sync_b2b_slave $SYNC_PORT $B2B_SYNC_TIMEOUT
    streamSyncResult=$?
    echo " #####   sync rval: $streamSyncResult "
    else
    streamSyncResult=0
    echo " #####   network-feed : $networkFeed "
    echo " #####   stream-window-start : $streamWindowStart "
    echo " #####   stream-window-end : $streamWindowEnd "

    /NDS/bin/stream_sync_process $networkFeed $streamWindowStart $streamWindowEnd
    streamSyncResult=$?
    fi
    echo "stream-sync-end=\"`clock_get_time`\"" >> $JOB_STATS_FILE
    echo "stream-sync-result=\"$streamSyncResult\"" >> $JOB_STATS_FILE

    if [ $streamSyncResult != 0 ]
    then
        echo "StreamSync Process FAILED - exiting test."
    if [ "$is_sync_master" = "TRUE" ]; then
        /host/send_to_all_slaves.sh ABORT GONE 10 $sync_slaves
        # don't care about success here since we are already failing...
    fi
    fail_initialization
        exit 1
    fi

    if [ "$is_sync_master" = "TRUE" ]; then
    echo " ##### sending GO to slaves"
    /host/send_to_all_slaves.sh GO GONE 30 $sync_slaves
    if [ $? != 0 ]; then
        echo "Failed to get GONE from slaves!  exiting test."
        fail_initialization
        exit 1
    fi
    fi
fi
fi # </DMS>

#send this message so CI will start monitoring heart beats.
    echo "CI_CHECKPOINT HEARTBEAT ENABLED"

# Need to delete partitions for DMS_0457 to test partitioning & formatting disks

if [ "$testlist" = "457" ]
then
    echo "***************************************************************"
    echo " Going to delete partitions before running  $testlist "
    echo "***************************************************************"
    /host/dms_delete_partitions.sh
    echo "***************************************************************"
fi


# remove unneeded binaries to save ramdisk space
rm /NDS/bin/xml_to_per
#Removing config files after exporting to save ramdisk space
rm -rf $dst_dir/config/integration/dms $dst_dir/config/integration/components
rm -f /NDS/bin/xtvfs_format~ /NDS/bin/xtvfs_format.elf

#make /NDS readonly directory as it will be in ROM. Once MSCQ 00612286 is finished following line need to be uncommented.
chmod -R 550 /NDS
chown -R root.NDS_MW /NDS # NDS_MW comes from /etc/group

if [ ]; then # <DMS>
if [ "$TARGET" = "cgdv-sam0601" ] || [ "$TARGET" = "cgip-sam0601" ] || [ "$TARGET" = "cgdv-bcm0702" ] || [ "$TARGET" = "fufg-sam0602" ] || [ "$TARGET" = "cgip-arr0201" ] || [ "$TARGET" = "cggw-arr0101" ]
then

echo "IGD Process started"
echo $LOCAL_IPV4_ADDR

/NDS/bin/igd_process $LOCAL_IPV4_ADDR &

fi
fi # </DMS>

if [ "$norun" = "true" ]
then

    echo "***************************************************************"
    echo "No run specified for $testlist ($title)..."
    echo "type ./run.sh to continue (without monitoring)"
    echo "***************************************************************"

else

    if [ "$run_from_flash" = "true" ]
    then
        working_dir=/core_folder
        mkdir $working_dir
        mount -t jffs2 /dev/mtdblock8 $working_dir
        cp /root/run.sh $working_dir/
    else
        working_dir=/root
    fi

    # this is to support running F-Ready builds on set top boxes that may not have FLASH or NVRAM.  In these cases
    # we should create empty folders to be used for emulation purposes, on /tmp, and this should not have an impact
    # on any other builds.
    if [ -e "/tmp" ]
    then
        mkdir -p /tmp/flash
        mkdir -p /tmp/nvram
    fi

    cd $working_dir
    echo "scd-process-start=\"`clock_get_time`\"" >> $JOB_STATS_FILE
if [ ]; then # <DMS>
    ./run.sh &

    # CI doesn't support the %e yet
    echo "/host/core.%e.%p" > /proc/sys/kernel/core_pattern
    #echo "/host/core.%p" > /proc/sys/kernel/core_pattern
    /host/monitor_core_dumps.sh /host
fi # </DMS>
	#<MSL>
	ulimit -c unlimited

	# MSL Specific environment variables for CDI tracker. We can always set these, even if we're not running CDI Tracker
	export CDIT_PRINTF_IN_CONSOLE=1
	IP_ADDR="0.0.0.0"
	for IFCONFIG_PATH in /bin/ /sbin/ /usr/bin/ /usr/sbin/
	do
		if [ -x ${IFCONFIG_PATH}/ifconfig ]
		then
			IP_ADDR=`${IFCONFIG_PATH}/ifconfig | grep "inet addr" | head -n 1 | cut -d":" -f2 | cut -d" " -f1`
		fi
	done
	export CDIT_FILE=/host/cdit_log.${IP_ADDR}.txt

	# This replaces passing the group name as a command line parameter
	export CUNIT=$CUNIT_GROUP_NAME

	# The reason we need to cd to /NDS/bin instead of root is that we need the CWD 
	# to be at /NDS/bin where both the groups and suites directory are located.
	# otherwise, the are not found by the main() of MW_Process.
	cd /NDS/bin

	# make the node for the timedoctor
	mknod /dev/timedoctor c 10 63

	# Add the path to python
	if [ "x$LD_LIBRARY_PATH" == "x" ]
	then
		export LD_LIBRARY_PATH=/NDS/lib/
	else
		export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/NDS/lib/
	fi
	# Insert path to python before the other LD_LIBRARY_PATH entries if we have something in run.sh that will override the predefined LD_LIBRARY_PATH
	sed -i "s/LD_LIBRARY_PATH=/LD_LIBRARY_PATH=\/NDS\/lib\/:/" /root/run.sh

    echo "/host/core.%e.%p" > /proc/sys/kernel/core_pattern

	# If this is a standalone python test, run it now
	if [ -e /host/run_via_python.sh ]
	then
		chmod 777 /host/run_via_python.sh
		mv /host/run_via_python.sh /NDS/bin/
		/NDS/bin/run_via_python.sh > /host/fs/NDS/results/stb_python.txt 2>&1 &
		chmod 666 /host/fs/NDS/results/stb_python.txt
	fi

	/root/run.sh &
	/host/monitor_core_dumps_msl.sh /host
	#</MSL>

    /NDS/bin/change_parent_priority 20
    echo "Monitoring finished"
fi

# DO NOT ADD ANYTHING ELSE HERE, IT WILL NEVER RUN (run.sh does not exit).

# End of file.

