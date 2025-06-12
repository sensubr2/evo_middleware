@echo off
REM no-one uses XP so lets use where - if you are on XP you need to look at http://stackoverflow.com/questions/4781772/how-do-test-if-an-executable-exists-in-the-path-from-a-windows-batch-file
where /q msbuild
if ERRORLEVEL 1 (
  echo msbuild not found in path, You'll have to put msbuild on the path manually.
  echo The path can be found in the output below:

  reg.exe query "HKLM\SOFTWARE\Microsoft\MSBuild\ToolsVersions\4.0" /v MSBuildToolsPath

  echo and can be added to the path using 

  echo set path=%%path%%;"YOUR PATH TO MSBUILD FROM ABOVE"
  echo or you can put it in your evironment variables and forget about it.

  echo Make sure you run this on the command line from the location of the solutions ^(and pray^)
) else (
  call 2008universebuilder.bat
  call 2012universebuilder.bat
)