'-----------------------------------------------------------------------+ 
'	FOOTER CHANGE:						    	'		
'								    	'
'	This sub-routine replaces the old "Sub Main()".		    	'		
'	"Sub Main()" is now used as the entry point to the test.    	'
'	The actual test logic should go into this sub-routine.	    	'
'	"Initialize()" and "TearDown()" are called from "Sub Main()".	'
'	"Sub Main()" appears directly below.				'
'-----------------------------------------------------------------------+
Sub TestMain()
targetFile = IniFilePath+"aophysb1.txt"
	FormatFile = IniFilePath+"Clearnv_Format.txt"
	StreamSyncFile = IniFilePath+"CI_streamsync.txt"
	Flashmorepg =  IniFilePath+"CI_mor_epg.txt"

'************************************************************************************************************************************************************************
	StartStep("Step 1: Run the drivers on the box.")
	pass = True
'************************************************************************************************************************************************************************
	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
    StartTimeInput = Res.ResponseString

	Set Res = EA.Debug.epgFlash(targetFile)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to send target specific command file!!") Then Exit Sub
		pass = False
	Else
		Set Res = IEX.Wait(30)
	End If

	If pass = True Then
		PassStep("Step 1")
		'************************************************************************************************************************************************************************
		StartStep("Step 2: Run Stream synch utility ")
		pass = True
		'************************************************************************************************************************************************************************
		Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
		StartTimeInput = Res.ResponseString

		Set Res = 	EA.Debug.epgFlash(StreamSyncFile)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to send stream sync command!!") Then Exit Sub
			Pass = False
		Else
		'	Verifying for Stream Syncronisation
			Set Res = EA.Debug.FindTrace("STREAM_SYNC",StartTimeInput,7260.0000,StoreString)
			If Not Res.CommandSucceeded Then
				If FailStep("Failed To Verify Exiting from Stream Sync,  IEX - Stream Sync - Failed") Then Exit Sub
				pass = False
			Else
				Set Res = IEX.LogComment("Runing the Stream synch utility completes !!!",True,False,False,"12","BLUE")
			End If
		End If

		If pass = True Then
			PassStep("Step 2")
			'************************************************************************************************************************************************************************
			StartStep("Step 3: Run format utility ")
			pass = True
			'************************************************************************************************************************************************************************
			Set Res = 	EA.Debug.epgFlash(FormatFile)
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to send format command!!") Then Exit Sub
				Pass = False
			Else
				'Verifying for format completion
				Set Res = EA.Debug.FindTrace("FORMAT_END",StartTimeInput,120.0000,StoreString)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed To Verify format disk!!!") Then Exit Sub
					pass = False
				Else
					Set Res = IEX.LogComment("Runing the format utility completes !!!",True,False,False,"12","BLUE")
				End If
			End If

			If pass = True Then
				PassStep("Step 3")
				'************************************************************************************************************************************************************************
				StartStep("Step 4 : Flash image on the box ")
				pass = True
				'************************************************************************************************************************************************************************
				'Launching Application
				Set Res = EA.Debug.epgFlash(Flashmorepg)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to flash the image file !!") Then Exit Sub
					Pass = False
				End If

				If pass = True Then
					PassStep("IEX - Flashing the box  - Passed")
				End If
			End If
		End If
	End If
	'************************************************************************************************************************************************************************
	Set Res = IEX.LogComment("VERIFYING DROID RESULT SUMMARY",False,False,False,"12","BLUE") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""IEX.LogComment('VERIFYING DROID RESULT SUMMARY',False,False,False,'12','BLUE')"".") Then Exit Sub

	Dim totalSuiteCount, totalTestCaseCount, totalPassCount, totalFailCount, totalErrorCount

	totalSuiteCount = "0"
	totalTestCaseCount = "0"
	totalPassCount = "0"
	totalFailCount = "0"
	totalErrorCount = "0"

		'wait for a max of 10 hours to check for DROID log
	Dim found
	found = False
	Dim times
	times = 3600  '10 hours = 10*3600
	While found = False And times > 0
		Set Res = EA.Debug.FindTrace("CICHECKPOINT",StartTimeInput,0.00000,StoreString) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.FindTrace('ONE_MOMENT','StartTimeInput',0.00000,StoreString)"".") Then Exit Sub
		If Not Res.CommandSucceeded Then
			'Set res=IEX.SendToIex("GET_DATE_AND_TIME")
			'StartTimeInput=res.ResponseString
		Else
			found = True
		End If
		IEX.Wait(10)
		times = times -1
	Wend

	If found = False Or times < 0 Then
	 	FailStep("Failed waiting for 'CI CHECKPOINT' from the Droid Test")
	 	Exit Sub
	Else
		If( InStr(1, LCase(StoreString), LCase("CI_CHECKPOINT TEST PASSED")) = 0) Then
			FailStep("Failed:"+ StoreString)
			Exit Sub
		Else
			'do nothing, passstep will take care
		End If
	End If

	'************************************************************************************************************************************************************************
  	PassStep("Droid Test Completed")
End Sub

