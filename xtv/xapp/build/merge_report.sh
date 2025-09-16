#! /bin/sh
########################Modification History #######################################
# Date	  		By whom					Description
# ----------------------------------------------------------------------------------------------
# 09/11/2009	 	Snigdhad			Created this shell script which is called by xAutomation.pl for merging reports.
#								Later the same would be implemented in perl

#07/01/2010               Snigdhad			Enhancement for CI team
########################Modification History ########################################
IE="c:/Program Files/Internet Explorer/iexplore.exe "
cd ../libraries
IP=`sed -n "1 p" xmlname.txt`
i=1
NUM=`sed -n "1 p" crash_recovery.txt`
echo "NUM"
echo $NUM
SYSNAME=`uname -n`
CI_REPORT=$1

if [ $NUM -ne -1 ]
then
echo $IP
echo $IP>>listoffxmls.txt
fi

num_xmlfiles=`wc -l <listoffxmls.txt`
echo "num_xmlfiles"
echo $num_xmlfiles
FILE=`sed -n "$i p" listoffxmls.txt`
echo "THE FINAL REPORT AVAILAVLE AT "$FILE

if [ -n $FILE ]
then
LOC=$(cygpath -u $FILE)
else
echo "THERE IS AN ERROR.......PLEASE CHECK THE listoffxmls.txt FILE "
fi

echo "</STEP><RESULT>Crashed</RESULT> </Script>">>$FILE;
echo "num_xmlfiles"
echo $num_xmlfiles

if [ $i -eq $num_xmlfiles ]
then
echo "</TestSet></Report>">>$FILE
fi

i=`expr $i + 1`
while [ $i -le $num_xmlfiles ]
do
	echo "Merging"
	FILES=`sed -n "$i p" listoffxmls.txt`	
	echo $FILES
	if [ $i -eq $num_xmlfiles ]
	then
	if [ $NUM -eq -1 ]
	then 
	echo "the last script has crashed..so we need to complete the report"
	echo "</STEP><RESULT>Crashed</RESULT> </Script>">>$FILES;
	echo "</TestSet></Report>">>$FILES
	fi
	else
	echo "</STEP><RESULT>Crashed</RESULT> </Script>">>$FILES;
	fi
	
	if [ -n $FILES ]
	then
	LOC1=$(cygpath -u $FILES)
	echo "Appending Data From"
	echo $LOC1
	Data=`tail -n +14 $LOC1`	
	echo $Data>>$LOC
	else
	echo "THERE IS AN ERROR.......PLEASE CHECK THE listoffxmls.txt FILE "
	fi	
	i=`expr $i + 1`
done

CI_REPORT_LOC=`echo $FILE |sed 's/C:/\\\\\\\\'$SYSNAME'/g'`
CI_REPORT_LOC_CP=CI_REPORT_LOC=`echo $CI_REPORT_LOC| cut -f 1-2 -d \\`
echo "CI REPORT LOCATION \\\\$SYSNAME\XAPP_LOGS"


if [ -f $CI_REPORT ]
then
echo "Removing existing CI REPORT"
rm $CI_REPORT
fi
echo "Creating CI REPORT $CI_REPORT"
touch "$CI_REPORT"
TOTSCRIPTS=`cat $FILE | grep -o '<ScriptID>'| sed 's/<\/ScriptID>//'|wc -w`
#No of passed:
PASSED=`cat $FILE |grep -o '<RESULT>Passed</RESULT>'|wc -w`
#No of Warnings"
WARNING=`cat $FILE |grep -o '<RESULT>Warning</RESULT>'|wc -w `
#No of Failed and crashed:
FAILCRASH=`cat $FILE |grep -o '<RESULT>Failed</RESULT>\|<RESULT>Crashed</RESULT>'|wc -w`
if [ $FAILCRASH -gt 0 ]
then
STATUS=1
else
STATUS=0
fi

echo "<?xml version='1.0' encoding='utf-8' ?>
<CI>
<HEADER><SUMMARY>$PASSED/$TOTSCRIPTS</SUMMARY><SUBSUMMARY>0</SUBSUMMARY><STATUS>$STATUS</STATUS></HEADER>
<BODY>$CI_REPORT_LOC</BODY></CI>">>$CI_REPORT

echo "Print CI Report"
cat $CI_REPORT
#Removing all temporay files

rm c:\\XAPP_LOGS\\$CI_REPORT

echo "Copying CI REPORT from local dir"
cp -f $CI_REPORT c:\\XAPP_LOGS

rm xmlname.txt
rm listoffxmls.txt
rm crash_recovery.txt
cd ../build
#$IE" $FILE
exit 0






