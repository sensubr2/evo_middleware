#this script kills every busxpert client trying to connect to a given ATA analyzer serial number
#an example is at the end of the file

set -e

NumOfArgs=1
if [ $# -ne $NumOfArgs ];then
	echo ""
	echo "Error: Invalid Argument Count ($# instead of $NumOfArgs): $@"
	echo "Usage: kill_busxpert_clients.sh ATA_SERIAL_NUM"
	echo ""
	exit 1
fi
ATA_SERIAL_NUM=$1

is_int() 
{ 
	test $@ -eq $@ > /dev/null 2>&1
}

#store old IFS
OIFS=$IFS
IFS=$'\n'
for i in `ps ax |grep java | egrep -v "grep|kill_busxpert_clients.sh" | grep "\-a $ATA_SERIAL_NUM"`
do
	#echo "\$i is $i" #debug
	#the next sed removes leading spaces so the first cut arg is the pid
	pid=`echo $i | sed 's/^[ \t]*//;s/[ \t]*$//'| cut -d' ' -f 1`
	is_int $pid
	test $? -eq 0 && echo "killing $pid..." && kill $pid
done
IFS=$OIFS

#an example of `ps ax |grep labrat | grep -v grep | grep $ATA_SERIAL_NUM` output :
# 3006 pts/64   Sl     0:11 java -jar /view/rbrook_msl_integration_gwp/vobs/CMS_INTEGRATION/msa/build/integration/msl/automation/busxpert_3.0.833.i386/busxpert-3.0.833/usr/share/java/busxpert-3.0.833/Maguro.jar -a 11510487 -g -cs ./ATA-cli-trig-ident.btcs -s ATA.ccsas -x ATA.csv