'	<FooterAttributes Version=1.0.0/>
Sub Main

	Dim errorDesc
	errorDesc = ""

	Initialize
	
	On Error Resume Next
	
	TestMain
	errorDesc = Err.Description
	
	On Error Goto 0
	
	TearDown
	
	If errorDesc <> "" Then MsgBox "Test was aborted due to an error." & VbCrlf & VbCrlf & "Error description: " & errorDesc

End Sub


'**********************************************************************
Sub Initialize()

   'BMP_Path = "C:\Program Files\IEX" & tempTestLoc & "DroidEvolutionMount" & "_" & BMPSet & "_" & IP & "_" & ServerNo
   'BMP_Set = BMPSET 'Already set in Test_Main
   TEST_NAME = "DroidEvolutionMount"
   IEX.BitmapSet = BMP_Set
   IEX.BitmapSetTable = BMP_Path  & "\DroidEvolutionMount.xml"

   IEX.LogHeader "Test: DroidEvolutionMount."

   'EA Users -  Uncomment this line:
   'Call InitEA(IEX)
   UserInit IEX.RemoteHost,IEX.IEXServerNumber

End Sub


Sub startStep(StepInfo)

    Dim Status
    If forwardStepWhenNoPassStep Then Call implicitPassStep("Step " & CStr(testStep) & " passed.") 
    forwardStepWhenNoPassStep = True 	
    Status = "N/A"
    TDOutput.Print "Step started: " & StepInfo
    UserStartStep StepInfo
    call ReportStep(StepInfo, Status, false, "", "")

End Sub


