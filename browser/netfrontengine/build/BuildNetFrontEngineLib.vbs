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

Dim BuildRootPath
Dim currentTime

Dim shellObj
Dim envObj
Dim buildLogFile
Dim selectedConfigMode
Dim PathToNFVersionConfigFolder
Dim PathToNFEngineLibrary
Dim NF_Lib_VERSION
Dim PathToNF_ENGINE
Dim PathToMHC_Engine
Dim PathToIncludeFolder, PathToSourceRoot

Dim PASS
Dim FAIL
Dim BuildState

Dim includePaths	
Dim nfSrcPathList
Dim nfDefines, nfDgbDefines

CONST TemplateVCProj = "MHC_NF_ENGINE_template.vcproj"
CONST TargetVCProj = "MHC_NF_ENGINE.vcproj"

PASS = 0
FAIL = 1

BuildState = FAIL
'Default mode
selectedConfigMode = "Release"
NF_Lib_VERSION = "3_5_3"

'Shell instance to be used by subroutines
Set shellObj = WScript.CreateObject("WScript.Shell")
'Environment instance to be used by subroutines
Set envObj = shellObj.Environment("PROCESS")

'Getting the inputs required for build
BuildRootPath = GetBuildOptionsFromUser()

'Evaluating the arguments
EvaluateArguments()

'Clear Intermediate Files
ClearIntermediateFiles()

'Parse NF make files
ParseNFMakeFiles()



WScript.Quit(PASS)
			   
Sub ShowUsage()
    WScript.Echo "Usage: cscript BuildNetFrontEngineLib.vbs"
    WScript.Echo "The script builds the Netfront Engine Library"
    WScript.Echo "The user can choose between Release and Debug mode configuration for the build."
    WScript.Echo "Options"
    WScript.Echo "-------"
    WScript.Echo "'-NFVER' 			 The Netfront Engine version to build. Example: -NFVER 3_5_3"
    WScript.Echo "'-CFG'	 			 To specify the Configuratuon mode. r for release and d for debug"

    WScript.Echo vbCrLf & "By default Release mode is used."
    WScript.Echo vbCrLf & "The build messages are logged in - MHDKNF_BuildLog_[date]_[time].txt"
    WScript.Echo "For further clarifications contact MHDK group (NDS India)."
	WScript.Echo vbCrLf & "For example"
	WScript.Echo vbCrLf & "cscript BuildNetFrontEngineLib.vbs -NFVER 3_5_3 -CFG R"
	
End Sub

'Read text file
function GetFile(FileName)
  If FileName<>"" Then
    Dim FS, FileStream
    Set FS = CreateObject("Scripting.FileSystemObject")
      on error resume Next
      Set FileStream = FS.OpenTextFile(FileName)
      GetFile = FileStream.ReadAll
  End If
End Function

'Write string As a text file.
function WriteFile(FileName, Contents)
  Dim OutStream, FS

  on error resume Next
  Set FS = CreateObject("Scripting.FileSystemObject")
    Set OutStream = FS.OpenTextFile(FileName, 2, True)
    OutStream.Write Contents
End Function

Function GetBuildOptionsFromUser()
    Dim  fsObj, currentLocation, rootPath, rootPathIdx
    GetBuildOptionsFromUser = ""
    currentLocation = left(WScript.ScriptFullName,(Len(WScript.ScriptFullName))-(len(WScript.ScriptName)))
	'WScript.Echo currentLocation

    GetBuildOptionsFromUser = currentLocation
	
	rootPathIdx = InStr(currentLocation, "MHC_APPLICATION_ENGINES")
    PathToMHC_Engine = Mid(currentLocation, 1, (rootPathIdx-1))
	
	rootPathIdx = InStr(currentLocation, "MHC_NF_ENGINE")
    PathToNF_ENGINE = Mid(currentLocation, 1, (rootPathIdx-1)) & "MHC_NF_ENGINE"
	
End Function

