'********************************************************************
'   Author     :  nishanthcv@nds.com
'   Team       :  MHC Graphics Engine - iTVEngines (NDS India)
'   Description:  Script file to compile and build iTV components targetting
'                 an MHDK release.  The script works only for Unified simulator
'                 based on Core4 and DV3 infrastructure.
'   Dated      :  21-09-2007
'		          [Sreenath]Modified on 17-92008 for integrating MHDK with Cruise control. CQ#249647
'********************************************************************

Option Explicit

'***********************************************
'Configurable constants
'***********************************************
const VC9TOOLS_ENV_SCRIPT_PATH = "C:\Program Files\Microsoft Visual Studio 9.0\VC\bin\vcvars32.bat"

const VC6TOOLS_ENV_SCRIPT_PATH = "C:\Program Files\Microsoft Visual Studio\VC98\Bin\VCVARS32.BAT"

Dim MHDK_ProjectWorkspacePath
Dim BuildRootPath
Dim currentTime

Dim shellObj
Dim envObj
Dim buildLogFile
Dim selectedConfigMode
Dim argumentCount
Dim FileSysObj
Dim PathToMHDKCoreEXE
Dim PathToPlatformDll
Dim PathToReleaseIntermediateFiles
Dim PathToDebugIntermediateFiles
Dim PathToJavaDocIndex
Dim isNF
Dim isUnifiedSim
Dim PASS
Dim FAIL
Dim BuildState
Dim ComponentSelected
Dim BuildType
Dim componentMap
Dim VcprojPath
Dim BuildMode

PASS = 0
FAIL = 1
Set componentMap = CreateObject("Scripting.Dictionary")
 ' Creating mapping of vcproj to components
componentMap.Add "code.vcproj", "BMOCK_TEST" ' This will build EpgEng40 also
'componentMap.Add "AppEng40.vcproj", "EPGENGINE"
'componentMap.Add "GamesEngine.vcproj", "EPGENGINE" ' GamesEngine is seperate baseline
'componentMap.Add "SINOFONT.vcproj", "GRAPHICS"
'componentMap.Add "GIFLib.vcproj", "GRAPHICS"
'componentMap.Add "borazone.vcproj", "GRAPHICS"
'componentMap.Add "DaVinci2Wrapper.vcproj", "GRAPHICS"
'componentMap.Add "Davinci3.vcproj", "GRAPHICS"
'componentMap.Add "FontFusion.vcproj", "GRAPHICS"
'componentMap.Add "GUIGFXWrapper.vcproj", "GRAPHICS"
'componentMap.Add "JPEGLib.vcproj", "GRAPHICS"
'componentMap.Add "panorama.vcproj", "GRAPHICS"
'componentMap.Add "PNGLib.vcproj", "GRAPHICS"
'componentMap.Add "Zlib.vcproj", "GRAPHICS"
'componentMap.Add "Animagik.vcproj", "GRAPHICS"
'componentMap.Add "iEngLib40.vcproj", "iTVENGINE"	 
'componentMap.Add "appmgr40.vcproj", "iTVENGINE"
'componentMap.Add "Browse40.vcproj", "iTVENGINE"
'componentMap.Add "jscrpt40.vcproj", "iTVENGINE"

BuildType="Solution" ' Default to build the Solution
ComponentSelected="" 'No component selected by default

BuildState = FAIL
'Default mode
selectedConfigMode = "Release|Win32"

'Shell instance to be used by subroutines
Set shellObj = WScript.CreateObject("WScript.Shell")
'Environment instance to be used by subroutines
Set envObj = shellObj.Environment("PROCESS")
envObj("FEATURE_VOD") = "0"

isNF="NF_OFF"
isUnifiedSim="UNIFIEDSIM_OFF"

'Evaluating the arguments
EvaluateArguments()

'Getting the inputs required for build
BuildRootPath = GetBuildOptionsFromUser()