Function FailStep(Reason)

    Dim Status
    AbortTest = UserFailStep(Reason)
    FailStep = AbortTest
    forwardStepWhenNoPassStep = Not FailStep
    Status = "Failed"
    TDOutput.Print "Step Failed. Reason: " & Reason
    Set Res = IEX.GetSnapShot(CStr(Reason))
    
    If Len(Res.ResponseString) > 4 Then
	    tempString = split(left(Res.ResponseString, len(Res.ResponseString) - 4), "\")
    	    If Not tempString = Empty Then Call AddURL("http://" & IP & "/IEX_" & ServerNo & "/snapshot/" & tempString(UBound(tempString)) & "/index.htm")   		
    End If	

    Call ReportStep(Reason, Status, Not FailStep, "failTest", "")

End Function


Sub implicitPassStep(Comment)

    forwardStepWhenNoPassStep = False
    TDOutput.Print "Step Passed: " & Comment
    call ReportStep(Comment, "Passed", true, "", "")   

End Sub


Sub passStep(Comment)

    implicitPassStep Comment    
    UserPassStep Comment

End Sub


Function noTest(Reason)

    TDOutput.Print "No Test- Reason: " & Reason
    call ReportStep(Reason, "Not Completed", True, "failTest", "")
    noTest = userNoTest(Reason)
	
End Function


Function GetParam(param)

   GetParam = InputBox(CStr(param))

End Function


Sub CleanUp(Debug, CurrentTest, CurrentRun)

    If not Debug then
       TDOutput.Print "Started clean-up."
       IEX.LogComment "Started clean-up."
       IEX.Disconnect
       IEX.Dispose
       On Error Resume Next
       EA.Dispose
       Set EA = Nothing
       On Error Goto 0
       Set IEX = Nothing
    End If

    call zipAttachments(strScriptFolder & "\")
    call AddAttachment(BMP_Path & "\" & "IEXRunLogs.zip", CurrentRun)
    call delAttachments(strScriptFolder)
    call delAttachments(BMP_Path)

End Sub


Function ReportStep(Actual, Status, forwardStep, testStat, runTimeStat)

    Steps.Item(testStep).Field("ST_ACTUAL") = Steps.Item(testStep).Field("ST_ACTUAL") & " " & Actual
    Steps.Item(testStep).Status = Status
    Steps.Post()
    If forwardStep then testStep = testStep + 1	
    If testStat = "failTest" Then testStatus = "Failed"
    If runTimeStat = "Warning" then runTimeErrors = runTimeErrors & " " & "Run-time error " & CStr(Err.Number) & ";"
    If AbortTest Then testStep = Steps.Count

End Function


Sub verifyStage(Debug, CurrentRun, Message)

   If forwardStepWhenNoPassStep Then Call passStep("Step " & CStr(testStep) & " passed.") 
   If Err.Description <> "" Then
     Dim errString
     errString = "Error [" & Err.Number & "] during step " & CStr(testStep) & " : " & Err.Description
     call ReportStep(errString, "Failed", true, "", "Warning")
     Err.Clear
   Else
     call ReportStep(Message, "Passed", true, "", "")
   End If

End Sub


sub getAttachments (ScriptDir, CurrentTest)

   dim TestF
   dim TestList
   dim Item
   dim relevantTest
   dim AttF
   dim AttList
   dim bmpName
   Dim subFso

   Set subFso = CreateObject("Scripting.FileSystemObject")
   Call createFolderStruct(ScriptDir)

   Set TestF = TDConnection.TestFactory
   Set TestList = TestF.NewList("")
   For Each Item In TestList
   	If Item.ID = Cint(CurrentTest.TestId) Then
                Set relevantTest = Item
                Set AttF = relevantTest.Attachments
                Set AttList = AttF.NewList("")
                For index = 1 To AttList.Count
                    AttList(index).Load True, "C:"
                    bmpName = DeriveAttachmentName(AttList(index).Name)
                    subFso.CopyFile AttList(index).FileName, ScriptDir & "\" & bmpName, True
                Next
        End If
   Next

end sub

Function DeriveAttachmentName(TDAttachmentName)
   
   Dim FirstCounter
   Dim SecondCounter
   Dim AttName
   FirstCounter = 0	
   bmpNameHolder = Split(TDAttachmentName, "_")
   If UBound(bmpNameHolder) = 0 Then 
   	DeriveAttachmentName = bmpNameHolder(0)
   	Exit Function
   End If
   While bmpNameHolder(FirstCounter) <> BMP_Set And FirstCounter <= (UBound(bmpNameHolder) - 1) 
   	FirstCounter = FirstCounter + 1
   Wend		    	 
   For SecondCounter = FirstCounter to (UBound(bmpNameHolder) - 1)
   	AttName = AttName & bmpNameHolder(SecondCounter) & "_"
   Next
   DeriveAttachmentName = AttName & bmpNameHolder(UBound(bmpNameHolder))	 

End Function


Sub zipAttachments(ScriptDir)

   dim zp
   Set zp = CreateObject("QuickZip.RecursiveZip")
   Call zp.Zip(ScriptDir, "", BMP_Path & "\IEXRunLogs.zip") 
   set zp = nothing
   tdoutput.Print "Test run logs were zipped and uploaded to the server successfully."

End Sub


Sub createFolderStruct(ScriptDir)

   Dim tempDirName
   If Right(ScriptDir, 1) <> "\" Then 
     tempDirName = ScriptDir & "\"
   Else
     tempDirName = ScriptDir
   End If
   Dim locFso
   Set locFso = CreateObject("Scripting.FileSystemObject")
   TDOutput.Print "checking for existence of folder " & ScriptDir
   If Not locFso.FolderExists(ScriptDir) Then
      TDOutput.Print "Folder " & ScriptDir & " does not exist"
      Dim looptest
      Dim foldindex
      Dim tempDirStr
      Dim folderdesc
      Dim Index
      Index = 1
      looptest = True
      Do While looptest
         Index = InStr(Index, tempDirName, "\")
         If Index = 0 Then
            looptest = False
         Else
            tempDirStr = Left(tempDirName, Index - 1)
            If Not locFso.FolderExists(tempDirStr) Then
               Set folderdesc = locFso.CreateFolder(tempDirStr)
               Set folderdesc = Nothing
            Else
               TDOutput.Print "Folder " & tempDirStr & " already exists "
            End If
            Index = Index + 1
         End If
      Loop
    End If
    Set locFso = Nothing
    TDOutput.Print "Folder " & ScriptDir & " created."

End Sub


sub AddAttachment(Attach, CurrentRun)

    Dim atf
    Set atf = CurrentRun.Attachments
    Dim att
    Set att = atf.AddItem(Null)
    att.FileName = Attach
    att.Type = 1
    att.Post()

end sub


sub delAttachments(scriptDir)

    Dim objfso
    Dim tempDirStr

    Set objfso = CreateObject("Scripting.FileSystemObject")
    TempDirStr = Left(ScriptDir, Len(ScriptDir))
    objfso.DeleteFolder (tempDirStr)
    Set objfso = Nothing

end sub


Sub AddURL(URL)

    Dim atf
    Dim att

    Set atf = oCurrentRun.Attachments
    Set att = atf.AddItem(Null)
    att.FileName = URL
    att.Type = 2
    att.Post()

End Sub


Sub Test_Main(byval Debug, ByVal CurrentTestSet, ByVal CurrentTest, ByVal CurrentRun)

    Dim Com
    Dim RecSet
    Dim SQL
    Dim BMPSET
    Dim tempTestLoc
    Dim tempScriptLoc

    On Error Resume Next

    Set oCurrentRun = CurrentRun

    TDOutput.Clear
    Set Steps = CurrentRun.StepFactory.NewList("")
    testStep = 1


    SQL = "SELECT * FROM CYCLE WHERE CY_CYCLE_ID = " & CurrentTestSet.ID
    Set Com = TDConnection.Command
    Com.CommandText = SQL
    Set RecSet = Com.Execute

    IP = RecSet.FieldValue("CY_USER_01")
    ServerNo = RecSet.FieldValue("CY_USER_02")
    BMPSET = RecSet.FieldValue("CY_USER_03")
    'prxyPath = RecSet.FieldValue("CY_USER_04")
    tempTestLoc = "TD"
    tempScriptLoc = "TD_LOG" 
	
    If IP = "" Then
       IP = "127.0.0.1"
    End If

    If prxyPath = "" Then
        prxyPath = "\\" & IP & "\ElementaryActionsProxy\ElementaryActions.dll"
    End If		

    If ServerNo = "" Then
       ServerNo = "2"
    End If
       
    If BMPSET = "" Then   
       BMPSET = "Generic"	     
    End If
	
    TDOutput.Print "Chosen IP is: " & CStr(IP)
    TDOutput.Print "Server no. is " & CStr(ServerNo)
    TDOutput.Print "BMP Set is: " & CStr(BMPSET)

    Set IEX = CreateObject("IEXGateWay_NET.IEX")
    'Create the local folder for the log files:
    strScriptFolder = "C:\Program Files\IEX\" & tempScriptLoc & "_" & "DroidEvolutionMount" & BMPSet & "_" & IP & "_" & ServerNo
    Call createFolderStruct(strScriptFolder)
    strLogFileNameXML = strScriptFolder  & "\TD_" & "DroidEvolutionMount" & ".xml"
    strLogFileNameXSL = strScriptFolder  & "\TD_" & "DroidEvolutionMount" & ".xsl"
    IEX.LogFileName = strLogFileNameXML

    IEX.RemoteHost = IP
    IEX.IEXServerNumber = ServerNo

    TDOutput.Print "Connecting to IEX."

    If Not Debug Then
     IEX.Connect
     If IEX.IsConnected Then
	call ReportStep("IEX is Connected.", "Passed", false, "", "")
	TDOutput.Print "IEX is connected."
	TDOutput.Print "Test " & CurrentTest.Test.Name & " - Test begins."
   	
        BMP_Path = "C:\Program Files\IEX\" & tempTestLoc & "_" & "DroidEvolutionMount" & BMPSet & "_" & IP & "_" & ServerNo
	BMP_Set = BMPSET
        
        Call getAttachments(BMP_Path, CurrentTest)
        TDOutput.Print "Attachments are downloaded."      
        Call verifyStage(Debug, CurrentRun, "Setup completed successfully.")        	
        IEX.VisibleGateway = True 'Causes the IEXGateway to display when running from VBScript.
	Call Main 
	Call CleanUp (Debug, CurrentTest, CurrentRun)
	Call verifyStage(Debug, CurrentRun, "Clean-up completed successfully.")     

        If testStatus = "Failed" Then
          CurrentTest.Status = "Failed"
          CurrentRun.Status = "Failed"
        End If
     Else
	TDOutput.Print "Test (" & CurrentTest.Test.Name & ") aborted because the gateway could not connect to the IEX Server."
     	Call ReportStep("Could not connect to IEX Server", "Failed", false, "failTest", "")
        CurrentRun.Status = "Failed"
        CurrentTest.Status = "Failed"
	Call CleanUp (Debug, CurrentTest, CurrentRun)        
     End If

     CurrentRun.Field("RN_USER_02") = runTimeErrors 	
     Set Steps = nothing
     Set oCurrentRun = nothing
    End If

End Sub


Sub InitEA(gw)
   On Error Resume Next
   Dim prxy
   Set prxy = CreateObject("DotNetProxy.Proxy")
   If prxy is nothing Then
	Call ReportStep("Failed to create EA object.", "Failed", true, "failTest", "")
	Exit sub
   End If
   prxy.LoadFile(prxyPath)
   Set EA = prxy.GetClass("ElementaryActions.Methods")
   If EA is nothing Then
	Call ReportStep("Failed to create EA object.", "Failed", true, "failTest", "")
	Exit Sub	
   End If
   EA.Init(gw.GetDotNetGateway)
   On Error Goto 0
End Sub


Dim EA
Dim AbortTest
Dim objfso
Dim strLogFileNameXML
Dim strLogFileNameXSL
Dim IEXServerNumber
Dim RemoteHost
Dim strScriptFolder
Dim success
Dim reason
Dim StepInfo
Dim Comment
Dim Steps
Dim testStatus
Dim runTimeErrors
Dim testStep
Dim IEX
Dim BMP_Set
Dim BMP_Path
Dim snapshotURL
Dim Res
Dim URLValueHolder
Dim counter
Dim IP
Dim ServerNo
Dim prxyPath
Dim oCurrentRun
Dim tempString
Dim forwardStepWhenNoPassStep
dim TEST_NAME
'****************************************************************************************
'				The IEX Test User Library				'
'											'
'Warning: Do not change the signatures of UserInit() and UserFailStep()			'
'This will make your scripts invalid.							'
'Use cases:										'
'	1. Add custom logic to the default Initialize() and FailStep().			'
'	2. Add subroutines necessary for the execution of the test (or group of tests).	'
'****************************************************************************************

'======================================================================================================================
' Use the following variables to control header-footer default settings:
' TestOptions_UserBitmapPath	= Define a custom bitmap path
' TestOptions_UserBitmapSet	= Define a custom bitmap set
' TestOptions_TakeSnapshot	= Set to 'False' to prevent IEX Gateway from taking a snapshot when FailStep is called
' TestOptions_SetLogHeader	= Set to 'False' to prevent the IEX Gateway from setting the log header in Initialize
'======================================================================================================================


' This method is the last call from the footer's Initialize() method, and can override all the
' default settings done in Initialize().
' Warning: DO NOT CONNECT TO THE IEX GATEWAY IN THIS SUBROUTINE,AND DO NOT ATTEMPT TO OVERRIDE 'STB'
' AND 'No'. Do only the following (if needed):
' 1. Perform non-IEX initialization steps (EA initialization, Telent connection, etc...).
' 2. Configure Gateway properties: BitmapSet, BitmapSetTable, LogHeader, etc...
' 3. Configure test execution settings: BMP_Set, BMP_Path, etc...
' 4. Insert initiailzation logic (e.g., If No=2 Then IEX.LogHeader = "DroidEvolutionMount_2"...).

Sub UserInit(ByVal STB,ByVal No)

TestOptions_TakeSnapshot = False

'--------------------------------------------------------------------------------------------------------------------------------'
'Initializing the ElementaryActions Object
'--------------------------------------------------------------------------------------------------------------------------------'
	Call InitEA1(IEX)

  Dim portspeed
	portspeed = 115200

	'Set res = EA.Debug.Values("IPKEYS", use)
	'If ( use = "TRUE") Then
	'	Call MountImage()
	'End If

	EA.Debug.DebugPath = IniFilePath+"DebugDump.txt"
	EA.Debug.Portspeed = portspeed
  
	Set res = EA.Debug.StartLogging()

	Set Res = IEX.Wait(2)

  'call DefaultPVRSettings
  
	SetupDebug =True

End Sub

Function CurrentActiveIEXDir
      'Dim TestArray() As String
      iexdir = "C:\"
      TestArray = Split(IEX.ActiveConnections,":")
      CurrentActiveIEXDir = iexdir+"IEX_"+TestArray(1)+"_"
End Function

' This method is called from the footer's FailStep() method. Its return value determines whether to
' fail the test.
Function UserFailStep(Reason)

	'old
	IEX.FailStep "Step Failed. Reason: " & Reason
	UserFailStep = True

	'new
	forwardStep = True 
	IEX.LogComment "Step failed. Reason: "+ Reason,True,,,"12","red" 

	'Terminate test execution:
	UserFailStep = False

End Function



Function UserNoTest(Reason)

	IEX.LogComment "No Test- Reason: " & Reason
	UserNoTest = True

End Function


Sub UserPassStep(Comment)

	'old
	'IEX.PassStep Comment

	'new
	forwardStep = False
	IEX.PassStep Comment

End Sub


Sub UserStartStep(StepInfo)

	'old
	'IEX.StartStep "Step started " + StepInfo

	'new
	If forwardStep Then PassStep("Step passed")
	forwardStep = True
	IEX.StartStep StepInfo, True, False, False, 12, "purple"

End Sub

Function IniFilePath

	TestArray = Split(IEX.ActiveConnections,":")
	IniFilePath = "C:\Program Files\IEX\IEX_"+TestArray(1)+"\"

End Function

'--------------------------------------------------------------------------------------------------------------------------------'
'Sub initialzing the EA Object
'--------------------------------------------------------------------------------------------------------------------------------'
Sub InitEA1(gw)
   On Error Resume Next
   Set prxy = CreateObject("DotNetProxy.Proxy")
   If prxy Is Nothing Then Exit Sub
   prxy.LoadFile(EAPath+"IEX.ElementaryActions.MHCore.dll")
   Set EA = prxy.GetClass("IEX.ElementaryActions.MHCore.Manager")
   If EA Is Nothing Then Exit Sub
   EA.Init gw.GetDotNetGateway,IniFilePath+"CI_aophysb1.ini"
   On Error GoTo 0
End Sub


Function EAPath
	
	EAPath = IniFilePath+"EA\"

End Function

Sub TearDown

'--------------------------------------------------------------------------------------------------------------------------------'
'End capturing
'--------------------------------------------------------------------------------------------------------------------------------'

Set res = EA.Debug.EndLogging()

End Sub

Sub DefaultPVRSettings

	Set Res = EA.Debug.Values("KEY_SAVE_CHANGES",saveKey) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.Values('KEY_SAVE_CHANGES',iniValue)"".") Then Exit Sub
	Dim falg
	Dim pass1
	Dim pass2

	flag = True
	pass1 = True
	pass2 = True

	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('ABSOLUTE_SCREEN')"".") Then Exit Sub
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Absolute Screen Failed") Then Exit Sub
	End If

	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput = Res.ResponseString

	Set Res = EA.Debug.NavigateTo("PVR_SETUP") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('PVR_SETUP')"".") Then Exit Sub
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to PVR Setup failed") Then Exit Sub
		pass = False
	End If

	Set Res = EA.Debug.FindTrace("START_GUARD_TIME_ONENTRY",StartTimeInput,0.00000,StoreString) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the Command failed. The Command was: ""EA.Debug.FindTrace('START_GUARD_TIME_ONENTRY','StartTimeInput',0.00000,StoreString)"". And the response was: " & Res.FailureReason) Then Exit Sub
	If Not Res.CommandSucceeded Then
		flag = False
		pass1 = False
	End If

	Set Res = EA.Debug.FindTrace("END_GUARD_TIME_ONENTRY",StartTimeInput,0.00000,StoreString) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the Command failed. The Command was: ""EA.Debug.FindTrace('START_GUARD_TIME_ONENTRY','StartTimeInput',0.00000,StoreString)"". And the response was: " & Res.FailureReason) Then Exit Sub
	If Not Res.CommandSucceeded Then
		flag = False
		pass2 = False
	End If

	If flag = False Then
		If pass1 = False Then
			Set Res = EA.Debug.NavigateTo("NAVIGATE_START_GUARD_TIME") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			For i = 1 To 10
				Set Res = EA.Debug.SendIRCommand("SELECT_RIGHT","START_GUARD_TIME_ONENTRY_HIGHLIGHTED",StartTimeInput,EndTimeInput,StoreString,2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.SendIRCommand('iniValue','iniValue2',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
				If  Res.CommandSucceeded Then
					Exit For
				End If
			Next
		End If

		If pass2 = False And pass1 = True Then
			Set Res = EA.Debug.NavigateTo("NAVIGATE_START_GUARD_TIME") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub

			Set Res = EA.Debug.NavigateTo("NAVIGATE_END_GUARD_TIME") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			For i = 1 To 10
				Set Res = EA.Debug.SendIRCommand("SELECT_RIGHT","END_GUARD_TIME_ONENTRY_HIGHLIGHTED",StartTimeInput,EndTimeInput,StoreString,2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.SendIRCommand('iniValue','iniValue2',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
				If  Res.CommandSucceeded Then
					Exit For
				End If
			Next
		End If

		If pass2 = False And pass1 = False Then
			Set Res = EA.Debug.NavigateTo("NAVIGATE_END_GUARD_TIME") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			For i = 1 To 10
				Set Res = EA.Debug.SendIRCommand("SELECT_RIGHT","END_GUARD_TIME_ONENTRY_HIGHLIGHTED",StartTimeInput,EndTimeInput,StoreString,2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.SendIRCommand('iniValue','iniValue2',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
				If  Res.CommandSucceeded Then
					Exit For
				End If
			Next
		End If

		Set Res = EA.Debug.SendIRCommand(saveKey,"START_GUARD_TIME_DEFAULT",StartTimeInput,EndTimeInput,StoreString,0.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('saveKey','GUARD_TIME_MIN',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
		If Not Res.CommandSucceeded Then
			If FailStep("Guard times not set to default values") Then Exit Sub
		End If
	End If

	'If flag = True Then
		Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('ABSOLUTE_SCREEN')"".") Then Exit Sub
		If Not Res.CommandSucceeded Then
			If FailStep("Navigation to Absolute Screen Failed") Then Exit Sub
		End If
	'End If

End Sub

Sub DefaultBannerSettings

	Set Res = EA.Debug.Values("KEY_SAVE_CHANGES",saveKey) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.Values('KEY_SAVE_CHANGES',iniValue)"".") Then Exit Sub
	Dim falg
	Dim pass1
	Dim pass2
	Dim pass3

	flag = True
	pass1 = True
	pass2 = True
	pass3 = True

	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('ABSOLUTE_SCREEN')"".") Then Exit Sub
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Absolute Screen Failed") Then Exit Sub
	End If

	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput = Res.ResponseString

	Set Res = EA.Debug.NavigateTo("NOTIFICATION_SCREEN") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('PVR_SETUP')"".") Then Exit Sub
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to PVR Setup failed") Then Exit Sub
		pass = False
	End If

	Set Res = EA.Debug.FindTrace("ONENTRY_BANNER_DURATION",StartTimeInput,0.00000,StoreString) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the Command failed. The Command was: ""EA.Debug.FindTrace('START_GUARD_TIME_ONENTRY','StartTimeInput',0.00000,StoreString)"". And the response was: " & Res.FailureReason) Then Exit Sub
	If Not Res.CommandSucceeded Then
		flag = False
		pass1 = False
	End If

	Set Res = EA.Debug.FindTrace("ONENTRY_REMINDER_AUTOTUNE",StartTimeInput,0.00000,StoreString) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the Command failed. The Command was: ""EA.Debug.FindTrace('START_GUARD_TIME_ONENTRY','StartTimeInput',0.00000,StoreString)"". And the response was: " & Res.FailureReason) Then Exit Sub
	If Not Res.CommandSucceeded Then
		flag = False
		pass2 = False
	End If

	Set Res = EA.Debug.FindTrace("ONENTRY_REMINDER_NOTIFICATION",StartTimeInput,0.00000,StoreString) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the Command failed. The Command was: ""EA.Debug.FindTrace('START_GUARD_TIME_ONENTRY','StartTimeInput',0.00000,StoreString)"". And the response was: " & Res.FailureReason) Then Exit Sub
	If Not Res.CommandSucceeded Then
		flag = False
		pass3 = False
	End If

	If flag = False Then
		If pass1 = False Then
			Set Res = EA.Debug.NavigateTo("NAVIGATE_BANNER_DURATION") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('NAVIGATE_BANNER_DURATION')"". And the response was: " & Res.FailureReason) Then Exit Sub
			For i = 1 To 10
				Set Res = EA.Debug.SendIRCommand("SELECT_RIGHT","BANNER_DURATION_HIGHLIGHTED",StartTimeInput,EndTimeInput,StoreString,2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.SendIRCommand('iniValue','iniValue2',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
				If  Res.CommandSucceeded Then
					Exit For
				End If
			Next
		End If

		If pass2 = False And pass1 = False Then
			Set Res = EA.Debug.NavigateTo("NAVIGATE_REMINDER_AUTOTUNE") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			For i = 1 To 10
				Set Res = EA.Debug.SendIRCommand("SELECT_RIGHT","REMINDER_AUTOTUNE_HIGHLIGHTED",StartTimeInput,EndTimeInput,StoreString,2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.SendIRCommand('iniValue','iniValue2',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
				If  Res.CommandSucceeded Then
					Exit For
				End If
			Next
		End If

		If pass2 = False And pass1 = True Then
			Set Res = EA.Debug.NavigateTo("NAVIGATE_BANNER_DURATION") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub

			Set Res = EA.Debug.NavigateTo("NAVIGATE_REMINDER_AUTOTUNE") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			For i = 1 To 10
				Set Res = EA.Debug.SendIRCommand("SELECT_RIGHT","REMINDER_AUTOTUNE_HIGHLIGHTED",StartTimeInput,EndTimeInput,StoreString,2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.SendIRCommand('iniValue','iniValue2',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
				If  Res.CommandSucceeded Then
					Exit For
				End If
			Next
		End If

		If pass1 = False And pass2 = False  And pass3 = False Then
			Set Res = EA.Debug.NavigateTo("NAVIGATE_REMINDER_NOTIFICATION") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			For i = 1 To 10
				Set Res = EA.Debug.SendIRCommand("SELECT_RIGHT","REMINDER_NOTIFICATION_HIGHLIGHTED",StartTimeInput,EndTimeInput,StoreString,2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.SendIRCommand('iniValue','iniValue2',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
				If  Res.CommandSucceeded Then
					Exit For
				End If
			Next
		End If

		If pass1 = True And pass2 = True  And pass3 = False Then
			Set Res = EA.Debug.NavigateTo("NAVIGATE_BANNER_DURATION") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			Set Res = EA.Debug.NavigateTo("NAVIGATE_REMINDER_AUTOTUNE") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			Set Res = EA.Debug.NavigateTo("NAVIGATE_REMINDER_NOTIFICATION") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			For i = 1 To 10
				Set Res = EA.Debug.SendIRCommand("SELECT_RIGHT","REMINDER_NOTIFICATION_HIGHLIGHTED",StartTimeInput,EndTimeInput,StoreString,2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.SendIRCommand('iniValue','iniValue2',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
				If  Res.CommandSucceeded Then
					Exit For
				End If
			Next
		End If

		If pass1 = True And pass2 = False  And pass3 = False Then
			Set Res = EA.Debug.NavigateTo("NAVIGATE_REMINDER_NOTIFICATION") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			For i = 1 To 10
				Set Res = EA.Debug.SendIRCommand("SELECT_RIGHT","REMINDER_NOTIFICATION_HIGHLIGHTED",StartTimeInput,EndTimeInput,StoreString,2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.SendIRCommand('iniValue','iniValue2',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
				If  Res.CommandSucceeded Then
					Exit For
				End If
			Next
		End If

		If pass1 = False  And pass2 = True  And pass3 = False Then
			Set Res = EA.Debug.NavigateTo("NAVIGATE_REMINDER_AUTOTUNE") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			Set Res = EA.Debug.NavigateTo("NAVIGATE_REMINDER_NOTIFICATION") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('SELECT_DOWN_2_TIMES')"". And the response was: " & Res.FailureReason) Then Exit Sub
			For i = 1 To 10
				Set Res = EA.Debug.SendIRCommand("SELECT_RIGHT","REMINDER_NOTIFICATION_HIGHLIGHTED",StartTimeInput,EndTimeInput,StoreString,2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.SendIRCommand('iniValue','iniValue2',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
				If  Res.CommandSucceeded Then
					Exit For
				End If
			Next
		End If


		Set Res = EA.Debug.SendIRCommand(saveKey,"BANNER_DURATION_DEFAULT",StartTimeInput,EndTimeInput,StoreString,0.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('saveKey','GUARD_TIME_MIN',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
		If Not Res.CommandSucceeded Then
			If FailStep("Default values are not set") Then Exit Sub
		End If

	End If

		Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('ABSOLUTE_SCREEN')"".") Then Exit Sub
		If Not Res.CommandSucceeded Then
			If FailStep("Navigation to Absolute Screen Failed") Then Exit Sub
		End If

End Sub

Function Add_Or_Delete(count)

	For i=1 To count
		Set Res = EA.DEBUG.SendIRCommand("SELECT") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('SELECT')"".") Then Exit Function
		Set Res = IEX.Wait(2) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""IEX.Wait(2)"".") Then Exit Function

		Set Res = EA.DEBUG.SendIRCommand("SELECT_DOWN") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('SELECT_DOWN')"".") Then Exit Function
		Set Res = IEX.Wait(1) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""IEX.Wait(2)"".") Then Exit Function
	Next

End Function

Function CleanUp(item,number)

	'**************************************************************************************************************************************************************************************************************************************************************
	'	CleanUp : Deleting the items
	'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	StartStep("CleanUp : Deleting the items")
	pass = True
	'**************************************************************************************************************************************************************************************************************************************************************
	Set Res = EA.DEBUG.NavigateTo("ABSOLUTE_SCREEN") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('ABSOLUTE_SCREEN')"".") Then Exit Function
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Absolute Screen Failed") Then Exit Function
	End If

	If CStr(item) = "FAVOURITES" Then

		Set Res = EA.DEBUG.NavigateTo("EDIT_FAVOURITES") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the Command failed. The Command was: ""EA.DEBUG.NavigateTo('PLAYBACK')"".") Then Exit Function
		If Not Res.CommandSucceeded Then
			If FailStep("Navigation to Edit Favourites screen failed") Then Exit Function
			pass = False
		End If

		Add_Or_Delete number

		Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES",key) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.Values('UPDATE_KEY',iniValue)"".") Then Exit Function

		Set Res = EA.DEBUG.SendIRCommand(key,"FAVOURITES_CONFIRMATION_POPUP",StartTimeInput,EndTimeInput,StoreString,0.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('FF','FORWARD',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Function
		If Not Res.CommandSucceeded Then
			If FailStep("Confirmation Popup not launched") Then Exit Function
			pass = False
		End If

		Set Res = EA.DEBUG.SendIRCommand("SELECT","HOME",StartTimeInput,EndTimeInput,StoreString,0.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('FF','FORWARD',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Function
		If Not Res.CommandSucceeded Then
			If FailStep("Favourites not updated") Then Exit Function
			pass = False
		End If


	ElseIf CStr(item) = "BLOCKED_CHANNELS" Then

		Set Res = EA.DEBUG.NavigateTo("BLOCKED_CHANNELS") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('PLAYBACK')"".") Then Exit Function
		If Not Res.CommandSucceeded Then
			If FailStep("Navigation to Blocked Channel failed") Then Exit Function
			pass = False
		End If

		Add_Or_Delete number

		Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES",key) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.Values('UPDATE_KEY',iniValue)"".") Then Exit Function

		Set Res = EA.DEBUG.SendIRCommand(key,"CHANNEL_BLOCK_UPDATE",StartTimeInput,EndTimeInput,StoreString,0.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('FF','FORWARD',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Function
		If Not Res.CommandSucceeded Then
			If FailStep("Channel block data not updated") Then Exit Function
			pass = False
		End If

	ElseIf CStr(item) = "PLANNER_BOOKED" Then

		Set Res = EA.DEBUG.NavigateTo("PLANNER_BOOKED") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('PLAYBACK')"".") Then Exit Function
		If Not Res.CommandSucceeded Then
			If FailStep("Navigation to Booked Events screen failed") Then Exit Function
			pass = False
		End If

		flag = True
		While flag = True
			Set Res = EA.DEBUG.SendIRCommand("RED","BOOKED_EVENT_DELETE_POPUP",StartTimeInput,EndTimeInput,StoreString,0.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('RED','RECORDED_EVENT_DELETE_POPUP',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Function
			If Not Res.CommandSucceeded Then
				flag = False
			End If
			If flag = True Then
				Set Res = EA.DEBUG.SendIRCommand("SELECT") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('SELECT')"".") Then Exit Function
				Set Res = IEX.Wait(4.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""IEX.Wait(3.00000)"".") Then Exit Function
			End If
		Wend

	ElseIf CStr(item) = "PLANNER_RECORDED" Then

		Set Res = EA.DEBUG.NavigateTo("PLANNER_RECORDED") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('PLAYBACK')"".") Then Exit Function
		If Not Res.CommandSucceeded Then
			If FailStep("Navigation to Booked Events screen failed") Then Exit Function
			pass = False
		End If

		flag = True
		While flag = True
			Set Res = EA.DEBUG.SendIRCommand("RED","RECORDED_EVENT_DELETE_POPUP",StartTimeInput,EndTimeInput,StoreString,5) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('RED','RECORDED_EVENT_DELETE_POPUP',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Function
			If Not Res.CommandSucceeded Then
				flag = False
			End If
			If flag = True Then
				Set Res = EA.DEBUG.SendIRCommand("SELECT") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('SELECT')"".") Then Exit Function
				Set Res = IEX.Wait(2.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""IEX.Wait(3.00000)"".") Then Exit Function
			End If
		Wend

	ElseIf CStr(item) = "PLANNER_RECORD_BOOKED" Then

		Set Res = EA.DEBUG.NavigateTo("PLANNER_RECORD_BOOKED") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('PLAYBACK')"".") Then Exit Function
		If Not Res.CommandSucceeded Then
			If FailStep("Navigation to Planner for Record Bookings screen failed") Then Exit Function
			pass = False
		End If

		flag = True
		While flag = True
			Set Res = EA.DEBUG.SendIRCommand("RED","BOOKED_EVENT_DELETE_POPUP",StartTimeInput,EndTimeInput,StoreString,0.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('RED','RECORDED_EVENT_DELETE_POPUP',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Function
			If Not Res.CommandSucceeded Then
				flag = False
			End If
			If flag = True Then
				Set Res = EA.DEBUG.SendIRCommand("SELECT") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('SELECT')"".") Then Exit Function
				Set Res = IEX.Wait(4.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""IEX.Wait(3.00000)"".") Then Exit Function
			End If
		Wend

	End If

	If pass = True Then
		PassStep("End of CleanUp")
	End If

End Function


