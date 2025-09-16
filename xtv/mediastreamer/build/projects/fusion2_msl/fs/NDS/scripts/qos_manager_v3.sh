#!/bin/bash -e

router_type=$5
#NETGEAR_WNDR_3700_V2	= 1,
#TPLINK_TL_WR1043ND	= 2,
#LINKSYS_WRT_54GL_v1_1	= 3

CFG_FILE="/tmp/qos.cfg"

case $router_type in
 
   	1)
	echo -n "QoS Router type is NETGEAR_WNDR_3700_V2\n"
	WAN_IF="eth1"
	LAN_IF="eth0.1"
	;;

   	2)
	echo -n "QoS Router type is TPLINK_TL_WR1043ND\n"
	WAN_IF="eth0.2"
	LAN_IF="eth0.1"
	;;

   	3)
	echo -n "QoS Router type is LINKSYS_WRT_54GL_v1_1\n"
	WAN_IF="eth0.1"
	LAN_IF="eth0.0"
	;;
esac


qos_install_router()
{
	host=$1
	port=$2
	set +e
	(
	echo opkg update
	echo opkg install tc iptables-mod-ipopt
	echo uci add firewall rule
    echo uci set firewall.@rule[-1].src=wan
    echo uci set firewall.@rule[-1].target=ACCEPT
    echo uci set firewall.@rule[-1].proto=tcp
    echo uci set firewall.@rule[-1].dest_port=23
    echo uci commit firewall
    echo /etc/init.d/firewall restart     
	sleep 3 
	echo insmod cls_fw
	echo insmod sch_hfsc
    echo insmod sch_sfq
    echo insmod sch_red
    echo insmod sch_htb
	echo insmod cls_u32
	echo insmod sch_netem
	echo insmod sch_prio
	echo insmod sch_cbq	
	sleep 3	) | nc ${host} ${port} >> /host/qos.log
	set -e
}


qos_set_default()
{
	host=$1
	port=$2
	set +e
	(
	sleep 2
	echo "ebtables -F"
	echo "iptables -F INPUT"
	echo "iptables -F OUTPUT"
	echo "iptables -F FORWARD"
	echo "iptables -F -t mangle"
	echo "iptables -t mangle -F PREROUTING"
	echo "ebtables -F"
	echo "tc qdisc del dev ${WAN_IF} root"
	echo "tc qdisc del dev ${LAN_IF} root"		
	sleep 2) | nc ${host} ${port} >> /host/qos.log
	set -e
}