currentTime = Now()
buildLogFile = BuildRootPath & "MHC_ENGINES\animagik\v3_0\testcases\unittest\" & "BuildLog_" & Day(currentTime) & "_" & Month(currentTime) & "_" & Year(currentTime) & _
               "_" & Hour(currentTime) & "." & Minute(currentTime) & "." & Second(currentTime)  & ".txt"
			   

'Path to MHDK Core exe. This file is created as an output of the build process.
PathToMHDKCoreEXE = BuildRootPath & "MHC_ENGINES\MHDK\Release\MHDKCore.exe"

'Path to Platform.dll This file is created as an output of the build process.
PathToPlatformDll  = BuildRootPath & "MHC_ENGINES\MHDK\Release\Platform.dll"

'Path to Release mode Intermediate Files.These files are created as an output of the build process.
PathToReleaseIntermediateFiles = BuildRootPath & "MHC_ENGINES\MHDK\Simulator\Release_sim"
'Path to Debug mode Intermediate Files.These files are created as an output of the build process.
PathToDebugIntermediateFiles = BuildRootPath & "MHC_ENGINES\MHDK\Simulator\Debug_sim"

'Path to Index.html for Java Docs. This file is created as an output of the Java doc command.
PathToJavaDocIndex = BuildRootPath & "MHC_ENGINES\MHDK\Release\VMEngine\doc\index.html"

'Shell instance to be used by subroutines
Set shellObj = WScript.CreateObject("WScript.Shell")

'Clear the earlier existing MHDKCore.exe
Set FileSysObj = CreateObject("Scripting.fileSystemObject")

On Error Resume Next
Call ClearIntermediateFiles()
If Err.Number > 0 Then
	WScript.Echo "Error Clearing Intermediate Files"
End If
On Error GoTo 0

'Create version.h
'Call VersionHeader() ' No more required. Handled from System40.vcproj

If BuildType = "Component" Then
Call BuildComponent()
Else 
'Building the MHDK executable
Call BuildMHDKExe(selectedConfigMode , VcprojPath)
End If
Call ShowBuildCompletionMsg()

WScript.Quit(BuildState)
'***********************************************
' Routines and Functions follows
'***********************************************


