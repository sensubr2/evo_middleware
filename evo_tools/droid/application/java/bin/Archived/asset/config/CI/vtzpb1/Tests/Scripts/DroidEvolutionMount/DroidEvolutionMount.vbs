Sub Main()
	Initialize
	targetFile = IniFilePath+"vtzpb1.txt"
	FormatFile = IniFilePath+"Clearnv_Format.txt"
	StreamSyncFile = IniFilePath+"streamsync.txt"
	Flashmorepg =  IniFilePath+"mor_epg.txt"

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
			'Verifying for Stream Syncronisation
			Set Res = EA.Debug.FindTrace("STREAM_SYNC",StartTimeInput,7260.0000,StoreString)
			If Not Res.CommandSucceeded Then
				If FailStep("Failed To Verify Exiting from Stream Sync,  IEX - Stream Sync - Failed") Then Exit Sub
				pass = False
			Else
				Set Res = IEX.LogComment("Runing the Stream synch utility completes !!!",True,False,False,"12","BLUE")
			End If
		End If

        'If pass = True Then
            'PassStep("Step 2")
			'************************************************************************************************************************************************************************
            'StartStep("Step 3: Run format utility ")
            'pass = True
			'************************************************************************************************************************************************************************
	    'Set Res =   EA.Debug.epgFlash(clrnvramFile)
	    'If Not Res.CommandSucceeded Then
	    '   If FailStep("Failed to send format command!!") Then Exit Sub
	    '    Pass = False
	    'Else
				'Verifying for format completion
	    '   Set Res = EA.Debug.FindTrace("FORMAT_END",StartTimeInput,120.0000,StoreString)
	    '    If Not Res.CommandSucceeded Then
	    '	    If FailStep("Failed To Verify format disk!!!") Then Exit Sub
		'    pass = False
	        'Else
		'    Set Res = IEX.LogComment("Runing the format utility completes !!!",True,False,False,"12","BLUE")
	        'End If
	    'End If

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
				Else
					Set Res = EA.Debug.FindTrace("CI_HEARTBEAT_ALIVE",StartTimeInput,300.00000,StoreString)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to get CI Heartbeat log!! ") Then Exit Sub
						pass = False
					Else
						Set Res = IEX.LogComment("Got the heartbeat log!!",True,False,False,"12","BLUE")
					End If
				End If

				If pass = True Then
					PassStep("IEX - Flashing the box  - Passed")
				End If
			End If
        'End If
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
		Set Res = EA.Debug.FindTrace("CICHECKPOINT",StartTimeInput,0.00000,StoreString) 
		If Not Res.CommandSucceeded Then
				Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
				StartTimeInput1 = res.ResponseString
				Set Res = EA.Debug.FindTrace("CI_CHECKPOINTREBOOT",StartTimeInput,0.00000,StoreString)
				If Res.CommandSucceeded Then
					Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
					StartTimeInput = res.ResponseString
					Call PowerCycle("POWER_CYCLE")
				else
					Set Res = EA.Debug.FindTrace("CI_HEARTBEAT_ALIVE",StartTimeInput,300.00000,StoreString)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to get CI Heartbeat log!! ") Then Exit Sub
						pass = False
					Else
						Set Res = IEX.LogComment("Got the heartbeat log!!",True,False,False,"12","BLUE")
					End If
				End If
			'Set res=IEX.SendToIex("GET_DATE_AND_TIME")
			'StartTimeInput=res.ResponseString
		Else
			found = True
		End If
		IEX.Wait(10)
		times = times -1
		StartTimeInput=StartTimeInput1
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
	Set res = IEX.LogComment ("Droid Test Completed",True ,False ,True,"20","blue")
	TearDown
End Sub

'Initialize variables for use by the Test. This Sub MUST be called before any IEX statements in the TEST.
Dim BMP_Set, BMP_Path, EA, TestOptions_UserBitmapPath, TestOptions_UserBitmapSet, TestOptions_TakeSnapshot, TestOptions_SetLogHeader

Sub Initialize()

   If TestOptions_TakeSnapshot = Empty Then TestOptions_TakeSnapshot = True
   If TestOptions_SetLogHeader = Empty Then TestOptions_SetLogHeader = True

   If TestOptions_UserBitmapPath = Empty Then
   	BMP_Path = "C:\Program Files\IEX\IEX_4\DroidEvolutionMount"
   Else
	BMP_Path = TestOptions_UserBitmapPath   
   End If
   

   If TestOptions_UserBitmapSet = Empty Then
   	BMP_Set = "Generic"
   Else
	BMP_Set = TestOptions_UserBitmapSet
   End If

   IEX.BitmapSet = BMP_Set
   IEX.BitmapSetTable = BMP_Path  & "\DroidEvolutionMount.xml"
   If TestOptions_SetLogHeader = Empty Or TestOptions_SetLogHeader = True Then IEX.LogHeader "Test: " & "DroidEvolutionMount" & "."
   UserInit IEX.RemoteHost,IEX.IEXServerNumber

End Sub


'Called when the user inserts a 'StartStep' command
Sub StartStep(StepInfo)

   UserStartStep StepInfo   

End Sub