qos_set_tcp_bw()
{
	host=$1
	port=$2
	limit=$3
	ip_src=$4
	ip_dst=$5
	class_id=$6
	mark=$7
	port_dst=$8
	set +e
	(
	sleep 1
	echo "tc qdisc add dev ${LAN_IF} root handle 1:0 htb"
	echo "tc class add dev ${LAN_IF} parent 1:0 classid 1:1 htb rate 1000Mbit"
	echo "tc class add dev ${LAN_IF} parent 1:1 classid 1:${class_id} htb rate ${limit}Kbit ceil ${limit}Kbit burst 6k"
	echo "tc qdisc add dev ${LAN_IF} parent 1:${class_id} handle ${class_id}: sfq perturb 10"
	echo "tc filter del dev ${LAN_IF} parent 1:0 protocol ip prio 0 u32 match ip protocol 6 0xff match ip src ${ip_src} match ip dst ${ip_dst}"
	echo "tc filter add dev ${LAN_IF} parent 1:0 protocol ip prio 0 handle ${mark} fw classid 1:${class_id}"

	#build message
	set_msg="tc filter add dev ${LAN_IF} parent 1:0 protocol ip prio 0 u32 match ip protocol 6 0xff"
	del_msg="tc filter del dev ${LAN_IF} parent 1:0 protocol ip prio 1 u32 match ip protocol 6 0xff"

	if [ "$port_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dport ${port_dst} 0xffff" 
	fi	
	if [ "$ip_src" != "0" ] 
	then
		set_msg="${set_msg} match ip src ${ip_src}"
		del_msg="${del_msg} match ip src ${ip_src}"
	fi
	if [ "$ip_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dst ${ip_dst}" 
		del_msg="${del_msg} match ip dst ${ip_dst}" 
	fi
	set_msg="${set_msg} flowid 1:${class_id}"

	echo "${del_msg}"
	echo "${set_msg}"

	sleep 2
	) | nc ${host} ${port} > /host/qos.log
	set -e
}


qos_set_udp_bw()
{
	host=$1
	port=$2
	limit=$3
	ip_src=$4
	ip_dst=$5
	class_id=$6
	mark=$7
	port_dst=$8
	set +e
	(
	sleep 1
	echo "tc qdisc add dev ${LAN_IF} root handle 1:0 htb"
	echo "tc class add dev ${LAN_IF} parent 1:0 classid 1:1 htb rate 1000Mbit"
	echo "tc class add dev ${LAN_IF} parent 1:1 classid 1:${class_id} htb rate ${limit}Kbit"
	echo "tc filter del dev ${LAN_IF} parent 1:0 protocol ip prio 1 u32 match ip protocol 17 0xff match ip src ${ip_src} match ip dst ${ip_dst}"	

	#build message
	set_msg="tc filter add dev ${LAN_IF} parent 1:0 protocol ip prio 0 u32 match ip protocol 17 0xff"
	del_msg="tc filter del dev ${LAN_IF} parent 1:0 protocol ip prio 1 u32 match ip protocol 17 0xff"

	if [ "$port_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dport ${port_dst} 0xffff" 
	fi	
	if [ "$ip_src" != "0" ] 
	then
		set_msg="${set_msg} match ip src ${ip_src}"
		del_msg="${del_msg} match ip src ${ip_src}"
	fi
	if [ "$ip_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dst ${ip_dst}" 
		del_msg="${del_msg} match ip dst ${ip_dst}" 
	fi
	set_msg="${set_msg} flowid 1:${class_id}"

	echo "${del_msg}"
	echo "${set_msg}"

	sleep 2
	) | nc ${host} ${port} > /host/qos.log
	set -e
}

qos_set_delay()
{
	host=$1
	port=$2
	delay=$3
	ip_src=$4
	ip_dst=$5
	class_id=$6
	mark=$7
	port_dst=$8
	set +e
	(
	sleep 1
	echo "tc qdisc add dev ${LAN_IF} root handle 1:0 htb"
	echo "tc class add dev ${LAN_IF} parent 1:0 classid 1:1 htb rate 1000Mbit"
	echo "tc class add dev ${LAN_IF} parent 1:1 classid 1:${class_id} htb rate 1000Mbit"


	#build message
	set_msg="tc filter add dev ${LAN_IF} parent 1:0 protocol ip prio 0 u32"

	if [ "$port_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dport ${port_dst} 0xffff" 
	fi	
	if [ "$ip_src" != "0" ] 
	then
		set_msg="${set_msg} match ip src ${ip_src}"
	fi
	if [ "$ip_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dst ${ip_dst}" 
	fi
	set_msg="${set_msg} flowid 1:${class_id}"

	echo "${set_msg}"

	echo "tc qdisc add dev ${LAN_IF} parent 1:${class_id} handle ${mark}: netem delay ${delay}ms"
	sleep 2
	) | nc ${host} ${port} > /host/qos.log
	set -e
}

qos_set_packet_loss()
{
	host=$1
	port=$2
	loss=$3
	ip_src=$4
	ip_dst=$5
	class_id=$6
	mark=$7
	port_dst=$8
	set +e
	(
	sleep 1
	echo "tc qdisc add dev ${LAN_IF} root handle 1:0 htb"
	echo "tc class add dev ${LAN_IF} parent 1:0 classid 1:1 htb rate 1000Mbit"
	echo "tc class add dev ${LAN_IF} parent 1:1 classid 1:${class_id} htb rate 1000Mbit"

	#build message
	set_msg="tc filter add dev ${LAN_IF} parent 1:0 protocol ip prio 0 u32"

	if [ "$port_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dport ${port_dst} 0xffff" 
	fi	
	if [ "$ip_src" != "0" ] 
	then
		set_msg="${set_msg} match ip src ${ip_src}"
	fi
	if [ "$ip_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dst ${ip_dst}" 
	fi
	set_msg="${set_msg} flowid 1:${class_id}"

	echo "${set_msg}"

	echo "tc qdisc add dev ${LAN_IF} parent 1:${class_id} handle ${mark}: netem loss ${loss}%"
	sleep 2
	) | nc ${host} ${port} > /host/qos.log
	set -e
}

qos_set_packet_corruption()
{
	host=$1
	port=$2
	loss=$3
	ip_src=$4
	ip_dst=$5
	class_id=$6
	mark=$7
	port_dst=$8
	set +e
	(
	sleep 1
	echo "tc qdisc add dev ${LAN_IF} root handle 1:0 htb"
	echo "tc class add dev ${LAN_IF} parent 1:0 classid 1:1 htb rate 1000Mbit"
	echo "tc class add dev ${LAN_IF} parent 1:1 classid 1:${class_id} htb rate 1000Mbit"

	#build message
	set_msg="tc filter add dev ${LAN_IF} parent 1:0 protocol ip prio 0 u32"

	if [ "$port_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dport ${port_dst} 0xffff" 
	fi	
	if [ "$ip_src" != "0" ] 
	then
		set_msg="${set_msg} match ip src ${ip_src}"
	fi
	if [ "$ip_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dst ${ip_dst}" 
	fi
	set_msg="${set_msg} flowid 1:${class_id}"

	echo "${set_msg}"

	echo "tc qdisc add dev ${LAN_IF} parent 1:${class_id} handle ${mark}: netem corrupt ${loss}%"
	sleep 2
	) | nc ${host} ${port} > /host/qos.log
	set -e
}

qos_set_packet_reordering()
{
	host=$1
	port=$2
	percentage=$3
	ip_src=$4
	ip_dst=$5
	class_id=$6
	mark=$7
	port_dst=$8
	set +e
	(
	sleep 1
	echo "tc qdisc add dev ${LAN_IF} root handle 1:0 htb"
	echo "tc class add dev ${LAN_IF} parent 1:0 classid 1:1 htb rate 1000Mbit"
	echo "tc class add dev ${LAN_IF} parent 1:1 classid 1:${class_id} htb rate 1000Mbit"
	#build message
	set_msg="tc filter add dev ${LAN_IF} parent 1:0 protocol ip prio 0 u32"

	if [ "$port_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dport ${port_dst} 0xffff" 
	fi	
	if [ "$ip_src" != "0" ] 
	then
		set_msg="${set_msg} match ip src ${ip_src}"
	fi
	if [ "$ip_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dst ${ip_dst}" 
	fi
	set_msg="${set_msg} flowid 1:${class_id}"

	echo "${set_msg}"

	echo "tc qdisc add dev ${LAN_IF} parent 1:${class_id} handle ${mark}: netem delay 10ms reorder ${percentage}% 50%"
	sleep 2
	) | nc ${host} ${port} > /host/qos.log
	set -e	
}

qos_disconnect()
{
	host=$1
	port=$2
	ip_src=$3
	ip_dst=$4
	class_id=$5
	mark=$6
	port_dst=$7
	set +e
	(
	sleep 1
	echo "tc qdisc add dev ${LAN_IF} root handle 1:0 htb"
	echo "tc class add dev ${LAN_IF} parent 1:0 classid 1:1 htb rate 1000Mbit"
	echo "tc class add dev ${LAN_IF} parent 1:1 classid 1:${class_id} htb rate 1000Mbit"
	#build message
	set_msg="tc filter add dev ${LAN_IF} parent 1:0 protocol ip prio 0 u32"

	if [ "$port_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dport ${port_dst} 0xffff" 
	fi	
	if [ "$ip_src" != "0" ] 
	then
		set_msg="${set_msg} match ip src ${ip_src}"
	fi
	if [ "$ip_dst" != "0" ] 
	then
		set_msg="${set_msg} match ip dst ${ip_dst}" 
	fi
	set_msg="${set_msg} flowid 1:${class_id}"

	echo "${set_msg}"

	echo "tc qdisc add dev ${LAN_IF} parent 1:${class_id} handle ${mark}: netem loss 100%"
	sleep 2
	) | nc ${host} ${port} > /host/qos.log
	set -e	
}

#**************************************************************************************#

case "$1" in
 
   qos_install_router)

     echo -n "Initialize QoS Router\n"
     qos_install_router ${2} ${3}
     echo "done"
     ;;

   qos_set_default)

    echo -n "Initialize QoS\n"
    qos_set_default ${2} ${3}
    echo "done"
    ;;
 
  set_tcp_bw)
    echo -n "Set TCP bandwidth\n"
    qos_set_tcp_bw ${2} ${3} ${6} ${7} ${8} ${9} ${10} ${11}
    echo "done"
    ;;
 
  set_udp_bw)

    echo -n "Set UDP bandwidth\n"
    qos_set_udp_bw ${2} ${3} ${6} ${7} ${8} ${9} ${10} ${11}
    echo "done"
    ;;
 
  set_delay)
 
    echo -n "Set delay\n"
    qos_set_delay ${2} ${3} ${6} ${7} ${8} ${9} ${10} ${11}
    echo "done"   
    ;;

  set_packet_loss)
 
    echo -n "Set Packet loss\n"
    qos_set_packet_loss ${2} ${3} ${6} ${7} ${8} ${9} ${10} ${11}
    echo "done"   
    ;;

  set_packet_corruption)
 
    echo -n "Set Packet loss\n"
    qos_set_packet_corruption ${2} ${3} ${6} ${7} ${8} ${9} ${10} ${11}
    echo "done"   
    ;; 

  set_packet_reordering)
    
    echo -n "Set Packet re-rodering\n"
    qos_set_packet_reordering ${2} ${3} ${6} ${7} ${8} ${9} ${10} ${11}
    echo "done"   
    ;; 

  disconnect)

    echo -n "Disconnect\n"
    qos_disconnect ${2} ${3} ${6} ${7} ${8} ${9} ${10} ${11}
    echo "done"   
    ;; 

  *)
 
  echo "Usage: qos_manager {init|set_tcp_bw|set_udp_bw|set_delay|set_packet_loss|set_packet_corruption|set_packet_reordering|disconnect}"
  ;;
 
esac