Sub ClearIntermediateFiles()

	Dim fsObj
	Dim antPath, itvpackagesPath
	Dim zipFilePath, fdrFilePath, PathTomchaiHeadersFiles, PathTomchaiCodeFile, basefdrHeadersFiles
	Dim PathToFilesToDelete
	
	Set fsObj = WScript.CreateObject("Scripting.FileSystemObject")

	If (FileSysObj.FileExists(PathToMHDKCoreEXE)) Then
		FileSysObj.DeleteFile(PathToMHDKCoreEXE)
	End If
	'Clear existing Platform.dll
	If (FileSysObj.FileExists(PathToPlatformDll)) Then
		FileSysObj.DeleteFile(PathToPlatformDll)
	End If
	'Clear Release mode intermediate files
	If (FileSysObj.FolderExists(PathToReleaseIntermediateFiles)) Then
	        'Trying to delete the folder fails. Instead delete all files.
		PathToFilesToDelete = PathToReleaseIntermediateFiles & "\*.*"
		FileSysObj.DeleteFile PathToFilesToDelete,True
	End If
	'Clear Release mode intermediate files
	If (FileSysObj.FolderExists(PathToDebugIntermediateFiles)) Then
	        'Trying to delete the folder fails. Instead delete all files.
		PathToFilesToDelete = PathToDebugIntermediateFiles & "\*.*"
		FileSysObj.DeleteFile PathToFilesToDelete,True
	End If
	'Clear the earlier existing Java Doc Index.html
	If (FileSysObj.FileExists(PathToJavaDocIndex)) Then
		FileSysObj.DeleteFile PathToJavaDocIndex,True
	End If

	antPath  = BuildRootPath & "MHC_ENGINES\EpgEngine\Java\build\ant"
	itvpackagesPath = BuildRootPath & "MHC_ENGINES\EpgEngine\Java\build\itvpackages"
	PathTomchaiHeadersFiles  = BuildRootPath & "MHC_ENGINES\MCHAI_VMENGINE\mchai\common"
	PathTomchaiCodeFile  = BuildRootPath & "MHC_ENGINES\MCHAI_VMENGINE\mchai\code\native\src\nat_intf.c"

	If (fsObj.FolderExists(antPath)) Then
	Call fsObj.DeleteFolder(antPath, True)
		If (fsObj.FolderExists(itvpackagesPath)) Then
		   Call fsObj.DeleteFolder(itvpackagesPath, True)
		End If
	End If

	zipFilePath = BuildRootPath & "MHC_ENGINES\EpgEngine\Java\build\classes.zip"
	If (fsObj.FileExists(zipFilePath)) Then
	   'Remove the existing zip file
	   Call fsObj.DeleteFile(zipFilePath, True)
	End If
	fdrFilePath = BuildRootPath & "MHC_ENGINES\EpgEngine\Java\build\classes.fdr"
	If (fsObj.FileExists(fdrFilePath)) Then
	   'Remove the existing zip file
	   Call fsObj.DeleteFile(fdrFilePath, True)
	End If

	zipFilePath = BuildRootPath & "MHC_ENGINES\MHDK\Release\VMEngine\classes.zip"
	If (fsObj.FileExists(zipFilePath)) Then
	   'Remove the existing zip file
	   Call fsObj.DeleteFile(zipFilePath, True)
	End If
	fdrFilePath = BuildRootPath & "MHC_ENGINES\MHDK\Release\VMEngine\classes.fdr"
	If (fsObj.FileExists(fdrFilePath)) Then
	   'Remove the existing zip file
	   Call fsObj.DeleteFile(fdrFilePath, True)
	End If

	If (fsObj.FolderExists(PathTomchaiHeadersFiles)) Then
		basefdrHeadersFiles = PathTomchaiHeadersFiles & "\basefdr.h"
		PathTomchaiHeadersFiles = PathTomchaiHeadersFiles & "\*.h"
		If (fsObj.FileExists(basefdrHeadersFiles)) Then
			Call fsObj.DeleteFile(PathTomchaiHeadersFiles, True)
			'fsObj.deletefile PathTomchaiHeadersFiles, True
		End If
	End If

	If (fsObj.FileExists(PathTomchaiCodeFile)) Then
		Call fsObj.DeleteFile(PathTomchaiCodeFile, True)
	End If

End Sub


Sub EvaluateArguments()
    Dim argumentCount,LCount
    Dim argument
    BuildMode = "RELEASE"
    argumentCount = WScript.Arguments.Count

        For LCount = 0 to (argumentCount-1)
            argument = WScript.Arguments(LCount)
            If argument = "/?" Or argument = "-h" Or _
                argument = "-help" Or argument = "help" Then
                ShowUsage()
                WScript.Quit(PASS)
            ElseIf argument = "-r" Or argument = "-R" Then
				BuildMode = "RELEASE"
            ElseIf argument = "-d" Or argument = "-D" Then
				BuildMode = "DEBUG"

            ElseIf argument = "-vod" Or argument = "-VOD" Then
                envObj("FEATURE_VOD") = "1"
