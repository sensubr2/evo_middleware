#!/bin/sh
#this script kills every labrat client trying to connect to a given IP
#an example is at the end of the file

MinNumOfArgs=1
if [ $# -lt $MinNumOfArgs ];then
	echo ""
	echo "Error: Invalid Argument Count : $@"
	echo "Usage: `basename $0` <STB_IP> [pid to skip] ... [pid N to skip] "
	echo ""
	exit 1
fi
STB_IP=$1
shift

is_int() 
{ 
	test $1 -eq $1 > /dev/null 2>&1
}

#store old IFS
OIFS=$IFS
IFS=$'\n'
for i in `ps ax |grep labrat_cmd | egrep -v "grep|kill_labrat_per_ip" | grep "\<$STB_IP\>"`
do
	#echo "\$i is $i" #debug
	#the next sed removes leading spaces so the first cut arg is the pid
	pid=`echo $i | sed 's/^[ \t]*//;s/[ \t]*$//'| cut -d' ' -f 1`
	echo $@ | grep $pid && continue
	is_int $pid
	test $? -eq 0 && echo "killing $pid..." && kill -9 $pid
done
IFS=$OIFS


#########################################################################################################################
#an example of `ps ax |grep labrat | grep -v grep | grep $STB_IP` output :
#3483 ?        S      0:00 sh ./labrat_cmd.sh 10.46.254.98 /Regression/RecordingHolyVfile.lrs /home/ci-fusion/cruisecontrol/SYSTEM_BIN/w_drive/688810851/output /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL
# 3491 ?        Sl     0:01 /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL/SYSTEM_BIN_3/mono_linux_64bit/mono-2.10.2/bin/mono_bin/mono ./labrat_cmd.exe -ip 10.46.254.98 -p 30000 -r /home/ci-fusion/cruisecontrol/SYSTEM_BIN/w_drive/688810851/output /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL/CMS_INTEGRATION/msa/build/integration/msl/tests//Regression/RecordingHolyVfile.lrs
# 5375 ?        S      0:00 sh ./labrat_cmd.sh 10.46.254.98 /Regression/RecordingHolyVfile.lrs /home/ci-fusion/cruisecontrol/SYSTEM_BIN/w_drive/688802323/output /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL
# 5384 ?        Sl     0:03 /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL/SYSTEM_BIN_3/mono_linux_64bit/mono-2.10.2/bin/mono_bin/mono ./labrat_cmd.exe -ip 10.46.254.98 -p 30000 -r /home/ci-fusion/cruisecontrol/SYSTEM_BIN/w_drive/688802323/output /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL/CMS_INTEGRATION/msa/build/integration/msl/tests//Regression/RecordingHolyVfile.lrs
# 9174 ?        S      0:00 sh ./labrat_cmd.sh 10.46.254.98 /Regression/Append.lrs /home/ci-fusion/cruisecontrol/SYSTEM_BIN/w_drive/688810859/output /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL
# 9182 ?        Sl     0:02 /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL/SYSTEM_BIN_3/mono_linux_64bit/mono-2.10.2/bin/mono_bin/mono ./labrat_cmd.exe -ip 10.46.254.98 -p 30000 -r /home/ci-fusion/cruisecontrol/SYSTEM_BIN/w_drive/688810859/output /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL/CMS_INTEGRATION/msa/build/integration/msl/tests//Regression/Append.lrs
#26271 ?        S      0:00 sh ./labrat_cmd.sh 10.46.254.98 /Regression/ChannelChangeRB.lrs /home/ci-fusion/cruisecontrol/SYSTEM_BIN/w_drive/688810853/output /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL
#26287 ?        Sl     0:02 /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL/SYSTEM_BIN_3/mono_linux_64bit/mono-2.10.2/bin/mono_bin/mono ./labrat_cmd.exe -ip 10.46.254.98 -p 30000 -r /home/ci-fusion/cruisecontrol/SYSTEM_BIN/w_drive/688810853/output /home/ci-fusion/cruisecontrol/SYSTEM_BIN/views/COMPONENT_GROUP_MSL/CMS_INTEGRATION/msa/build/integration/msl/tests//Regression/ChannelChangeRB.lrs
