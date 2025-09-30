#!/bin/sh
#Sample NDS_SCRIPT.sh Script File
rm -f /tmp/logs.txt /tmp/dbus-env.sh
export LD_LIBRARY_PATH=/NDS/lib:/applications/nab/lib
syslogd -O /tmp/logs.txt -s 2097151 -b 99
./dbus-launch | grep DBUS_SESSION_BUS_ADDRESS > /tmp/dbus-env.sh
source /tmp/dbus-env.sh
export DBUS_SESSION_BUS_ADDRESS
echo "Running D-Bus Daemon.. @Session Address $DBUS_SESSION_BUS_ADDRESS"
sleep 1
echo "Launching NAB Process...Please Wait..."
sleep 5
#Copy Settings File Corresponding to the Application that is being tested. Below example is shown for YouTube Application
[ -f /NDS/apps/settings/cobalt/EpgSettings.ini ] && /bin/cp -p /NDS/apps/settings/cobalt/EpgSettings.ini /applications/settings/cobalt/EpgSettings.ini
cd /applications/nab/bin/
./NAB &
echo "Launching xAppHelper Test Framework...Please Wait..."
sleep 5
cd /NDS/bin/
./xAppHelperTestFramework
