#!/bin/sh

#This script controls the ATA Analyzer and contains all the steps needed to start capture from command line or start the GUI
# If you want to invoke the GUI (on linux, ye? otherwise you're looking at the wrong place, go search for the Windows GUI at X:\XTVFS\tools\ATA Analyzer SW\BusExpert), You call this script with one argument "gui"
#if you want to start capture from command line, just call it with cli (command line interface).

#When calling this script, you should be in the directory where you extracted the tar file
#e.g. if you extracted with tar -xf <tar file> -C <destination>, then you're pwd should be 'destination'

#YOU SHOULD direct the bellow variable BTCS_FILE to the correct file
#the file is being created using the GUI (preferebly linux) by adding IDENTIFY signal as a trigger to stop the ATA Analyzer capture
#if the file makes problems, try creating a new one, there are compitability problems between win/linux and BusXpert versions
#To stop the capture and get the data files (ATAA output) you can do 2 things:
#imply type CTL+C in the shell running this script ***NOT SURE IF IT WORKS
#Send 'hdparm -I /dev/sda;hdparm -t /dev/sda' to the STB shell

#BTCS_FILE should be in pwd
##################################
BTCS_FILE="/users/rbrook/linux-17.5.12.btcs"
##################################

#========================================================= VALIDATION ===========================================
set -e
usage(){
	echo "Usage: `basename $0` < gui | cli >"
	exit 1
}

#validate input arguments
test $# -ne 1 && echo "wrong argument count! ($# instead of $NumOfArgs)" && usage

#validate SasHeaderScheam is in the right place
if [ ! -d ~/SerialTek/SasHeaderSchemas/ ];then
	echo "~/SerialTek/SasHeaderSchemas dir is missing, trying to search and copy it from under `pwd`..."
	test ! -d ~/SerialTek/ && mkdir ~/SerialTek/
	cp `find . -name SasHeaderSchemas` -r ~/SerialTek/
	test $? -ne 0 && echo -e "failed to copy! \nplease cp it from  <initial extracting place>/busxpert-X.X.xxx/usr/share/busxpert-X.X.xxx/SasHeaderSchemas" && exit 2
fi

#validate you're in the right place to call this script
test ! -d busxpert* && echo "you're not in the right place! you should be in the directory where you extracted the tar file to." && exit 2

#validate btcs file is in the right place
test ! -f $BTCS_FILE && echo "couldn't find btcs file: $BTCS_FILE" && exit 2

#==================================================== MAIN ========================================================
if [[ $1 == gui ]];then
	APPLICATION="GUI"
	echo "Using GUI application"
elif [[ $1 == cli ]];then
	APPLICATION="CMD"
	echo "Using command line application"
else
	echo "Undefined argument!" && usage
fi

#export the java lib of ATA software
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:`find . -type d |grep /usr/lib`

#call the ATA analyzer and start capture
if [[ $APPLICATION == "GUI" ]];then
	java -jar `find . -name Maguro.jar`


else #using command line application
	#Maguro.jar is in a place like ./busxpert-4.0.860/usr/share/java/busxpert-4.0.860/Maguro.jar
	#this 'find' method is immune to version changes
	java -jar `find . -name Maguro.jar` -a 11510487 -g -cs $BTCS_FILE -s ./ATA.ccsas -x ./ATA.csv
fi
