#!/bin/sh

#apparently the unified_startup script is doing shift on  the command line argument therefore we save the given arguments here.
#need to handle the general case of n arguments.

cpu_mon=""
CI=""
CUNIT_GROUP_NAME=""
GDB_PORT=50000

# Because we are running shift below (TBD if this is right, but it's what we're doing), we save the original parameters to pass to unified_start.sh
# If we ever add parameters to start.sh that cannot be passed to unified_startup.sh, we will need to build a specific string for unified_startup. But right now we don't.
ORIGINAL_PARAMS=$@

echo "ORIGINAL_PARAMS=${ORIGINAL_PARAMS}"

while [ $# -gt 0 ] ; do
    case $1 in
	cpu_mon)
		cpu_mon=$1
	    shift
	    ;;
	CUNIT=*)
	    CUNIT_GROUP_NAME=`echo $1 | sed 's|.*=\(.*\)|\1|g'`
	    echo "cunit_group_name=$CUNIT_GROUP_NAME"
	    shift
	    ;;
	WITH_CDI_TRACKER)
	    echo "*** WITH_CDI_TRACKER SELECTED        ***"
	    #this is only to identify the paratmer, no need to do other things	
	    shift	
	    ;;
	FORMAT)
	    echo "*** FORMAT SELECTED ***"
	    shift
	    ;;	
	FORMAT_FLASH)
	    echo "*** FORMAT_FLASH SELECTED ***"
	    shift
	    ;;	
	FOUR_K)
	    echo "*** FOUR_K SELECTED ***"
	    shift
	    ;;	
	CI)
		echo "**** Running in CI ***"
		CI="CI"
		shift
		;;
	*)
	    echo "unknown parameter $1"
#		fail_initialization
    esac
done

if [[ "$CI" == "CI" ]]; then
export PS4='+ '
set -x
fi

echo "Attempting to update the system clock from casper.il.nds.com"
rdate -s 10.63.3.13
echo "System time now is" `date` " " `date +"%s.%N"`

# Unified_startup.sh appends to this file, but doesn't delete it. We don't want the remnants of a previous run, however.
rm /root/run.sh
#NORUN causes unified_startup.sh not to run MW but only 
/host/unified_startup.sh . /host NOCLEAN NORUN $ORIGINAL_PARAMS 


if [ $? != 0 ]
then
	fail_initialization
fi



echo " "
echo "+-----------------------------+"
echo "| Starting Media Services Low |"
echo "+-----------------------------+"
echo " "
NDS_MOUNTS=`mount | grep /mnt/nds/ | awk {'print $3'}`
if [ "$NDS_MOUNTS" != "" ]; then
umount $NDS_MOUNTS &>/dev/null
fi

#if [[ "$PROFILE" == *SKYD_HD_PVR* ]];then
#	cat /scripts/nvram.bin > /dev/nds/nvram0 # NVRAM superblock
#fi

#if [[ "$PROFILE" == *BSKYB_HD_PVR* ]];then
# LabRat ports
iptables -I INPUT 1 -p udp --dport 30000:30002 -j ACCEPT
#fi

echo " "
echo "+------------------------ ---+"
echo "| Preparing config files.    |"
echo "+----------------------------+"

# Start with the base
cp -f /NDS/config.base/* /NDS/config/ > /dev/null 2>&1

# Customize diagctl.cfg based on dms_startup.sh
if [ -e /host/dms_startup_defaults.sh ]
then
	chmod 777 /host/dms_startup_defaults.sh
	. /host/dms_startup_defaults.sh # created by set_stb_xxx.sh
	# Remove this file as soon as we read the default configs.
	# This is because dms_startup_defaults.sh is now in a persistent storage and between running different
	# DMS tests if this file is present we may keep appending with values of previous run.
	rm -f /host/dms_startup_defaults.sh
fi

# this is to support the use of GCOV in ensuring that the path for the output files is available
if [[ -e /host/gcovpath.sh ]]; then
    echo "GCOV DETECTED SO RUN gcovpath.sh"
    . /host/gcovpath.sh
    mount
fi

# Taken from DMS's dms_start.sh
if [ "$DMS_DIAG_OUTPUT" != "" -a "$DMS_DIAG_OUTPUT" != "default" ]
then
    echo "Setting DIAG output to $DMS_DIAG_OUTPUT in sysinit_component.cfg..."

    dest=`echo "$DMS_DIAG_OUTPUT" | sed 's/:.*//'`
    param=`echo "$DMS_DIAG_OUTPUT" | sed 's/^[a-z]*://'`

    if [ "${dest}" = "file" ]
    then
        echo "*.*" > /NDS/config.override/diagctl.cfg
        echo "{" >> /NDS/config.override/diagctl.cfg
        echo "    file" >> /NDS/config.override/diagctl.cfg
        echo "    {" >> /NDS/config.override/diagctl.cfg
        echo "        path = ${param};" >> /NDS/config.override/diagctl.cfg
        echo "        size = 999999999;" >> /NDS/config.override/diagctl.cfg
        echo "        format = 3/100;" >> /NDS/config.override/diagctl.cfg
        echo "        zlevel = 0;" >> /NDS/config.override/diagctl.cfg
        echo "    };" >> /NDS/config.override/diagctl.cfg
        echo "}" >> /NDS/config.override/diagctl.cfg
        echo  >> /NDS/config.override/diagctl.cfg
    elif [ "${dest}" = "stdout" ]
    then
        echo "*.*" > /NDS/config.override/diagctl.cfg
        echo "{" >> /NDS/config.override/diagctl.cfg
        echo "    stdout" >> /NDS/config.override/diagctl.cfg
        echo "    {" >> /NDS/config.override/diagctl.cfg
        echo "        buffersz = ${param};" >> /NDS/config.override/diagctl.cfg
        echo "    };" >> /NDS/config.override/diagctl.cfg
        echo "}" >> /NDS/config.override/diagctl.cfg
        echo  >> /NDS/config.override/diagctl.cfg
    elif [ "${dest}" = "udp" ]
    then
        host=`echo ${param} | sed 's/:.*//'`
        port=`echo ${param} | sed 's/.*://'`

        echo "*.*" > /NDS/config.override/diagctl.cfg
        echo "{" >> /NDS/config.override/diagctl.cfg
        echo "    socket" >> /NDS/config.override/diagctl.cfg
        echo "    {" >> /NDS/config.override/diagctl.cfg
        echo "        protocol = udp;" >> /NDS/config.override/diagctl.cfg
        echo "        host = ${host};" >> /NDS/config.override/diagctl.cfg
        echo "        port = ${port};" >> /NDS/config.override/diagctl.cfg
        echo "    };" >> /NDS/config.override/diagctl.cfg
        echo "}" >> /NDS/config.override/diagctl.cfg
        echo  >> /NDS/config.override/diagctl.cfg
    fi

