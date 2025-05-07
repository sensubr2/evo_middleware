@echo off
@rem $(SolutionDir)/run_test.bat $(OutDir)  $(TargetFileName)  $(SolutionDir)  $(TargetName)

if "%*" EQU "" (
   echo *********************************************************
   echo "usage: run_test.bat <args>                             "
   echo "<args> :                                               "
   echo "    1 -- $(OutDir)                                     "
   echo "    2 -- $(TargetFileName)                             "
   echo "    3 -- $(SolutionDir)                                "
   echo "    4 -- $(TargetName)                                 "
   echo *********************************************************

) ELSE (
	echo ***********************************************************************************************
	echo  run %4 , AMS_DEBUG output will be saved to:
	echo  %3junit-reports\%4.cap
	echo ***********************************************************************************************
	mkdir %3junit-reports_old
	copy /y %3junit-reports\%4.xml %3junit-reports_old\%4_old.xml > null
	copy /y %3junit-reports\%4.cap %3junit-reports_old\%4_old.cap > null
	%1\%2 --result_code=no --report_level=detailed --report_format=HRF 2> %3junit-reports\%4.txt 1> %3junit-reports\%4.cap
	%1\%2 --result_code=no --report_level=detailed --report_format=xml 2> %3junit-reports\%4.xml
	type %3junit-reports\%4.xml
)
echo on