Sub ClearIntermediateFiles()
	Dim fsObj
	Dim NetFrontEngineLibPath, configTempFolder
	
	Set fsObj = WScript.CreateObject("Scripting.FileSystemObject")

	'Path to NetFront Engine Lib. This file is created as an output of the build process.
	if (selectedConfigMode = "Debug") Then
    	NetFrontEngineLibPath = BuildRootPath & "Debug_sim\*.*"
		PathToNFEngineLibrary = BuildRootPath & "Debug_sim\NFEngineProject.lib"
		configTempFolder = BuildRootPath & "Debug_sim"
    Else
    	NetFrontEngineLibPath = BuildRootPath & "Release_sim\*.*"
		PathToNFEngineLibrary = BuildRootPath & "Release_sim\NFEngineProject.lib"
		configTempFolder = BuildRootPath & "Release_sim"
    End If

	On Error Resume Next
	'Clear existing NetFrontEngine Lib
	'If (fsObj.FileExists(NetFrontEngineLibPath)) Then
	'	fsObj.DeleteFile(NetFrontEngineLibPath)
	'	WScript.Echo "Deleted " & NetFrontEngineLibPath
	'End If

	'Delete the Folder
	If (fsObj.FolderExists(configTempFolder)) Then
		fsObj.DeleteFolder(configTempFolder)
		'WScript.Echo "Deleted " & configTempFolder
	End If
	
	'Clear existing TargetVCProj
	If (fsObj.FileExists(TargetVCProj)) Then
		fsObj.DeleteFile(TargetVCProj)
	End If
	If (Err.Number <> 0) Then
		' ---- error occured
		WScript.Echo "Could not Delete Temporary file under " & configTempFolder
		WScript.Echo "Please kill all process using the folder"
		WScript.Quit(FAIL)
	End If

End Sub

Sub EvaluateArguments()
    Dim argumentCount,LCount
    Dim argument,BuildMode, nextargument
	Dim NF_LIB_Location
	Dim fsObj
	
    BuildMode = "RELEASE"
	NF_Lib_VERSION = "4_2"
    argumentCount = WScript.Arguments.Count

        For LCount = 0 to (argumentCount-1)
            argument = WScript.Arguments(LCount)
            If argument = "/?" Or argument = "-h" Or _
                argument = "-help" Or argument = "help" Then
                ShowUsage()
                WScript.Quit(PASS)
            ElseIf 0 = StrComp(argument, "-CFG", 1) Then
				nextargument = WScript.Arguments(LCount+1)
				LCount = LCount + 1
				If nextargument = "d" Or nextargument = "D" Then
					BuildMode = "DEBUG"
				Else
					BuildMode = "RELEASE"
				End If

            ElseIf 0 = StrComp(argument, "-NFVER", 1) Then
                NF_Lib_VERSION = WScript.Arguments(LCount+1)			
				LCount = LCount + 1
            Else
                WScript.Echo "Invalid argument, please try /? or -help"
                WScript.Quit(FAIL)
            End If
            argumentCount = argumentCount - 1
        Next

		If(BuildMode = "DEBUG")Then
			selectedConfigMode = "Debug"
		Else
			selectedConfigMode = "Release"
		End if
		
	PathToNFVersionConfigFolder = BuildRootPath & NF_Lib_VERSION

	Set fsObj = CreateObject("Scripting.FileSystemObject")
	If (fsObj.FolderExists(PathToNFVersionConfigFolder)) Then
	Else
          'If the folder exists
		 Wscript.Echo "NF Version " & NF_Lib_VERSION & " does not exist"
		 WScript.Quit(FAIL)
    End If
	
	'Src folder
	PathToSourceRoot = PathToNF_ENGINE & "\src_" & NF_Lib_VERSION
	If (fsObj.FolderExists(PathToSourceRoot)) Then
	Else
          'If the folder exists
		 Wscript.Echo "Souce Folder " & PathToSourceRoot & " does not exist"
		 WScript.Quit(FAIL)
    End If
	PathToSourceRoot = "./../src_" & NF_Lib_VERSION
	
	PathToIncludeFolder = PathToNF_ENGINE & "\inc_" & NF_Lib_VERSION
	If (fsObj.FolderExists(PathToIncludeFolder)) Then
	Else
          'If the folder exists
		 Wscript.Echo "Include Folder " & PathToIncludeFolder & " does not exist"
		 WScript.Quit(FAIL)
    End If

End Sub