fi

# Callback (for CI only)
rm -f /NDS/config/dms_ci_callback.cfg
if [ "$DMS_CI_CALLBACK_ADDRESS" != "" -a "$DMS_CI_CALLBACK_PORT" != "" ]
then
    echo "[DMS_CI_CALLBACK]" >> /NDS/config/dms_ci_callback.cfg
    echo "IP_ADDRESS=\"$DMS_CI_CALLBACK_ADDRESS\"" >> /NDS/config/dms_ci_callback.cfg
    echo "IP_PORT=$DMS_CI_CALLBACK_PORT" >> /NDS/config/dms_ci_callback.cfg

    echo "Setting CI callback interface to ${DMS_CI_CALLBACK_ADDRESS}:${DMS_CI_CALLBACK_PORT}"

#	echo "CI_CHECKPOINT HEARTBEAT ENABLED"
else
    echo "Not setting CI callback interface"
fi

# Override explicit
cp -f /NDS/config.override/*.cfg /NDS/config.override/*.CFG /NDS/config > /dev/null 2>&1

# NGI JSON files.
cp -f /NDS/config.DMS/config.misc/*json /NDS/config > /dev/null 2>&1

# The generated sysinit.cfg has CPU_MON already added with the correct ringlevel, but commented out. Uncomment if needed
if [[ "$cpu_mon" == "cpu_mon" ]]
then
	sed "s/#COMPONENT *CPU_MON/COMPONENT CPU_MON/" -i /NDS/etc/sysinit.cfg
fi

# Update Labrat for CI [odds are that manual runs were compiled with --client=X which selects the correct names already]
if [[ "x$FUSION_HN_NODE_NUMBER" != "x" ]]
then
	case "$FUSION_HN_NODE_NUMBER" in
		"1" )
			# Nothing to do; the default value is the gateway's value
			;;
		"2" )
			sed -i -e "s/NAME_MW_PROCESS.*/NAME_MW_PROCESS=\"C1_MW\"/" /NDS/config/labrat.cfg
			sed -i -e "s/NAME_CA_PROCESS.*/NAME_CA_PROCESS=\"C1_CA\"/" /NDS/config/labrat.cfg
			;;
		"3" )
			sed -i -e "s/NAME_MW_PROCESS.*/NAME_MW_PROCESS=\"C2_MW\"/" /NDS/config/labrat.cfg
			sed -i -e "s/NAME_CA_PROCESS.*/NAME_CA_PROCESS=\"C2_CA\"/" /NDS/config/labrat.cfg
			;;
		"*" )
			echo "Unknown FUSION_HN_NODE_NUMBER $FUSION_HN_NODE_NUMBER!"
			;;
	esac
fi