'            ElseIf argument = "-droid" Or argument = "-DROID" Then
 '               envObj("FEATURE_DROID") = "1"
            ElseIf argument = "-netfront" Or argument = "-NETFRONT" Then
                isNF="NF_ON"
			ElseIf argument = "-unifiedsim" Or argument = "-UNIFIEDSIM" Then
                isUnifiedSim="UNIFIEDSIM_ON"
			ElseIf argument = "-EPGENGINE" Or argument = "-epgengine" Then
                ComponentSelected ="EPGENGINE"
				BuildType = "Component"
			ElseIf argument = "-GRAPHICS" Or argument = "-graphics" Then
				ComponentSelected = "GRAPHICS"
				BuildType = "Component"
			ElseIf argument = "-ITVENGINE" Or argument = "-itvengine" Then
				ComponentSelected = "iTVENGINE"
				BuildType = "Component"				
				
            Else
                WScript.Echo "Invalid argument, please try /? or -help"
                WScript.Quit(PASS)
            End If
            argumentCount = argumentCount - 1
        Next

		If(isUnifiedSim="UNIFIEDSIM_ON")Then
			If(BuildMode = "DEBUG")Then
				selectedConfigMode = "Win32 Debug"
			Else
				selectedConfigMode = "Win32 Release"
			End if
		Else
			If(BuildMode = "DEBUG") Then
				selectedConfigMode = "Debug|Win32"
			Else
				selectedConfigMode = "Release|Win32"
			End if
		End if


End Sub

Sub ShowUsage()
    WScript.Echo "Usage: cscript BuildUnifiedSim.vbs"
    WScript.Echo "The script builds the MHDK (Unified) Simulator from a given codebase for ADE."
	WScript.Echo "-UNIFIEDSIM Builds the MHDK (Unified) Simulator from a given codebase in the old windows format."
    WScript.Echo "The user can choose between Release and Debug mode configuration for the build."
    WScript.Echo "Options"
    WScript.Echo "-------"
    WScript.Echo "'-r' or '-R' 			 To build MHDK in Release mode"
    WScript.Echo "'-d' or '-D' 			 To build MHDK in Debug mode"
    WScript.Echo "'-vod' or '-VOD' 		 To build VOD MHDK simulator."
'    WScript.Echo "'-droid' or '-DROID' 		 To build Droid MHDK simulator."
    WScript.Echo "'-netfront' or '-NETFRONT'  	 To build NetFront MHDK simulator."
	WScript.Echo "'-epgengine' or '-EPGENGINE' 	 To build the EPGEngine component."
    WScript.Echo "'-graphics' or '-GRAPHICS'  	 To build the GRAPHICS component"
    WScript.Echo "'-itvengine' or '-ITVENGINE' 	 To build the ITVENGINE component"
    WScript.Echo vbCrLf & "By default Release mode is used."
    WScript.Echo vbCrLf & "The build messages are logged in - [rootpath]\MHC_ENGINES\MHDK\MHDK_BuildLog_[date]_[time].txt"
    WScript.Echo "For further clarifications contact iTVEngines group (NDS India)."
	Wscript.Echo vbCrLf & "For Eg: cscript BuildUnifiedSim.vbs -r -epgengine -vod will build the EPGENGINE component in RELEASE mode with FEATURE VOD enabled" 
	Wscript.Echo vbCrLf & "For Eg: cscript BuildUnifiedSim.vbs -D -GRAPHICS will build the GRAPHICS component in DEBUG mode."
End Sub

Function GetBuildOptionsFromUser()
    Dim  fsObj, currentLocation, rootPath
    GetBuildOptionsFromUser = ""
    currentLocation = left(WScript.ScriptFullName,(Len(WScript.ScriptFullName))-(len(WScript.ScriptName)))

    'Forming the Project workspace path
    if (isNF = "NF_OFF") Then
    	MHDK_ProjectWorkspacePath = currentLocation & "UnitTest.sln"
    Else
    	MHDK_ProjectWorkspacePath = currentLocation & "UnitTest.sln"
    End If
    'WScript.Echo vbCrLf & vbCrLf & inputStr

    'Validate the codebase tree
    Set fsObj = WScript.CreateObject("Scripting.FileSystemObject")
    If NOT (fsObj.FileExists(MHDK_ProjectWorkspacePath)) Then
        WScript.Echo "Invalid codebase path.  Failed in finding the project workspace." & vbCrLf & "Exiting."
        Set fsObj = Nothing
        WScript.Quit(FAIL)
    End If

    rootPath = InStr(MHDK_ProjectWorkspacePath, "MHC_ENGINES")
    rootPath = Mid(MHDK_ProjectWorkspacePath, 1, (rootPath-1))
    GetBuildOptionsFromUser = rootPath