'Find the pattern in the Source and return the string after it unless it encounters a "\t" or " ". 
function extractValue(sSource, pattern)
	Dim result
	Dim patternPos
	Dim valueEndPos
	
	patternPos = InStr (sSource, pattern)
	result = ""
	If patternPos>0 Then 
		patternPos = patternPos + Len(pattern)
		
		valueEndPos = InStr (patternPos, sSource, "	", 1)	'Checking for \t
		
		If valueEndPos = 0 Then
			valueEndPos = InStr (patternPos, sSource, " ", 1)	'Checking for ' '(space)
		End If
		
		If valueEndPos<=0 Then
			result = Mid(sSource, patternPos,Len(sSource))
		ElseIf valueEndPos = patternPos Then
			result = "/."
		Else
			result = Mid(sSource, patternPos,valueEndPos-patternPos)
		End If
	End If
	
	'WScript.Echo valueEndPos & " " & patternPos
	'WScript.Echo " = " & pattern & " =" & result & "---- "
	extractValue = result
End Function

Sub ParseIncludeMakeFile()
	Dim PathToIncludeMake
	Dim fsObj, FileStream
	Dim includeFileContent
	Dim strTextFile, strData, strLine, arrLines
	Dim dirpos
	CONST ForReading = 1
	Dim incFinalLocation, nds_includeFolder
	Dim incFolderRelativeLocation
	Dim incPos, nfEngPos
	
	WScript.Echo "Processing Include Make Files"
	
	Set fsObj = CreateObject("Scripting.FileSystemObject")
	
	'Get the path to \MHC_APPLICATION_ENGINES\MHC_NF_ENGINE\inc_<version>
	
	incFinalLocation = PathToNF_ENGINE & "\h"
	
	If (fsObj.FolderExists(incFinalLocation)) Then
		Call fsObj.DeleteFile(incFinalLocation & "\*.*")
		Call fsObj.DeleteFolder(incFinalLocation, True)
	End If
	
	'copy to out folder
	Call fsObj.CopyFolder(PathToIncludeFolder, incFinalLocation, True)
	'rename the nds_config_general folder to nds
	nds_includeFolder = incFinalLocation & "\nds" 
	
	Call fsObj.MoveFolder(incFinalLocation & "\nds_config_general", nds_includeFolder)
	
	'Configure this path
	incPos = InStr(incFinalLocation, "\h")
	nfEngPos = Len(incFinalLocation)
    incFolderRelativeLocation = Mid(incFinalLocation, incPos+1, nfEngPos)
	incFolderRelativeLocation = "./../" & incFolderRelativeLocation
	'BuildRootPath & NF_Lib_VERSION
	PathToIncludeMake = PathToNFVersionConfigFolder & "\nf_inc.mk"
	
	If (fsObj.FileExists(PathToIncludeMake)) Then
	Else
          'If the folder exists
		 Wscript.Echo "NF Version Include make file does not exist"
		 WScript.Quit(FAIL)
    End If
	
	on error resume Next
	Set FileStream = fsObj.OpenTextFile(PathToIncludeMake,ForReading)
	strData = FileStream.ReadAll
	
	'Split the text file into lines
	arrLines = Split(strData,vbCrLf)

	includePaths = ""
	'Step through the lines
	For Each strLine in arrLines
		'wscript.echo strLine
		strData = extractValue(strLine,"-I ${INC_DIRNAME}")
		If (Len(strData) > 0) Then
			strData = incFolderRelativeLocation & strData
		Elseif (Len(strData) = 0) Then
			strData = extractValue(strLine,"-I ${SRC_DIRNAME}")
			If (Len(strData) > 0) Then
				strData = PathToSourceRoot & strData
			End If
			'WScript.Echo strData
		End If
		
		strData = ReplaceInString(strData, "/", "\")
		dirpos = InStr (strData, "\")
		
		If dirpos>0 Then
			'WScript.Echo strData
			includePaths = includePaths & strData & ";"
		End If
	Next
	'WScript.Echo includePaths
	WScript.Echo "Processing Include Make Files Done"
	
End Sub

Sub ParseDefinesMakeFile()
	Dim PathToMakeFile
	Dim fsObj, FileStream
	Dim includeFileContent
	Dim strTextFile, strData, strLine, arrLines
	Dim dirpos
	CONST ForReading = 1

	WScript.Echo "Processing Defines Make File"
	
	'BuildRootPath & NF_Lib_VERSION
	PathToMakeFile = PathToNFVersionConfigFolder &"\nf_def.mk"
	
	Set fsObj = CreateObject("Scripting.FileSystemObject")
	
	If (fsObj.FileExists(PathToMakeFile)) Then
	Else
          'If the folder exists
		 Wscript.Echo "NF Version Include make file does not exist"
		 WScript.Quit(FAIL)
    End If
	
	on error resume Next
	Set FileStream = fsObj.OpenTextFile(PathToMakeFile,ForReading)
	strData = FileStream.ReadAll
	
	'Split the text file into lines
	arrLines = Split(strData,vbCrLf)

	nfDefines = ""
	'Step through the lines
	For Each strLine in arrLines
		'WScript.echo strLine
		strData = extractValue(strLine,"NF_DEF+=-D")
		If Len(strData) > 0 Then
			nfDefines = nfDefines & strData & ";"
		End If
	Next
	'Currently Not implementing it. Will revisit
	'WScript.Echo nfDefines
	
	FileStream.Close()
	
	' Parse the debug make files
	
	PathToMakeFile = PathToNFVersionConfigFolder &"\nf_def_dgb.mk"
	
	Set FileStream = fsObj.OpenTextFile(PathToMakeFile,ForReading)
	strData = FileStream.ReadAll
	
	'Split the text file into lines
	arrLines = Split(strData,vbCrLf)

	nfDgbDefines = nfDefines
	
	'Step through the lines
	For Each strLine in arrLines
		'WScript.echo strLine
		strData = extractValue(strLine,"NF_DEF+=-D")
		If Len(strData) > 0 Then
			nfDgbDefines = nfDgbDefines & strData & ";"
		End If
	Next
	'Currently Not implementing it. Will revisit
	'WScript.Echo nfDgbDefines
	
	FileStream.Close()
	
	WScript.Echo "Processing Define Make File Done"
End Sub

Sub ParseSourceMakeFile()
	Dim PathToSrcMakeFile
	Dim fsObj, FileStream
	Dim includeFileContent
	Dim strTextFile, strData, strLine, arrLines
	Dim dirpos, startChar

	CONST FileEntryStart = "<File	RelativePath="""
	CONST FileEntryEnd = "></File>"
	CONST ForReading = 1
	
	WScript.Echo "Processing Source Make File"
	
	'BuildRootPath & NF_Lib_VERSION
	PathToSrcMakeFile = PathToNFVersionConfigFolder &"\nf_src.mk"
	
	Set fsObj = CreateObject("Scripting.FileSystemObject")
	
	If (fsObj.FileExists(PathToSrcMakeFile)) Then
	Else
          'If the folder exists
		 Wscript.Echo "NF Version Include make file does not exist"
		 WScript.Quit(FAIL)
    End If
	
	on error resume Next
	Set FileStream = fsObj.OpenTextFile(PathToSrcMakeFile,ForReading)
	strData = FileStream.ReadAll
	
	'Split the text file into lines
	arrLines = Split(strData,vbCrLf)
	
	nfSrcPathList = ""
	'Step through the lines
	For Each strLine in arrLines
		'wscript.echo strLine
		startChar = Left(strLine, 1)
		
		If startChar = "#" Then
		Else
		strData = extractValue(strLine,"NF_SOURCE_C_FILES+=")
		
		strData = ReplaceInString(strData, "/..${SRC_DIR}", PathToSourceRoot)
		strData = ReplaceInString(strData, "/", "\")
		
		dirpos = InStr (strData, "\")
		
		If dirpos>0 Then
		'WScript.Echo strData
			strData = FileEntryStart & strData & """" & FileEntryEnd
			nfSrcPathList = nfSrcPathList & strData & vbCRLF
		End If
		End If
		'WScript.Echo strData
	Next
	'Currently Not implementing it. Will revisit
	'WScript.Echo nfSrcPathList
	FileStream.Close
	WScript.Echo "Processing Source Make File Done"
End Sub

Function ReplaceInString(sSource, patrn, replStr)
	Dim regEx 
	Dim tempStr, part
	Dim pos, len
	Dim arrParts
	' Create regular expression.
	Set regEx = New RegExp
	regEx.Pattern = patrn
	regEx.IgnoreCase = True

	'WScript.Echo "Starting Replace " & sSource & " " & patrn & " " & replStr
	pos = InStr(sSource, patrn)
	arrParts = Split(sSource,patrn)
	tempStr = ""
	len = UBound (arrParts) - LBound(arrParts)
	'WScript.Echo len
	pos = 0
	For Each part in arrParts
		If (len = pos) Then
			tempStr = tempStr & part
		Else
			tempStr = tempStr & part & replStr
		End If
		pos = pos + 1
	Next
	'WScript.Echo tempStr
	' Make replacement.
	ReplaceInString = tempStr
End Function

Sub InsertInTemplate()
	Dim templateFile
	Dim OutFile
	Dim fso, strData, arrLines, strLine,includePos
	
	Set fso = CreateObject("Scripting.FileSystemObject")
	
	Set templateFile = fso.OpenTextFile(TemplateVCProj, 1)
	Set OutFile = fso.OpenTextFile(TargetVCProj, 2, True)
	
	strData = templateFile.ReadAll
	
	'Split the text file into lines
	arrLines = Split(strData,vbCrLf)

	'Step through the lines
	For Each strLine in arrLines

		If InStr(strLine, "@NF_INLCUDE_PATHS@") > 0 Then 
			strLine = ReplaceInString(strLine,"@NF_INLCUDE_PATHS@", includePaths)
			OutFile.WriteLine strLine
		ElseIf InStr(strLine, "@NF_C_FILE_LIST@") > 0 Then 
			strLine = ReplaceInString(strLine,"@NF_C_FILE_LIST@", nfSrcPathList)
			OutFile.WriteLine strLine
		ElseIf InStr(strLine, "@NF_DEFS@") > 0 Then 
			strLine = ReplaceInString(strLine,"@NF_DEFS@", nfDefines)
			OutFile.WriteLine strLine
		ElseIf InStr(strLine, "@NF_DBG_DEFS@") > 0 Then 
			strLine = ReplaceInString(strLine,"@NF_DBG_DEFS@", nfDgbDefines)
			OutFile.WriteLine strLine
		Else
			OutFile.WriteLine strLine
		End If
		
	Next
	
	OutFile.Close
	templateFile.Close
End Sub

Sub ExecuteBuildCmdString(projectName, cmdString)
    Dim scriptExecObj
    Set scriptExecObj = shellObj.Exec(cmdString)
	shellObj.Run(cmdString)'shellObj.Exec(cmdString)
	WScript.Echo "Please check logs for errors @ " & buildLogFile
    'WScript.Echo "Build progressing (" & projectName & "), please wait ..." & vbCrLf
    'Do While scriptExecObj.Status = 0
        'Waiting for the child process to complete
	'	Wscript.StdOut.Write "."
    '    WScript.Sleep 100
    'Loop
	WScript.echo vbCrLf
End Sub

Sub BuildProject()
	Dim cmdString
	Dim projectName
	
	'WScript.Echo "Starting Build for " & TargetVCProj

	currentTime = Now()	
	buildLogFile = BuildRootPath & "MHDKNF_BuildLog_" & Day(currentTime) & "_" & Month(currentTime) & "_" & Year(currentTime) & _
               "_" & Hour(currentTime) & "." & Minute(currentTime) & "." & Second(currentTime)  & ".txt"
	
	'WScript.Echo "Logs being dumped at " & buildLogFile
	
	projectName = "MHC_NF_ENGINE"
	cmdString = """" & VC9TOOLS_ENV_SCRIPT_PATH & """ && devenv " & TargetVCProj & " /Rebuild " & selectedConfigMode & " /out " & buildLogFile
	Call ExecuteBuildCmdString(projectName, cmdString)
End Sub

Sub ValidateOutput()
	' Currently empty. 
	'Need to validate based of final implement
	Dim fso
	
	Set fso = CreateObject("Scripting.FileSystemObject")
	
	If fso.FileExists(PathToNFEngineLibrary) Then
		' Build is sucess
		WScript.Echo "BUILD SUCCESS: Library created at " & PathToNFEngineLibrary
	Else
		' Build Failed
		WScript.Echo "BUILD FAILED: Logs present at " & buildLogFile
	End If
End Sub

Sub ParseNFMakeFiles()
	'Prepare include File list and enter into the file MHC_NF_ENGINE.vcproj
	ParseIncludeMakeFile()
	'Prepare Defines File list and enter into the file MHC_NF_ENGINE.vcproj
	ParseDefinesMakeFile()
	'Prepare source File list and enter into the file MHC_NF_ENGINE.vcproj
	ParseSourceMakeFile()
	
	'Parse and Create the VCProj
	InsertInTemplate()
	
	'Build the VCPROJ
	BuildProject()
	
	'Check for Library. Currently not validating as it is not a synchronous build.
	'ValidateOutput()
End Sub