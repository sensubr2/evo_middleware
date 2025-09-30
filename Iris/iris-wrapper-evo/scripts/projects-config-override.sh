#!/bin/bash

### BEGIN INFO
# Provides: Config value override
# Description: iris_impl default config values overriden by Platform specific config values.
# Details:  https://confluence01.engit.synamedia.com/display/IP/IRIS+EVO+IMPL+Configs+Override
### END  INFO

if [ ! -d "$1" ]; then

   echo " **********************************************************************"
   echo "  @@@ INFO @@@ Override iris_impl.cfg not present for this platform "
   echo " **********************************************************************"

   exit
fi

PlatformConfigPath=$1

echo "Config Path:$PlatformConfigPath"

ChangesFile=$PlatformConfigPath/iris_impl.cfg.override
OutputFile=$PlatformConfigPath/iris_impl.cfg

echo "Platform config path:$ChangesFile"
echo "Config file name:$OutputFile"

rm -rf $OutputFile

if [ -f "$OutputFile" ]; then
    echo " ********************************************"
    echo " @@@ ERROR @@@ Remove iris_impl.cfg failed"
    echo " ********************************************"
    exit
fi

echo "############################################################################" >> $OutputFile
echo "### AUTO GENERATED FILE. TO MAKE CHANGES, EDIT iris_impl.cfg.override   ###" >> $OutputFile
echo "############################################################################" >> $OutputFile
echo " " >> $OutputFile

cat $PlatformConfigPath/../../../iris_impl.cfg | while read line; do
#Copy all lines from base CFG except comment lines
if [ -z "`echo $line | grep -e '^ *#.*$'`" ] ; then
echo $line >> $OutputFile
fi
done

cat $ChangesFile | while read line; do 
# read each 'key' lines from override file and replace in the output file
# limitation: no section matching so keys with same in different section will be replaced
if [ -z "`echo $line | grep -e '^ *#.*$'`" ] ; then
        # if the line is not only a comment
    var=`echo $line | cut -d '=' -f 1 | tr -d " "`
    if [ ! -z "$var" ] ; then
	#echo $var
	#echo $line
	cat $OutputFile | grep -e "^.*$var\w*=.*$"
	sed -i "s|^[ \t]*$var[ \t]*=.*$|$line|g" $OutputFile
    fi
fi
done