End Function

Sub ShowBuildCompletionMsg()
    Dim cmdString
    WScript.Echo "Please see the logs to ensure the successful completion."
    'Opening the log file in notepad
    Call shellObj.Run("notepad " & buildLogFile, 1, False)
	If(BuildType = "Component")Then
		call CheckLib()
	Else
	
		If (FileSysObj.FileExists(PathToMHDKCoreEXE) And FileSysObj.FileExists(PathToPlatformDll)) Then
			If (FileSysObj.FileExists(PathToJavaDocIndex)) Then
				WScript.Echo "Build Process completed !" & vbCrLf
				WScript.Echo "Make Complete"
				BuildState = PASS
			Else
				BuildState = FAIL
			End If
		Else
			BuildState = FAIL
		End If
	End If
End Sub

Sub ExecuteBuildCmdString(projectName, cmdString)
    Dim scriptExecObj
    Set scriptExecObj = shellObj.Exec(cmdString)
    Do While scriptExecObj.Status = 0
        'Waiting for the child process to complete
        WScript.Sleep 100
    Loop
    TerminateDevEnv(scriptExecObj.ProcessID)
End Sub

Sub TerminateDevEnv(ProcessID)
    'Kill the devenv process as it creates lock on obj files
	Dim cmdString
    cmdString = "TASKKILL /F /PID " & ProcessID
    Call shellObj.Run(cmdString, 0, True)
End Sub

Sub BuildMHDKExe(configMode , VcprojPath)
    Dim cmdString
    Dim scriptExecObj
    Dim projectName
    Dim currentLocation

    'Build all the projects
	MHDK_ProjectWorkspacePath = ""
	currentLocation = left(WScript.ScriptFullName,(Len(WScript.ScriptFullName))-(len(WScript.ScriptName)))
	shellObj.currentDirectory = currentLocation
    if (isNF = "NF_OFF") Then
		projectName = "UnitTest"
		If(isUnifiedSim="UNIFIEDSIM_OFF")Then
			If(BuildType = "Component")Then
			projectName = ComponentSelected
				MHDK_ProjectWorkspacePath = VcprojPath
				cmdString = """" & VC9TOOLS_ENV_SCRIPT_PATH & """ && devenv /Rebuild """ &  selectedConfigMode & """ """ & "UnitTest.sln " & """/Project """ & MHDK_ProjectWorkspacePath & """ 1>>""" & buildLogFile & """"
			Else 
				MHDK_ProjectWorkspacePath = "UnitTest.sln"
				cmdString = """" & VC9TOOLS_ENV_SCRIPT_PATH & """ && devenv /Rebuild """ &  configMode & """ """ &  MHDK_ProjectWorkspacePath & """ 1>>""" & buildLogFile & """"
			End If
		Else
			MHDK_ProjectWorkspacePath = "UnitTest.mak"
			cmdString = """" & VC6TOOLS_ENV_SCRIPT_PATH & """ && nmake /A /B /x err.txt /f """ & MHDK_ProjectWorkspacePath & """ CFG=""" & projectName & " - " & configMode & """ 1>>""" & buildLogFile & """"	
		End If
    Else
		projectName = "MHDKTrueColour_Netfront"
		MHDK_ProjectWorkspacePath = "MHDKTrueColour_NetFront.sln"
		cmdString = """" & VC9TOOLS_ENV_SCRIPT_PATH & """ && devenv /Rebuild """ &  configMode & """ """ &  MHDK_ProjectWorkspacePath & """ 1>>""" & buildLogFile & """"

    End If

	On Error Resume Next
    WScript.Echo "Build progressing (" & projectName & "), please wait ..." & vbCrLf
   	Call ExecuteBuildCmdString(projectName, cmdString)
	On Error GoTo 0

    DumpLogToConsole()
 End Sub

