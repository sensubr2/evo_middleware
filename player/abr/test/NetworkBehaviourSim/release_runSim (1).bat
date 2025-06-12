@echo off

..\..\vs\ReleaseWithLogging\11.0\NetworkBehaviourSim Sim.ini sim1.log
IF %ERRORLEVEL% NEQ 0 EXIT /B %ERRORLEVEL%

pushd ..\LogParser\
  del sim1.page.html
  python logFileToHtmlPlot.py --type=Tester_Async --log=..\NetworkBehaviourSim\sim1.log --startTime=20150101T0800 --output=sim1 2> ..\NetworkBehaviourSim\simParse.log
  start sim1.page.html
popd