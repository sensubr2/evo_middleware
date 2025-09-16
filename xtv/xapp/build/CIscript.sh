#! /bin/sh
cd ../libraries
FILE=`sed -n "1 p" xmlname.txt`
SYSNAME=`uname -n`
CI_REPORT=$1
CI_REPORT_LOC=`echo $FILE |sed 's/C:/\\\\\\\\'$SYSNAME'/g'`
CI_REPORT_LOC_CP=CI_REPORT_LOC=`echo $CI_REPORT_LOC| cut -f 1-2 -d \\`
echo "CI REPORT LOCATION \\\\$SYSNAME\XAPP_LOGS\\$CI_REPORT"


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

if [ -f c:\\XAPP_LOGS\\$CI_REPORT ]
then
rm c:\\XAPP_LOGS\\$CI_REPORT
fi
echo "Copying CI REPORT from local dir"
cp -f $CI_REPORT c:\\XAPP_LOGS

rm xmlname.txt
rm listoffxmls.txt
rm crash_recovery.txt
cd ../build
#$IE" $FILE
exit 0