Sub DumpLogToConsole()
    Dim cmdStr
    Dim objFileSystem
    Dim objInputFile
    Dim strData
    Dim inputData

            WScript.Sleep 100
            Set objFileSystem = CreateObject("Scripting.fileSystemObject")

            if objFileSystem.FileExists(buildLogFile) Then
                        Set objInputFile = objFileSystem.OpenTextFile(buildLogFile, 1)
                        ' read everything in an array
                        inputData = Split(objInputFile.ReadAll, vbNewline)
                        For each strData In inputData
                            WScript.Echo strData
                        Next
                        objInputFile.Close
            End If
            Set objFileSystem = Nothing
End Sub

Sub VersionHeader()
    Dim versionToolSrcpath, versionDestPath
	Dim cmdString
    Dim projectName
	Dim CurrDirName

	versionToolSrcPath  = BuildRootPath & "MHC_ENGINES\MHDK\Tools\VersionTool"
    versionDestPath = BuildRootPath & "MHC_ENGINES\MHDK\Simulator\INCLUDE"
	projectName = "MHDKTrueColour"
'	cmdString = "ccperl " & versionToolSrcPath & " " & versionDestPath
	CurrDirName = shellObj.CurrentDirectory

	shellObj.CurrentDirectory = versionToolSrcPath
	cmdString = "ccperl versions.pl " & versionDestPath

	WScript.Echo "Creating Version.h please wait ..." & vbCrLf
   	Call ExecuteBuildCmdString(projectName, cmdString)
End Sub	

Sub BuildComponent()
	Dim iterComponentName, iterVcProjName, index
	iterComponentName = componentMap.items
	iterVcProjName = componentMap.Keys
	For index = 0 To componentMap.Count -1 ' Iterate the array.
		  If iterComponentName(index) = ComponentSelected Then
			' Found the component. Trigger build for this VCProj
			VcprojPath = iterVcProjName(index)
			Call BuildMHDKExe(selectedConfigMode , VcprojPath )
		  End If
	Next
End Sub	

Sub CheckLib()
	Dim iterComponentName, iterVcProjName, index
	Dim libPath, Path , ReplacePath
	
	If BuildMode = "RELEASE" Then 
		Path = PathToReleaseIntermediateFiles
	ElseIf BuildMode = "DEBUG" Then
		Path = PathToDebugIntermediateFiles
	End If	
	
	iterComponentName = componentMap.items
	iterVcProjName = componentMap.Keys
	BuildState = FAIL
		
	For index = 0 To componentMap.Count -1 ' Iterate the array.
		  If iterComponentName(index) = ComponentSelected Then
			' Found the component. Check the library for this VCProj
			libPath = Path & "\" & iterVcProjName(index)
			ReplacePath = Replace( libPath , ".vcproj" ,".lib" )
			If (FileSysObj.FileExists(ReplacePath)) Then
				BuildState = PASS
			Else 
				BuildState = FAIL
				Exit For
			End If 
		  End If
	Next
	If ComponentSelected ="EPGENGINE" And BuildState = PASS  Then 
		libPath = Path & "\" & "EpgEng40.lib"  ' Check if the EpgEng40.lib has been created.
			Wscript.echo libPath
			If (FileSysObj.FileExists(libPath)) Then
				BuildState = PASS
			Else 
				BuildState = FAIL
			End If	
	End If 	
		
	If BuildState = PASS Then
		Wscript.Echo "Build Passed"
		WScript.Echo "Build Process completed !" & vbCrLf
		WScript.Echo "Please see the logs"
	Else
		BuildState = FAIL
		WScript.Echo "Build Failed,Please check the Logs"
	End If

End Sub