'Called when the IEX system fails (as opposed to unit under test failure)
Function FailStep(Reason)

   FailStep = UserFailStep(Reason)
   If TestOptions_TakeSnapshot = True Then IEX.GetSnapshot "Step failed. Reason: " + Reason
   
End Function


'Called when the user inserts a 'PassStep' command
Sub PassStep(Comment)

   UserPassStep Comment

End Sub


'This function should be called when the unit under test fails. 
'It is generated by default whenever a verification fails.
Function noTest(Reason) 

   noTest = UserNoTest(Reason)      

End Function


Function GetParam(param)

   GetParam = InputBox(CStr(param))

End Function


Sub InitEA(gw)
   On Error Resume Next
   Set prxy = CreateObject("DotNetProxy.Proxy")
   If prxy is nothing then exit sub
   prxy.LoadFile("\\172.20.201.164\ElementaryActionsProxy\ElementaryActions.dll")
   Set EA = prxy.GetClass("ElementaryActions.Methods")
   If EA is nothing then Exit Sub
   EA.Init(gw.GetDotNetGateway)
   On Error Goto 0
End Sub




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


'--------------------------------------------------------------------------------------------------------------------------------'
'Initializing the ElementaryActions Object
'--------------------------------------------------------------------------------------------------------------------------------'


	'Set res = EA.Debug.Values("IPKEYS", use)
	'If ( use = "TRUE") Then
	'	Call MountImage()
	'End If

  


  'call DefaultPVRSettings
  

End Sub

      'Dim TestArray() As String

' This method is called from the footer's FailStep() method. Its return value determines whether to
' fail the test.
Function UserFailStep(Reason)

	'old
	IEX.FailStep "Step Failed. Reason: " & Reason
	UserFailStep = True

	'new

	'Terminate test execution:

End Function



Function UserNoTest(Reason)

	IEX.LogComment "No Test- Reason: " & Reason
	IEX.GetSnapshot "noTest Reason: " + Reason
	UserNoTest = True

End Function


Sub UserPassStep(Comment)

	'old
	'IEX.PassStep Comment

	'new
	IEX.PassStep Comment

End Sub


Sub UserStartStep(StepInfo)

	'old
	IEX.StartStep "Step started " + StepInfo

	'new

End Sub




'--------------------------------------------------------------------------------------------------------------------------------'
'Sub initialzing the EA Object
'--------------------------------------------------------------------------------------------------------------------------------'


	


Sub TearDown

'--------------------------------------------------------------------------------------------------------------------------------'
'End capturing
'--------------------------------------------------------------------------------------------------------------------------------'


End Sub














	'If flag = True Then
	'End If





























	'**************************************************************************************************************************************************************************************************************************************************************
	'	CleanUp : Deleting the items
	'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	'**************************************************************************************************************************************************************************************************************************************************************

























Sub StandAloneInit
    Set args = WScript.Arguments
    Set IEX = CreateObject("IEXGateWay_NET.IEX")
    
    FullTestpath = WScript.ScriptFullName
    TestFolder= Mid(FullTestpath,1,Len(FullTestpath)-(Len(FullTestpath)-InStrRev(FullTestpath,"\"))-1)
    TestName = Mid(FullTestpath,InStrRev(FullTestpath,"\")+1,Len(FullTestpath)-InStrRev(FullTestpath,"\")-4)
    IEX.LogFileName = TestFolder & "\" &  "Logs\" & TestName & ".iexlog"
 
    IEX.RemoteHost = "127.0.0.1"
    IEX.IEXServerNumber = 4
    IEX.Connect
    If Not IEX.IsConnected Then 
	Msgbox("Test Aborted because the gateway could not connect to the IEX Server.")
    Else
	IEX.VisibleGateway = True 'Causes the IEXGateway to display when running from VBScript.
	Main
	IEX.Disconnect
    End If
    IEX.Dispose
End Sub

Function GetParam(paramName)

   Dim varIndex
   Dim valIndex	

   For counter = 0 to args.Count - 1
      varIndex = InStr(LCase(args(counter)), LCase(paramName))
      If varIndex > 0 Then 
         ' Index where assignment starts should be index where variable name starts, plus length of variable name plus one for "=" 
         valIndex = varIndex + Len(paramName) + 1
	 GetParam = Mid(args(counter), valIndex)
      End If
   Next   

End Function

'Provides the subscript mechanism:
Function SubScript(ScriptName)
    Set sc = CreateObject("ScriptControl")
    sc.Language = "VBScript"
    sc.Reset
    sc.AddObject "IEX", IEX, true
    Set f = CreateObject("Scripting.FileSystemObject")
    Set t = f.OpenTextFile(ScriptName)
    sc.AddCode t.ReadAll
    t.Close

    'If your script starting point is not "Main()" please change the 
    'following line to reflect the starting point. Any parameters 
    'must be passed. eg sc.Run("MyMain",param1,param2)
    sc.Run("Main") 
End Function

'=======================================
'= Critical Script Code                =
'= DO NOT EDIT!                        =
'=======================================
Dim IEX, args : doInit = true
On Error Resume Next
doInit = IEX Is Nothing
On Error Goto 0
If doInit Then Call StandAloneInit Else Call Main