cd /NDS/config
for f in /NDS/config.override/*.sed ; do sed -f $f -i `basename $f .sed`; done

cd /NDS/config
mkdir temp
mv diagctl.cfg ./temp/
/NDS/bin/FusionConfigImport CFG2BIN ./ *.{cfg,CFG}
#rm -rf *.cfg
#rm -rf *.CFG
mv ./temp/diagctl.cfg ./
rm -rf temp/

# MSL Specific debug configurations [all values are added to the standard AFEWM; see set_diag_level.sh for more info]
if [[ "$CI" != "CI" ]]
then
	/host/set_diag_level.sh MCM 'I'
	/host/set_diag_level.sh MDM 'I'
	/host/set_diag_level.sh MPM 'I'
	/host/set_diag_level.sh MSM 'I'
	/host/set_diag_level.sh PDM 'I'
	/host/set_diag_level.sh PDMC 'I'
	/host/set_diag_level.sh MSM_MS 'I'
fi

# Update the diag.cfg contained in binary data with the values create. This DMS script, unlike the ones above, modifies the binary data and not a CFG or XML
if [ -e /host/dms_diag_levels.sh ]; then
    . /host/dms_diag_levels.sh
    rm -f /host/dms_diag_levels.sh
fi

# Post-process /NDS/config/sysinit_component.cfg to set STB ID.
if [ "$DMS_STB_ID" != "" -a "$DMS_STB_ID" != "default" ]
then
    echo "Setting STB_ID to $DMS_STB_ID in sysinit_component.cfg..."
    /NDS/bin/FusionConfigPatch bsysconfig.bin sysinit_component.cfg HARDWARE_STRINGS STB_ID $DMS_STB_ID
fi

# Update the OTT/ABR paths
if [ "$FUSION_OTT_ABR_IP" != "" ]; then
	echo "Setting OTT ABR server address to $FUSION_OTT_ABR_IP"
	/NDS/bin/FusionConfigPatch bsysconfig.bin msl_streams.cfg MSL_OTT_ABR MSL_OTT_ABR_IP $FUSION_OTT_ABR_IP
fi

# Post-process configuration for SGW URL.
#This is a temp solution. The correct one should consider the possible change of the protocol (e.g. http -> https) or the target (DRMS).
if [ "$FUSION_SGW_SERVER_ADDRESS" != "" -a "$FUSION_SGW_SERVER_PORT" != "" ]
then
    echo "Overriding SGW address in spm.cfg"
	/NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg AUTHENT SGW_SERVER_URI "http://$FUSION_SGW_SERVER_ADDRESS:$FUSION_SGW_SERVER_PORT/DRMS"
else
	echo "Assuming a local STB (not in CI); forcibly setting the SGW server to http://10.43.49.29:5004/DRMS"
		/NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg AUTHENT SGW_SERVER_URI "http://10.43.49.29:5004/DRMS" #CI SGW
        #/NDS/bin/FusionConfigPatch bsysconfig.bin spm.cfg AUTHENT SGW_SERVER_URI "http://10.36.43.100:33222/DRMS" #ABR HE SGW
	echo "This might fail if the STB does not support a SGW and therefore does not include SGW_SERVER_URI in [AUTHENT]. That's OK."
fi

# generate a config txt file
/NDS/bin/FusionConfigDump /NDS/config/bsysconfig.bin > /host/fs/NDS/results/bsysconfig.txt
chmod 666 /host/fs/NDS/results/bsysconfig.txt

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

# Clear this, since CI sometimes passes us garbage
DMS_AVDS_ADDRESS=""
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
echo "eth1 route is deleted"
    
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


echo " "
echo "+--------------------------------------------------+"
echo "| Starting application.                            |"
echo "|     Press CTRL-C to exit.                        |"
echo "|     then type reboot to reboot.                  |"
echo "|     /scripts/wipe will wipe NVRAM and databases. |"
echo "+--------------------------------------------------+"
echo " "

ulimit -c unlimited
echo "/NDS/bin/core.%e.%p" > /proc/sys/kernel/core_pattern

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

# handle firewall
if [ -f /host/drivers/firewall.sh ];then
	test ! -f /host/drivers/open_firewall_port.sh && echo "can't find /host/drivers/open_firewall_port.sh" && fail_initialization
	echo "opeing ports for labrat"
	for port in 30000 30001 30002 30003 30004 30005;do
		echo "opening port $port in firewall..."
		/host/drivers/open_firewall_port.sh udp $port
	done
	echo "opeing ports for PyMSL"
	# port for pushy
	/host/drivers/open_firewall_port.sh tcp 10101
    # port for RPyC (not used; we use pushy instead)
    # /host/drivers/open_firewall_port.sh tcp 18812
fi

#rm -Rf /NDS/python

# Run the python script, if necessary, first. That way we can send this to the background and leave run.sh in the foreground for a local run.
# TODO: do we need to add some form of sleep here?
if [ -e /host/run_via_python.sh ]
then
	chmod 777 /host/run_via_python.sh
	mv /host/run_via_python.sh /NDS/bin/
	/NDS/bin/run_via_python.sh > /host/fs/NDS/results/stb_python.txt 2>&1 &
	chmod 666 /host/fs/NDS/results/stb_python.txt
fi

if [[ "$CI" == "CI" ]]; then
	echo "/host/core.%p" > /proc/sys/kernel/core_pattern
	# run dms's run.sh
	/root/run.sh &
	/host/monitor_core_dumps_msl.sh /host
else
	/root/run.sh 
fi

fail_initialization() {
    echo CI_CHECKPOINT TEST INITIALIZATION FAILED
    exit 1
}

