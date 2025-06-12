@echo off

set NUM_CLIENTS=2

..\..\vs\ReleaseWithLogging\11.0\NetworkBehaviourSim Sim.ini sim2.log %NUM_CLIENTS%
REM IF %ERRORLEVEL% NEQ 0 EXIT /B %ERRORLEVEL%

set /a "LOOP=%NUM_CLIENTS%-1"
pushd ..\LogParser\
  FOR /L %%I IN (0,1,%LOOP%) DO del sim2.%%I.page.html & python logFileToHtmlPlot.py --type=Tester_Async --log=..\NetworkBehaviourSim\sim2.log --startTime=20150101T0800 --session=0000010%%I --output=sim2.%%I 2> ..\NetworkBehaviourSim\simParse%%I.log
  FOR /L %%I IN (0,1,%LOOP%) DO start sim2.%%I.page.html
popd