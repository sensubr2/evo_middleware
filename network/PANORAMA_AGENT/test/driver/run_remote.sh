PORT=4444
IP=$1
PATTERN="upc*test*py"
if [[ $# > 1 ]]
then
    PORT=$2
fi
if [[ $# > 2 ]]
then
    PATTERN=$3
fi

echo "run_remote.sh is running on $HOSTNAME"
echo "IP(s) for $HOSTNAME : $(nslookup `hostname` | grep -A 2 Name | grep Address | awk '{print $2}')"

if [ "$PATTERN" == "manual" ]
then 
    PATH="/usr/local/bin:$PATH" URL="http://${IP}:${PORT}" PYTHONPATH=$PWD:$PWD/framework python2.6 -i manual.py
else
    PROJECT=`cat proj`
    STUBS=`cat mw`
if [ "$IP" == "STB" ]
then
 	DISABLE_XMLRPC="YES" PATH="/usr/local/bin:$PATH" URL="http://${IP}:${PORT}" PYTHONPATH=$PWD:$PWD/framework python2.6 framework/pan_runner.py discover --project $PROJECT --stubs $STUBS -s ${PATTERN//\**/} -v -f -p "$PATTERN"
else
 	PATH="/usr/local/bin:$PATH" URL="http://${IP}:${PORT}" PYTHONPATH=$PWD:$PWD/framework python2.6 framework/pan_runner.py discover --project $PROJECT --stubs $STUBS -s ${PATTERN//\**/} -v -f -p "$PATTERN"	
fi
fi
RET=$?
URL="http://${IP}:${PORT}" PYTHONPATH=$PWD:$PWD/framework python2.6 kill.py &> /dev/null
exit `expr $RET`

