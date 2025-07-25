@ECHO OFF

::::::::::::::::::::::::::::::::::::::::::::::
:::  AUTHOR - Fahim G
:::	 DESCRIPTION - To replace Dynamic params in ci_dspab3_temp.ini to ci_dspab3_search.ini
:::  Input As Command Line Variables:
:::  ARGV[0] - File path
:::  ARGV[1] - string for replacing

::::::::::::::::::::::::::::::::::::::::::::::
::     Configure your environment           ::
::::::::::::::::::::::::::::::::::::::::::::::
::INSTALL PERL WINDOWS FROM THIS PATH - http://strawberryperl.com/
::SET Env Variable as - C:\strawberry\perl\bin
::::::::::::::::::::::::::::::::::::::::::::::
@ECHO ###################Execution Starts###################


X:/CRUISECONTROL_CF/ci_utils_win32/activeperl/bin/perl.exe -p  -e "s/\$dynamic_params\$/%2/g" %1\ci_dspab3_temp.ini > %1\ci_dspab3_search.ini

@ECHO ###################Execution Ends###################