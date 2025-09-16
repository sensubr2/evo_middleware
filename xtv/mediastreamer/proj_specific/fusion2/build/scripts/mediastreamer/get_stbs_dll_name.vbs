' ReadReg.vbs
' VBScript to read the registry.
' Author Guy Thomas http://computerperformance.co.uk
' Version 1.4 - March 2006
' ----------------------------------------' 
' 
Option Explicit
Dim objShell
Dim strCurrentConfigKey, strCurrentConfigName, strConfigDllKey, strConfigDllName

Set objShell = CreateObject("WScript.Shell")

strCurrentConfigKey = "HKEY_LOCAL_MACHINE\SOFTWARE\NDS Technologies\STBS\Profiles"_
		& "\Copper\Configurations\Example1\MediaHighway Config"

strCurrentConfigName = objShell.RegRead(strCurrentConfigKey) 

strConfigDllKey = "HKEY_LOCAL_MACHINE\SOFTWARE\NDS Technologies\STBS\Profiles"_
		& "\Copper\MediaHighways\" & strCurrentConfigName & "\MediaHighway Library"

strConfigDllName = objShell.RegRead(strConfigDllKey) 

Wscript.Echo strConfigDllName

WScript.Quit
