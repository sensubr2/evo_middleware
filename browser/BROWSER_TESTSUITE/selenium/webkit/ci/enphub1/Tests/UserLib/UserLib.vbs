'****************************************************************************************
'				The IEX Test User Library				'
'											'
'Warning: Do not change the signatures of UserInit() and UserFailStep()			'
'This will make your scripts inval						'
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
' 4. Insert initiailzation logic (e.g., If No=2 Then IEX.LogHeader = "{TEST_NAME}_2"...).

Dim EA
Dim EventInfo
Dim strIniFilePath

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

	EA.Debug.DebugPath = IniFilePath+"DebugDump_"+TEST_NAME+".txt"
	EA.Debug.Portspeed = portspeed
	'Stop BMP capture if previous execution not stopped preporly
	'Call StopCaptureBmp()
	
	'Call BeginCaptureBmp()
    Set Res = IEX.StartHideFailures("Cleaning up previous executions....",True,False,False,10,"BLACK")
   Set res = EA.Debug.EndLogging()
    IEX.ForceHideFailure()
	
	Set res = EA.Debug.StartLogging()
  
	Set Res = IEX.Wait(2)

  'call DefaultPVRSettings
  'Call FirstTimeInstallation
  
	SetupDebug =True

End Sub

Sub BeginCaptureBmp
	Folder = BmpFilePath()
	'Set Res = IEX.BeginCapture(Folder)
End Sub

Function BmpFilePath
	TestArray = Split(IEX.ActiveConnections,":")
    BmpFilePath = "C:\BMP\IEX_"+TestArray(1)+"\BmpSet"
End Function

Function CurrentActiveIEXDir
      'Dim TestArray() As String
      iexdir = "C:\"
      TestArray = Split(IEX.ActiveConnections,":")
      CurrentActiveIEXDir = iexdir+"IEX_"+TestArray(1)+"_"
End Function

' This method is called from the footer's FailStep() method. Its return value determines whether to
' fail the test.
Function UserFailStep(Reason)

	'Set Res = EA.DEbug.Values("BUILD_ROOT",batch_dir)
	'BatchDirName = batch_dir+"\Generic\Worker_Utilities\"
   ' Set res = iex.logcomment("Batch dir name:" &BatchDirName,True,False,False,"12","blue")

	TestArray = Split(IEX.ActiveConnections,":")
    IexPath = "C:\BMP\IEX_"+TestArray(1)

    'Run the Batch file for Move the BMPSET
    'Batchfilepath = Chr(34)+BatchDirName+"DeleteMoveBMPFile.bat"+Chr(34)+" "+Chr(34)+"FAIL"+Chr(34)+" "+Chr(34)+IexPath+Chr(34)
   ' Set Res = IEX.LogComment("Batch command : "&Batchfilepath,True,False,False,"12","Blue")
   ' IEX.SendToIex("EXECUTE_ON_IEX_HOST wscript.exe "&BatchDirName&"\Test.vbs "&Batchfilepath&"!@#10!@#True")
	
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

    'Run the Batch file for deleting BMPSET

	'Set Res = EA.DEbug.Values("BUILD_ROOT",batch_dir)
	'BatchDirName = batch_dir+"\Generic\Worker_Utilities\"
    'Set res = iex.logcomment("Batch dir name:" &BatchDirName,True,False,False,"12","blue")

	TestArray = Split(IEX.ActiveConnections,":")
'    IexPath = "C:\Program Files\IEX\IEX_"+TestArray(1)
    IexPath = "C:\BMP\IEX_"+TestArray(1)

   ' Batchfilepath = Chr(34)+BatchDirName+"DeleteMoveBMPFile.bat"+Chr(34)+" "+Chr(34)+"PASS"+Chr(34)+" "+Chr(34)+IexPath+Chr(34)
   ' Set Res = IEX.LogComment("Batch command : "&Batchfilepath,True,False,False,"12","Blue")
  '  IEX.SendToIex("EXECUTE_ON_IEX_HOST wscript.exe "&BatchDirName&"\Test.vbs "&Batchfilepath&"!@#10!@#True")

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
   Set Res = IEX.LogComment("UserLib Version - 1.0",True,False,False,"12","BLUE") 
   On Error Resume Next
   Set prxy = CreateObject("DotNetProxy.Proxy")
   If prxy Is Nothing Then Exit Sub
   prxy.LoadFile(EAPath+"IEX.ElementaryActions.MHCore.dll")
   Set EA = prxy.GetClass("IEX.ElementaryActions.MHCore.Manager")
   If EA Is Nothing Then Exit Sub
	strIniFilePath = IniFilePath+"ci_enphub1.ini"
   EA.Init gw.GetDotNetGateway,IniFilePath+"CI_enphub1.ini"
   On Error GoTo 0
End Sub


Function EAPath
	
	EAPath = IniFilePath+"EA\"

End Function


Sub TearDown

'--------------------------------------------------------------------------------------------------------------------------------'
'End capturing
'--------------------------------------------------------------------------------------------------------------------------------'
'Call StopCaptureBmp()
Set res = EA.Debug.EndLogging()
	'Delete BMP Files

	'Set Res = EA.DEbug.Values("BUILD_ROOT",batch_dir)
	'BatchDirName = batch_dir+"\Generic\Worker_Utilities\"
  '  Set res = iex.logcomment("Batch dir name:" &BatchDirName,True,False,False,"12","blue")

	'TestArray = Split(IEX.ActiveConnections,":")
    'IexPath = "C:\Program Files\IEX\IEX_"+TestArray(1)
    'IexPath = "C:\BMP\IEX_"+TestArray(1)

   'Batchfilepath = Chr(34)+BatchDirName+"DeleteMoveBMPFile.bat"+Chr(34)+" "+Chr(34)+"PASS"+Chr(34)+" "+Chr(34)+IexPath+Chr(34)
  '  Set Res = IEX.LogComment("Batch command : "&Batchfilepath,True,False,False,"12","Blue")
  'IEX.SendToIex("EXECUTE_ON_IEX_HOST wscript.exe "&BatchDirName&"\Test.vbs "&Batchfilepath&"!@#10!@#True")


End Sub

Sub StopCaptureBmp
	Set Res = IEX.EndCapture()
End Sub

Function FirstTimeInstallation

	FirstTimeInstallation = True
  	Set Res = EA.Debug.NavigateTo("FIRST_TIME_INSTALLATION")
 	 If Not Res.CommandSucceeded Then
		 Set Res = IEX.LogComment("Navigation to Home screen is failed !!!!",True,False,False,"12","RED")
		 FirstTimeInstallation=False
	 Else
		Set Res = IEX.LogComment("Navigation to Home screen !!!!",True,False,False,"12","BLUE") 
     End If

End Function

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
		If FailStep("Navigation to NOTIFICATION SCREEN Setup failed") Then Exit Sub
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

Sub DefaultParentalRating

	Dim flag1
	flag1 = True

	Dim saveKey
	Set Res = EA.Debug.Values("KEY_SAVE_CHANGES",saveKey) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.Values('MAX_FAVOURITES',iniValue)"".") Then Exit Sub

	Dim defaultRating
	Set Res = EA.Debug.Values("PARENTAL_DEFAULT_RATING",defaultRating) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.Values('SCROLL_ON_EDIT_FAVOURITES',iniValue)"".") Then Exit Sub

	Dim pinValue
	Set Res = EA.Debug.Values("PIN",pinValue) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.Values('SCROLL_ON_EDIT_FAVOURITES',iniValue)"".") Then Exit Sub

	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('ABSOLUTE_SCREEN')"".") Then Exit Sub
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Absolute Screen Failed") Then Exit Sub
	End If

	Set res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput1=res.ResponseString

	Set Res = EA.Debug.NavigateTo("SET_RATING") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('PLAYBACK')"".") Then Exit Sub
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Set Rating failed") Then Exit Sub
		pass = False
	End If

	Set Res = EA.Debug.FindTrace(defaultRating,StartTimeInput1)
	If Not Res.CommandSucceeded Then
		'If FailStep("Default rating is not set") Then Exit Sub
		flag1 = False
	End If

	If flag1 = False Then

		Set Res = EA.Debug.NavigateTo("PARENTAL_RATING_1_TO_DEFAULT") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('PLAYBACK')"".") Then Exit Sub
		If Not Res.CommandSucceeded Then
			If FailStep("Navigation to lowest Rating failed") Then Exit Sub
			pass = False
		End If

		Set Res = EA.Debug.SendIRCommand("BACK_UP")
		Set Res= EA.Debug.SendIRCommand(saveKey,defaultRating,startTime)
		If Not Res.CommandSucceeded Then
			Set Res = EA.Debug.FindTrace("GENERIC_MESSAGE_POP_UP",startTime)
			If Res.CommandSucceeded Then
				Set Res= EA.Debug.SendIRCommand(saveKey,defaultRating)
					If Not Res.CommandSucceeded Then
						If FailStep("default Rating  was not set") Then Exit Sub
						pass = False
					End If
			End If
		End If

	End If

	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('ABSOLUTE_SCREEN')"".") Then Exit Sub
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Absolute Screen Failed") Then Exit Sub
	End If
	
End Sub
Sub RecordBooking(StoreString)

	eventInfoTime = Split(UCase(StoreString),"TIME")

	var1 = eventInfoTime(1)
	eventStartTimeString = Split(var1," ")

	eventStartTimeFetch = Split(eventStartTimeString(2),"-")
	eventStartTime = eventStartTimeFetch(0)
	eventEndTime = eventStartTimeFetch(1)

    currentTimeString = Split(StoreString,"[")(3)
    currentTimeFetch = Split(currentTimeString,",")
    CurrentTime = currentTimeFetch(0)

    Set Res = IEX.LogComment("Start:"&eventStartTime,True,False,False,"10","BLUE")
    Set Res = IEX.LogComment("End:"&eventEndTime,True,False,False,"10","BLUE")
    Set Res = IEX.LogComment("currenttime:"&CurrentTime,True,False,False,"10","BLUE")


	Set Res = EA.Debug.Values("LEAST_EVENT_DURATION",LeastEventDuration)

	tdiff = DateDiff("s",CurrentTime,eventEndTime)
	Set Res = IEX.LogComment("tdiff:"&tdiff,True,False,False,"10","RED")
	
	If (tdiff < (LeastEventDuration * 60)) Then
		Set Res = IEX.Wait(LeastEventDuration * 60)
		Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the Command failed. The Command was: ""EA.DEBUG.NavigateTo('PLAYBACK')"".") Then Exit Sub
		If Not Res.CommandSucceeded Then
						If FailStep("Failed to go to Full Screen") Then Exit Sub
						pass = False
		End If
		Set Res = EA.Debug.NavigateTo("GUIDE") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('ABSOLUTE_SCREEN')"".") Then Exit Sub
		If Not Res.CommandSucceeded Then
						If FailStep("Navigation to guide Failed") Then Exit Sub
		End If
	End If
	Set Res = EA.Debug.SendIRCommand("RECORD","RECORD",StartTimeInput,EndTimeInput,StoreString,0.00000) : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.SendIRCommand('chNo','label',StartTimeInput,EndTimeInput,StoreString,0.00000)"".") Then Exit Sub
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to book for recording  to channel1") Then Exit Sub
			pass = False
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
Function SplitTheStringToArray(strValue)
	Dim StrArray
	StrArray = Split(strValue,",")
	SplitTheStringToArray = StrArray
End Function
Function SetProgramBannerTimeOut(timeout)

'***********************************************************************************************************************************************************************************************************************************************************************
'												Pre Condtion
' Assumption: When we enter the notification, we expect the CAFE logs to be of the format "on entry: Banner duration 10 s"
'***********************************************************************************************************************************************************************************************************************************************************************
	Dim ErrorString
	Dim FailFlag

	FailFlag = False
	Set Res = EA.DEBUG.Values("BANNER_DURATION_ARRAY", BannerDurString)
	If Not Res.CommandSucceeded Then
		ErrorString = "BANNER_DURATION_ARRAY  "
		FailFlag = True
	End If
	Set Res = EA.DEBUG.Values("NUM_OF_BANNER_DURATION_OPTIONS", NumOfBannerOptions)
	If Not Res.CommandSucceeded Then
		ErrorString = ErrorString & "NUM_OF_BANNER_DURATION_OPTIONS  "
		FailFlag = True
	End If
	Set Res = EA.DEBUG.Values("NAVIGATE_NEXT_IN_SPINNER_BOX", NavNextKey)
	If Not Res.CommandSucceeded Then
		ErrorString = ErrorString & "NAVIGATE_NEXT_IN_SPINNER_BOX  "
		FailFlag = True
	End If
	Set Res = EA.DEBUG.Values("NAVIGATE_PREV_IN_SPINNER_BOX", NavPrevKey)
	If Not Res.CommandSucceeded Then
		ErrorString = ErrorString & "NAVIGATE_PREV_IN_SPINNER_BOX  "
		FailFlag = True
	End If
	Set Res = EA.DEBUG.Values("SELECT_KEY", SelectKey)
	If Not Res.CommandSucceeded Then
		ErrorString = ErrorString & "SELECT_KEY"
		FailFlag = True
	End If
	Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES", saveKey)
	If Not Res.CommandSucceeded Then
		ErrorString = ErrorString & "KEY_SAVE_CHANGES"
		FailFlag = True
	End If
	Set Res = EA.DEBUG.Values("BACK_KEY", backKey)
	If Not Res.CommandSucceeded Then
		ErrorString = ErrorString & "BACK_KEY"
		FailFlag = True
	End If
	If FailFlag = True Then
		ErrorString = "The keywords are missing in ini file - " & ErrorString & ".Exiting the Function..."
		FailStep(ErrorString)
		SetProgramBannerTimeOut = False
	Else
		'Split the BannerDurString to array
		BannerDurArray = SplitTheStringToArray(BannerDurString)
		Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
		StartTimeInput = Res.ResponseString
		'-----------------------------------------------------------------------------------------------------------------------------------
		'        Navigate to Banner Timeout Screen
		'-----------------------------------------------------------------------------------------------------------------------------------
		Set Res = EA.DEBUG.NavigateTo("NOTIFICATIONS")
		If Not Res.CommandSucceeded Then
			FailStep("Failed to select Banner Notification screens.Exiting the function")
			SetProgramBannerTimeOut = False
		Else
				Set Res =  EA.DEBUG.FindTrace("BANNER_DURATION_ON_ENTRY", StartTimeInput,,StoreString)
				If Res.CommandSucceeded Then
					'If cafe logs corresponding to the values of banner time when we enter and exit are provided, then set the value based on the current value
					pos = InStr(StoreString," s")
					If pos <> -1 Then
						BannerStr = Mid(  StoreString,(pos-2), 2)
						BannerStr = Trim(BannerStr)
						For j= 0 To ( NumOfBannerOptions - 1)
							If (CInt(BannerStr) = CInt(BannerDurArray(j)) ) Then
								currentPos =j
								Exit For
							End If
						Next
						For j= 0 To ( NumOfBannerOptions - 1)
						If (CInt(timeout) = CInt(BannerDurArray(j)) ) Then
							destPos =j
							Exit For
						End If
						Next
						 If ( destPos > currentPos ) Then
						 	'Press nav_next key
						 	For j = 1 To (destPos - currentPos)
						 		Set Res = EA.DEBUG.SendIRCommand(NavNextKey)
						 		IEX.Wait(2.0)
						 	Next
						 End If
						 If ( destPos < currentPos) Then
						 	For j= 1 To ( currentPos - destPos )
						 		Set Res = EA.DEBUG.SendIRCommand(NavPrevKey)
						 		IEX.Wait(2.0)
						 	Next
						 End If
					End If
					SetProgramBannerTimeOut = True
					If destPos <> currentPos Then
						'save and exit
						Set Res = EA.DEBUG.SendIRCommand(saveKey,"BANNER_DURATION",StartTimeInput,EndTimeInput,StoreString,1)
						If Not Res.CommandSucceeded Then
							FailStep("The changes were not saved (No logs indicating that ,changes are saved ,appeard")
							SetProgramBannerTimeOut = False
						End If
					Else
						'Come back
						Set Res = EA.DEBUG.SendIRCommand(backKey)
					End If

				Else
					FailStep("IEX logs for On Entry log messages are not found")
					SetProgramBannerTimeOut = False
				End If
		End If
	End If
End Function

Function SetReminderAutoTune(setString)
		Set Res = EA.DEBUG.Values("NAVIGATE_NEXT_IN_SPINNER_BOX", NavNextKey)
		If Not Res.CommandSucceeded Then
			ErrorString = ErrorString & "NAVIGATE_NEXT_IN_SPINNER_BOX  "
			FailFlag = True
		End If
		Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES", saveKey)
		If Not Res.CommandSucceeded Then
			ErrorString = ErrorString & "KEY_SAVE_CHANGES"
			FailFlag = True
		End If
		Set Res = EA.DEBUG.Values("BACK_KEY", backKey)
		If Not Res.CommandSucceeded Then
			ErrorString = ErrorString & "BACK_KEY"
			FailFlag = True
		End If

		If FailFlag = True Then
			ErrorString = "The keywords are missing in ini file - " & ErrorString & ".Exiting the Function..."
			FailStep(ErrorString)
			SetReminderAutoTune = False
		Else
			Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
			StartTimeInput = Res.ResponseString
			'-----------------------------------------------------------------------------------------------------------------------------------
			'        Navigate to Reminder Autotune Option
						'On Entry Msg - on entry: Reminder auto tune No
			'-----------------------------------------------------------------------------------------------------------------------------------
			Set Res = EA.DEBUG.NavigateTo("REMINDER_AUTOTUNE")
			If Not Res.CommandSucceeded Then
				FailStep("Failed to select Reminder AutoTune Option.Exiting the function")
				SetReminderAutoTune = False
			Else
				Set Res =  EA.DEBUG.FindTrace("REMINDER_AUTOTUNE_ON_ENTRY", StartTimeInput,,StoreString)
				If Res.CommandSucceeded Then
						pos = InStr(StoreString,"tune")
						If pos <> -1 Then
							AutotuneStr = Mid(  StoreString,(pos+Len("tune")), 3)
							AutotuneStr = Trim(AutotuneStr)

							If ( setString <> "No" ) Then 'we have to set Yes
								If ( AutotuneStr = "No") Then
									Set Res = EA.DEBUG.SendIRCommand(NavNextKey)
						 			IEX.Wait(1.0)
						 		Else
						 			'Already Yes is selected
									Set Res = EA.DEBUG.SendIRCommand(backKey)
									SetReminderAutoTune = True
								End If
							Else 'setString = No
								If ( AutotuneStr <> "No") Then
									Set Res = EA.DEBUG.SendIRCommand(NavNextKey)
						 			IEX.Wait(1.0)
								End If
							End If
							If ( setString = AutotuneStr ) Then 'Do nothing, come back
								Set Res = EA.DEBUG.SendIRCommand(backKey)
								SetReminderAutoTune = True
							Else
								'save and exit
								Set Res = EA.DEBUG.SendIRCommand(saveKey)
								SetReminderAutoTune = True
							End If
						End If
				Else
						FailStep("IEX logs for On Entry log messages for Reminder Autotune are not found")
						SetReminderAutoTune = False
				End If
			End If
		End If
End Function

Function GetDurationAndTimeLeft(IEXString)
	Dim A,b,c,d,e,f,g,k,ASplit

'Finding event current event duration
A = Split(IEXString,"Time",-1)
ASplit = "a(1)=" &A(1)  &"a(2)=" &A(2)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

b = Split(A(1)," ",-1)
ASplit = "b(2)=" &b(2)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

c = Split(b(2),"-",-1)
ASplit = "c(0)=" &c(0) & "c(1)=" &c(1)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

' d(0) = StartHour  and d(1) = StartMin
d = Split(c(0),":",-1)
ASplit = "d(0)=" &d(0) & "d(1)=" &d(1)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

' e(0) = EndHour  and e(10 = EndMin
e = Split(c(1),":",-1)
ASplit = "e(0)=" &e(0) & "e(1)=" &e(1)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

'Finding current time of event
f =Split(A(2),"-",-1)
ASplit = "f(1)=" &f(1)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

g =Split(f(1)," ",-1)
ASplit = "g(3)=" &g(3)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

'k(0)=Hour and k(1)=min
k =Split(g(3),":",-1)
ASplit = "k(0)=" &k(0) &"k(1)=" &k(1)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

Dim h1,h2,h3,m1,m2,m3

h1=Val(d(0))
h2=Val(e(0))
h3=Val(k(0))

m1=Val(d(1))
m2=Val(e(1))
m3=Val(k(1))

		Dim temp1, temp2, temp3,temp4,temp5
		Dim w, x, y, z, flag
		flag = 0
'Calculating duation of the running event.

		temp1 = CInt(m1)
		temp2 = CInt(m2)
		w = (temp2-temp1)

	If ( w = 0) Then
		If (flag = 0) Then
					temp3 =CInt(h1)
					temp4 =CInt(h2)
					x = (temp4 -temp3)
					If (x <0) Then
						x = (23 + x)
					End If
			flag = 1
		End If
	End If
	If ( w < 0) Then
		If (flag = 0) Then
					w =(60+w)
					temp3 =CInt(h1)
					temp4 =CInt(h2)
					x = (temp4 -temp3-1)
					If (x <0) Then
						x = (23 + x)
					End If
			flag = 1
		End If
	End If

	If ( w > 0) Then
		If (flag = 0) Then
					temp3 =CInt(h1)
					temp4 =CInt(h2)
					x = (temp4 -temp3)
					If (x <0) Then
						x = (23 + x)
					End If
			flag = 1
		End If
	End If

		debugcomment1 = "Event duration is Hr:Min =" &x &":" &w
		Set res = IEX.LogComment (debugcomment1,True ,False ,True,"10","blue")
		duration = x &"." &w


		'Calculating time left (Remaining time) for event to complete
		flag = 0
		temp1 = CInt(m3)
		temp2 = CInt(m2)
		z = (temp2-temp1)

		If ( z = 0) Then
			If (flag = 0) Then
					temp3 =CInt(h3)
					temp4 =CInt(h2)
					y = (temp4 -temp3)
					If (y <0) Then
						y = (23 +y)
					End If
				flag = 1
			End If
		End If

	If ( z < 0) Then
		If (flag = 0) Then
					z =(60+z)
					temp3 =CInt(h3)
					temp4 =CInt(h2)
					'New added for future events
					temp5=CInt(h1)
					If (temp5 > temp3) Then
							temp4 =CInt(h1)
					End If
					' till here
					y = (temp4 -temp3-1)
					If (y <0) Then
						y = (23 + y)
					End If
			flag = 1
		End If
	End If
	If ( z > 0) Then
		If (flag = 0) Then
					temp3 =CInt(h3)
					temp4 =CInt(h2)

					y = (temp4 -temp3)
					If (y <0) Then
						y = (23 + y)
					End If
				flag = 1
		End If
	End If

	'Assumptions
	'For current events eg: 9:00 to 10:00 and current time is 9.30
	'Output will be 00:30 is the time left to finish the current event

	'For future events eg: 9:00 to 10:00 and current time is 8.30
	'Output will be 00:30 is the time left to start  the future event
		'added by Sivarm
		If ( z < 10) Then
			z = "0"&z
		End If

		debugcomment2 = "For current event Time left to finish and if future event time left to start  is Hr:Min =" &y &":" &z
		Set res = IEX.LogComment (debugcomment2,True ,False ,True,"10","blue")
		timeleft = y &"." &z
		'Prashanth comment to get only timeleft string in prog
		'returnString = duration &","&timeleft
		returnString = timeleft
		GetDurationAndTimeLeft = returnString
End Function
Function TimeDifference(StartTimeValue,EndTimeValue)

' expects in the format   = "0 15:08:43.500 13Dec "
   'START TIME
   Dim A,b,c,d
   A=Split(StartTimeValue,":",-1)
   b=Split(A(0))
   'Hour= b(1) and Min = a(1)

  Set res = IEX.LogComment (A(1),True ,False ,True,"20","blue")
    Set res = IEX.LogComment (b(1) ,True ,False ,True,"20","blue")

   c = Split(StartTimeValue," ",-1)
	Set res = IEX.LogComment (c(2) ,True ,False ,True,"20","blue")
   d=Val(c(2))
   'd date
   startValues = "Start Hour b(1) = " &b(1) &"Min a(1)=" &A(1) &"Date d=" +d
   Set res = IEX.LogComment (startValues,True ,False ,True,"20","blue")



   'END TIME
   Dim e,f,g,h
   e=Split(EndTimeValue,":",-1)
   f=Split(e(0))
   'Hour= f(1) and Min = e(1)

   g = Split(EndTimeValue," ",-1)
   h=Val(g(2))
   'h date
   endValues = "End Hour f(1) = " &f(1) &"Min e(1)=" &e(1) &"Date h=" +h
   Set res = IEX.LogComment (endValues,True ,False ,True,"20","blue")

  Dim temp1, temp2, temp3,temp4,temp5
  Dim w, x, y, z, flag
  flag = 0

  temp1 = CInt(d)
  temp2 = CInt(h)
  w = (temp2-temp1)

'if w (date) is 0 then start and end date are equal
' y hour,x min
  If ( w = 0) Then
     temp3 =CInt(A(1))
     temp4 =CInt(e(1))
     x = (temp4 -temp3)
     If (x <0) Then
      x = (60 + x)
      flag = 1
     End If
     temp3 =CInt(b(1))
     temp4 =CInt(f(1))
     If (flag = 1) Then
      temp4 = (temp4-1)
     End If
     y =(temp4-temp3)
  End If

  If ( w>0) Then
     temp5 = (w*24)

     temp3 =CInt(A(1))
     temp4 =CInt(e(1))
     x = (temp4 -temp3)
     If (x <0) Then
      x = (60 + x)
      flag = 1
     End If
     temp3 =CInt(b(1))
     temp4 =CInt(f(1))
     If (flag = 1) Then
      temp4 = (temp4-1)
     End If
     y = (temp5 + temp4-temp3)
  End If


  If ( w<0) Then
     temp6 = CInt(d)
     temp7 = (w+temp6)
     'temp7 number of days this will always >0

     temp5 = (temp7*24)

     temp3 =CInt(A(1))
     temp4 =CInt(e(1))
     x = (temp4 -temp3)
     If (x <0) Then
      x = (60 + x)
      flag = 1
     End If

     temp3 =CInt(b(1))
     temp4 =CInt(f(1))
     If (flag = 1) Then
      temp4 = (temp4-1)
     End If
     y = (temp5 + temp4-temp3)
  End If
 If x < 10 Then
	x = "0"&x
 End If

  debugcomment = y &":" &x
  Set res = IEX.LogComment (debugcomment,True ,False ,True,"20","blue")

TimeDifference= debugcomment

End Function
'This function gives the highlighted value of guard time
'Expects in the format of log "[IEX]-CAFE-PVR setup - 15 minutes is highlighted-[10:3:26, 8/12/2010]"

Function PVRSetupHighlightValue(HighlightString)

Dim A,b,ASplit

'Finding highlighted duration
A = Split(HighlightString," - ",-1)
ASplit = "a(1)=" &A(1)  &"a(0)=" &A(0)
Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

b = Split(A(1)," minute",-1)
ASplit = "b(0)=" &b(0)
Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

Dim h, value

'value=Val(b(0))
value1 = Trim(b(0))
If value1 = "Disabled" Then
	Set res = IEX.LogComment ("Disabled",True ,False ,True,"20","Green")
Else
	value = CInt(value1)
End If

Set res = IEX.LogComment (value,True ,False ,True,"20","blue")
PVRSetupHighlightValue = value

End Function
'This function collects all the values in the guard time
Function PVRCollectingValuesInArray()

	Dim MyArray(20), i , j

	For i = 1 To 20

		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","PVR_HIGHLIGHTED_GUARD_TIME",StartTime,EndTime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed") Then Exit Function
		End If

		Temp = PVRSetupHighlightValue(StoreString)

		If i = 1 Then
			MyArray(1) = Temp
		End If

		If i > 1 Then
			If MyArray(1) = Temp Then
			'Storing the number of item in the 0th array
				MyArray(0)  = i
				Set Res = IEX.SendIRCommand("SELECT_LEFT")
				iex.Wait(2)

				Exit For
			End If
		End If

		MyArray(i) = Temp

		Set res = IEX.LogComment (MyArray(i),True ,False ,True,"20","Green")

	Next

	Set res = IEX.LogComment (i,True ,False ,True,"20","Green")

	PVRCollectingValuesInArray = MyArray

End Function

'this function set the values of guard time a=Start and b = End guard time
Function setguardtime(A,B)

	Dim Apply_change_key
	Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES",Apply_change_key)
		If Not res.CommandSucceeded Then
			If FailStep("KEY_SAVE_CHANGES key is not defined in the ini file") Then Exit Function
	End If


	Dim MyArray(20), i , j
	'Setting start guard ext to a value
	EA.DEBUG.NavigateTo("STARTRECEXT_IN_PVRSETUP_FROM_BEGIN")
	For i = 1 To 20
		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","PVR_HIGHLIGHTED_GUARD_TIME",StartTime,EndTime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / not getting expected log") Then Exit Function
		End If

		Temp = PVRSetupHighlightValue(StoreString)

		If Temp = A Then
			Set Res = IEX.LogComment("Setting Start guard time to ",True,False,False,"10","blue")
			Set res = IEX.LogComment (Temp,True ,False ,True,"20","Green")
			Exit For
		End If


	Next
	'Setting end guard ext to b value
	EA.DEBUG.NavigateTo("ENDRECEXT_IN_PVRSETUP_FROM_STARTREC")
	For j = 1 To 20

		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","PVR_HIGHLIGHTED_GUARD_TIME",StartTime,EndTime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / not getting expected log") Then Exit Function
		End If

		Temp = PVRSetupHighlightValue(StoreString)

		If Temp = B Then
			Set Res = IEX.LogComment("Setting End guard time to ",True,False,False,"10","blue")
			Set res = IEX.LogComment (Temp,True ,False ,True,"20","Green")
			Exit For
		End If

	Next


	Set Res = EA.DEBUG.SendIRCommand(Apply_change_key,"USER_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
	If Not Res.CommandSucceeded Then
		Set Res = EA.DEBUG.SendIRCommand("BACK_UP","USER_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to apply changes in PVR settings") Then Exit Function
			pass=False
		End If
	End If

End Function

Function SetupHighlightValueBanner(HighlightString)

Dim A,B,ASplit

'Finding highlighted duration
A = Split(HighlightString," - ",-1)
ASplit = "a(1)=" &A(1)  &"a(0)=" &A(0)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

B = Split(A(1)," s ",-1)
ASplit = "b(0)=" &b(0)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

Dim h, value

'value=Val(B(0))
value1 = Trim(b(0))
If value1 = "Disabled" Then
	Set res = IEX.LogComment ("Disabled",True ,False ,True,"20","Green")
Else
	value = CInt(value1)
End If

'Set res = IEX.LogComment (value,True ,False ,True,"20","blue")
SetupHighlightValueBanner = value

End Function
Function SetupHighlightValue(HighlightString)

Dim A,B,ASplit

'Finding highlighted duration
A = Split(HighlightString," - ",-1)
ASplit = "a(1)=" &A(1)  &"a(0)=" &A(0)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

B = Split(A(1)," minute",-1)
ASplit = "b(0)=" &B(0)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

Dim h, value

value=Split(B(0)," ",-1)
value1 = Trim(value(0))
If value1 = "Disabled" Then
  Set res = IEX.LogComment ("Disabled",True ,False ,True,"20","Green")
Else
  value = value1
End If

'Set res = IEX.LogComment (value,True ,False ,True,"20","blue")
SetupHighlightValue = value

End Function



'This function collects all the values in the guard time
Function CollectingValuesInArray()

	Dim MyArray(20), i , j

	For i = 1 To 20

		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","HIGHLIGHT_VALUE",StartTime,Endtime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / Not getting highlight value") Then Exit Function
		End If

		Temp = SetupHighlightValue(StoreString)

		If i = 1 Then
			MyArray(1) = Temp
		End If

		If i > 1 Then
			If  Temp  = MyArray(1) Then
			'Storing the number of item in the 0th array
				MyArray(0)  = i
				Set Res = IEX.SendIRCommand("SELECT_LEFT")
				iex.Wait(2)

				Exit For
			End If
		End If

		MyArray(i) = Temp

		Set res = IEX.LogComment (MyArray(i),True ,False ,True,"20","Green")

	Next

	Set res = IEX.LogComment (i,True ,False ,True,"20","Green")

	CollectingValuesInArray = MyArray
End Function
'This function collects all the values in the guard time
Function CollectingValuesInArrayBanner()

	Dim MyArray(20), i , j

	For i = 1 To 20

		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","HIGHLIGHT_VALUE",StartTime,Endtime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / Not getting highlight value") Then Exit Function
		End If

		Temp = SetupHighlightValueBanner(StoreString)

		If i = 1 Then
			MyArray(1) = Temp
		End If

		If i > 1 Then
			If  Temp  = MyArray(1) Then
			'Storing the number of item in the 0th array
				MyArray(0)  = i
				Set Res = IEX.SendIRCommand("SELECT_LEFT")
				iex.Wait(2)

				Exit For
			End If
		End If

		MyArray(i) = Temp

		Set res = IEX.LogComment (MyArray(i),True ,False ,True,"20","Green")

	Next

	Set res = IEX.LogComment (i,True ,False ,True,"20","Green")

	CollectingValuesInArrayBanner = MyArray

End Function
Function CollectingValuesInArrayForAudio()

	Dim MyArray(20), i , j

	For i = 1 To 20

		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","HIGHLIGHT_VALUE",StartTime,Endtime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / Not getting highlight value") Then Exit Function
		End If

		Temp = SetupHighlightValueForAudio(StoreString)

		If i = 1 Then
			MyArray(1) = Temp
		End If

		If i > 1 Then
			If  Temp  = MyArray(1) Then
			'Storing the number of item in the 0th array
				MyArray(0)  = i
				Set Res = IEX.SendIRCommand("SELECT_LEFT")
				iex.Wait(2)

				Exit For
			End If
		End If

		MyArray(i) = Temp

		Set res = IEX.LogComment (MyArray(i),True ,False ,True,"20","Green")

	Next

	Set res = IEX.LogComment (i,True ,False ,True,"20","Green")

	CollectingValuesInArrayForAudio = MyArray

End Function

Function SetScreenSaverValue(A)

	Dim Apply_change_key
	Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES",Apply_change_key)
		If Not res.CommandSucceeded Then
			If FailStep("KEY_SAVE_CHANGES key is not defined in the ini file") Then Exit Function
	End If


	Dim MyArray(20), i , j

	For i = 1 To 20
		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","HIGHLIGHT_VALUE",StartTime,Endtime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / not getting expected log") Then Exit Function
		End If

		Temp = SetupHighlightValue(StoreString)

		If Temp = A Then
			Set Res = IEX.LogComment("Setting Start guard time to ",True,False,False,"10","blue")
			Set res = IEX.LogComment (Temp,True ,False ,True,"20","Green")
			Exit For
		End If

	Next

	Set Res = EA.DEBUG.SendIRCommand(Apply_change_key,"USER_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
	If Not Res.CommandSucceeded Then
		Set Res = EA.DEBUG.SendIRCommand("BACK_UP","USER_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to apply changes in PVR settings") Then Exit Function
			pass=False
		End If
	End If

End Function

Function ScreenSaverReporting(ExpectedValue, ActualValue)

	Set objFSO = CreateObject("Scripting.FileSystemObject")
	'Set objFile = objFSO.CreateTextFile("C:\ScriptLog.txt")
	Set objTextFile = objFSO.OpenTextFile ("C:\Values.xls", 8, True)

objTextFile.WriteLine(ExpectedValue & vbTab & ActualValue )
objTextFile.Close

End Function

Function  AllGuardTimeRecordPlayback(StartRecordExt,EndRecordExt,ServiceTorecord,TimeLeftOnServiceTorecord,RecordedEventduration)

	Set objFSO = CreateObject("Scripting.FileSystemObject")
	'Set objFile = objFSO.CreateTextFile("C:\ScriptLog.txt")
	Set objTextFile = objFSO.OpenTextFile ("C:\Values.xls", 8, True)

	objTextFile.WriteLine(StartRecordExt & vbTab & EndRecordExt & vbTab & ServiceTorecord & vbTab & TimeLeftOnServiceTorecord & vbTab & RecordedEventduration)
	objTextFile.Close

End Function
Function  AllPFbannerTimeWithActual(ExpectedBannerDuration,ActualBannerDuration)

	Set objFSO = CreateObject("Scripting.FileSystemObject")
	'Set objFile = objFSO.CreateTextFile("C:\ScriptLog.txt")
	Set objTextFile = objFSO.OpenTextFile ("C:\Values.xls", 8, True)

	objTextFile.WriteLine(ExpectedBannerDuration & vbTab & ActualBannerDuration )
	objTextFile.Close

End Function

Function ChangeTimeFormatToDateDiff(TimeGiven)

 'TimeGiven= "0 15:08:43.500 13Dec "
'Change to the format of StartTime to fromDate="31-Jan-09 15:08:43"

 Dim A,B,c,d,E,f
 A=Split(TimeGiven," ",-1)
 B=Split(A(1),".",-1)

' Date
c = Val(A(2))
Set res = IEX.LogComment (c,True ,False ,True,"20","blue")
'Month
 d=Split(A(2),c,-1)
 Set res = IEX.LogComment (d(1) ,True ,False ,True,"20","blue")
'Time
 Set res = IEX.LogComment (B(0) ,True ,False ,True,"20","blue")

'Finding the year based on current system time
'Fault in the mid of script when year changes
Dim myDateString
myDateString = Date()
Set res = IEX.LogComment (myDateString,True ,False ,True,"20","blue")
 E=Split(myDateString,"/",-1)
 Set res = IEX.LogComment (E(2) ,True ,False ,True,"20","blue")

TimeInFormatDateDiff = c&"-"&d(1)&"-"&E(2)&" "&B(0)
 Set res = IEX.LogComment (TimeInFormatDateDiff ,True ,False ,True,"20","blue")

ChangeTimeFormatToDateDiff= TimeInFormatDateDiff

End Function
Function TimeDifferenceInSecordswithDateDiff(StartTime, Endtime)

'it get the value in
 'TimeGiven= "0 15:08:43.500 13Dec "
'Change to the format of StartTime to fromDate="31-Jan-09 15:08:43"
'then take the difference in seconds and returns it

FirstVal =	ChangeTimeFormatToDateDiff(StartTime)

SecondVal =	ChangeTimeFormatToDateDiff(Endtime)

value = DateDiff("s",FirstVal,SecondVal)

TimeDifferenceInSecordswithDateDiff = value

End Function

Function SetBannerDuration(A)

	Dim Apply_change_key
	Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES",Apply_change_key)
		If Not res.CommandSucceeded Then
			If FailStep("KEY_SAVE_CHANGES key is not defined in the ini file") Then Exit Function
	End If


	Dim MyArray(20), i , j
	'Setting
	For i = 1 To 20
		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","HIGHLIGHT_VALUE",StartTime,EndTime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / not getting expected log") Then Exit Function
		End If

		Temp = SetupHighlightValueBanner(StoreString)

		If Temp = A Then
			Set Res = IEX.LogComment("Setting Start guard time to ",True,False,False,"10","blue")
			Set res = IEX.LogComment (Temp,True ,False ,True,"20","Green")
			Exit For
		End If


	Next


	Set Res = EA.DEBUG.SendIRCommand(Apply_change_key,"USER_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
	If Not Res.CommandSucceeded Then
		Set Res = EA.DEBUG.SendIRCommand("BACK_UP","USER_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to apply changes in PVR settings") Then Exit Function
			pass=False
		End If
	End If
	
	Set Res = EA.DEBUG.NavigateTo("FULLSCREEN_NAVIGATION")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move full screen") Then Exit Function
		pass = False
	End If

	


End Function
Function SetAudioSettingsParams(A)

	Dim Apply_change_key
	Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES",Apply_change_key)
		If Not res.CommandSucceeded Then
			If FailStep("KEY_SAVE_CHANGES key is not defined in the ini file") Then Exit Function
	End If


	Dim MyArray(20), i , j
	'Setting
	For i = 1 To 20
		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","HIGHLIGHT_VALUE",StartTime,EndTime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / not getting expected log") Then Exit Function
		End If

		Temp = SetupHighlightValueForAudio(StoreString)

		If Temp = A Then
			Set Res = IEX.LogComment("Setting Start guard time to ",True,False,False,"10","blue")
			Set res = IEX.LogComment (Temp,True ,False ,True,"20","Green")
			Exit For
		End If


	Next


	Set Res = EA.DEBUG.SendIRCommand(Apply_change_key,"USER_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
	If Not Res.CommandSucceeded Then
		Set Res = EA.DEBUG.SendIRCommand("BACK_UP","USER_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to apply changes in PVR settings") Then Exit Function
			pass=False
		End If
	End If

	Set Res = EA.DEBUG.NavigateTo("FULLSCREEN_NAVIGATION")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move full screen") Then Exit Function
		pass = False
	End If

End Function
Function SetAudioTypesParams(A)

	Dim Apply_change_key
	Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES",Apply_change_key)
		If Not res.CommandSucceeded Then
			If FailStep("KEY_SAVE_CHANGES key is not defined in the ini file") Then Exit Function
	End If


	Dim MyArray(20), i , j
	'Setting
	For i = 1 To 20
		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","HIGHLIGHT_VALUE",StartTime,EndTime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / not getting expected log") Then Exit Function
		End If

		Temp = SetupHighlightValueForAudio(StoreString)

		If Temp = A Then
			Set Res = IEX.LogComment("Setting Start guard time to ",True,False,False,"10","blue")
			Set res = IEX.LogComment (Temp,True ,False ,True,"20","Green")
			Exit For
		End If


	Next


	Set Res = EA.DEBUG.SendIRCommand(Apply_change_key,"INSTALLATION_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
	If Not Res.CommandSucceeded Then
		Set Res = EA.DEBUG.SendIRCommand("BACK_UP","INSTALLATION_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to apply changes in installation settings") Then Exit Function
			pass=False
		End If
	End If

	Set Res = EA.DEBUG.NavigateTo("FULLSCREEN_NAVIGATION")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move full screen") Then Exit Function
		pass = False
	End If

End Function
Function SetupHighlightValueForAudio(HighlightString)

Dim A,B,ASplit

'Finding highlighted duration
A = Split(HighlightString," - ",-1)
ASplit = "a(1)=" &A(1)  &"a(0)=" &A(0)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

B = Split(A(1)," is",-1)
ASplit = "b(0)=" &B(0)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

Dim h, value

value=B(0)

'Set res = IEX.LogComment (value,True ,False ,True,"20","blue")
SetupHighlightValueForAudio = value

End Function

Function SetReminderNotification(A)

	Dim Apply_change_key
	Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES",Apply_change_key)
		If Not res.CommandSucceeded Then
			If FailStep("KEY_SAVE_CHANGES key is not defined in the ini file") Then Exit Function
	End If
	A=CStr(A)


	Dim MyArray(20), i , j
	'Setting
	For i = 1 To 20
		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","HIGHLIGHT_VALUE",StartTime,EndTime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / not getting expected log") Then Exit Function
		End If

		Temp = SetupHighlightValue(StoreString)

		If Temp = A Then
			Set Res = IEX.LogComment("Setting Reminder Notification duration to ",True,False,False,"10","blue")
			Set res = IEX.LogComment (Temp,True ,False ,True,"20","Green")
			Exit For
		End If


	Next


    Set Res = EA.DEBUG.NavigateTo("SAVE_CHANGES")
	If Not Res.CommandSucceeded Then
		Set Res = EA.DEBUG.SendIRCommand("BACK_UP","USER_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to apply changes in PVR settings") Then Exit Function
			pass=False
		End If
	End If

	Set Res = EA.DEBUG.NavigateTo("FULLSCREEN_NAVIGATION")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move full screen") Then Exit Function
		pass = False
	End If

End Function

' It returns the service numbers of channels the service number at index 0 is one negative channel
Function GetServiceNumbers(numPosChannels)
	Dim posServiceNumbers

    Dim funcStartTime,funcEndTime,funcStoreString,serviceNameLog

	Set Res=EA.Debug.NavigateTo("GUIDE"): If Res.CommandExecutionFailed Then If noTest("IEX server reported that the Command failed. The Command was: ""EA.DEBUG.NavigateTo('GUIDE')"".") Then Exit Function

	If Not Res.CommandSucceeded Then
		If FailStep("UserLib: Guide not launched") Then Exit Function
	End If

	Set Res = EA.Debug.SendIRCommand("SELECT_LEFT","SERVICE_NAME_COLUMN",funcStartTime,funcEndTime,funcStoreString,0.0000)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to go to Service Name Column") Then Exit Function
		pass = False
	End If

'Get a negative service number
	Set Res = EA.Debug.SendIRCommand("SELECT_UP","SERVICE_NAME_COLUMN",funcStartTime,funcEndTime,funcStoreString,0.0000)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to go to Service Name Column") Then Exit Function
		pass = False
	End If

   'Negative service numbers
	posServiceNumbers(0)=Split(Trim(Split(funcStoreString,"-")(4))," ")(0)

	'Get the positive channel values
	For i=1 To numPosChannels
		Set Res = EA.Debug.SendIRCommand("SELECT_DOWN","SERVICE_NAME_COLUMN",funcStartTime,funcEndTime,funcStoreString,0.0000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to go to Next Service") Then Exit Function
			pass = False
		End If

		posServiceNumbers(i)=Split(Trim(Split(funcStoreString,"-")(4))," ")(0)
	Next
	GetServiceNumbers=posServiceNumbers
End Function
Function returnRatioString(Input2)

'// example Input = "[IEX]-CAFE-TV Setup On exit - Port: 0, Aspect Ratio: 1, FormatType: 24"
'//                   Output = ?0,1,24?

   '             // removing DateTime And All alphabetic characters

stringAfterRemDateTime = Split(Input2,"-[",-1)

'Input1 = stringAfterRemDateTime(1)
Input1 = Left(Input2,Len(Input2)-Len(stringAfterRemDateTime(UBound(stringAfterRemDateTime)))-2)

Input1 = Right(Input1,(Len(Input1) - (InStr(1, Input1,"<<DEBUG>>") + Len("<<DEBUG>>"))))
strNumeric = "0123456789,#"  '// Used to check for numeric characters.
For i = 1 To Len(Input1)
  strChar = Mid(Input1,i,1)
  If InStr(strNumeric,strChar) Then
      CleanedString = CleanedString & strChar
  End If
Next

returnRatioString = CleanedString

End Function

Function SetMenuOptions(IniLabelHighlighted,IniLabelOnEntry,NumberOfOptions,StartTimeInput)

	Set Res = EA.DEBUG.Values("BACK_UP_KEY ",BACK)
	Set Res = EA.Debug.FindTrace(IniLabelOnEntry,StartTimeInput,1.000,StoreString1)
	If Res.CommandSucceeded Then
		Set Res = EA.Debug.SendIRCommand("BACK_UP")
		SetMenuOptions = 1
		Exit Function
    End If

	'Setting
	For i = 1 To CInt(NumberOfOptions)
		Set res = EA.Debug.SendIRCommand("SELECT_RIGHT",IniLabelHighlighted,StartTime,EndTime,StoreString,1)
		If Not res.CommandSucceeded Then
		'	If FailStep("UserLib:Test failed / not getting expected log") Then Exit Sub
		Else
			Set Res = IEX.LogComment("Userlib: SetMenuOptions- option found :"&IniLabelHighlighted,True,False,False,"10","blue")
		'	Set res = IEX.LogComment (Temp,True ,False ,True,"20","Green")
			SetMenuOptions = 2
			Exit For
		End If
	Next

 	If i>CInt(NumberOfOptions) Then
		If FailStep("UserLib:SetMenuOptions : "&IniLabelHighlighted&" not found") Then Exit Function
		SetMenuOptions = 0
 	End If
	
	Set res = EA.Debug.SendIRCommand(BACK,"SETTING_CONFIRMATION_POPUP",StartTime,EndTime,StoreString,1)

End Function

Function SetupHighlightValueForTimeLag(HighlightString)

Dim A,B,ASplit

'Finding highlighted duration
A = Split(HighlightString," - ",-1)
ASplit = "a(1)=" &A(1)  &"a(0)=" &A(0)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

B = Split(A(1),"ms",-1)
ASplit = "b(0)=" &B(0)
'Set res = IEX.LogComment (ASplit,True,False,True,"25","Blue")

Dim h, value

value=B(0)

'Set res = IEX.LogComment (value,True ,False ,True,"20","blue")
SetupHighlightValueForTimeLag = value

End Function


'This function collects all the values in the guard time
Function CollectingValuesInArrayForTimeLag(NoOfOptions)

	Dim MyArray(20), i , j

	For i = 1 To NoOfOptions

		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","HIGHLIGHT_VALUE",StartTime,Endtime,StoreString,10)
		If Not res.CommandSucceeded Then
			If FailStep("Test failed / Not getting highlight value") Then Exit Function
		End If

		Temp = SetupHighlightValueForTimeLag(StoreString)

		If i = 1 Then
			MyArray(1) = Temp
		End If

		If i > 1 Then
			If  Temp  = MyArray(1) Then
			'Storing the number of item in the 0th array
				MyArray(0)  = i
				Set Res = IEX.SendIRCommand("SELECT_LEFT")
				iex.Wait(2)

				Exit For
			End If
		End If

		MyArray(i) = Temp

		Set res = IEX.LogComment (MyArray(i),True ,False ,True,"20","Green")

	Next

	Set res = IEX.LogComment (i,True ,False ,True,"20","Green")

	CollectingValuesInArrayForTimeLag = MyArray

End Function

Function PauseOnEventEndPFBanner(LogStringContainingEventInfo, timeBeforeEventEnd)

	Set Res=IEX.LogComment("Userlib : PauseOnEventEndPFBanner Entry ",True,False,False,"10","Blue")
     PauseOnEventEndPFBanner = False 
     Dim splitString
	If LogStringContainingEventInfo=Empty Or LogStringContainingEventInfo="" Or timeBeforeEventEnd=Empty Or timeBeforeEventEnd="" Then
		Set Res=IEX.LogComment("Userlib : PauseOnEventEndPFBanner Exit with failure - LOG STRING OR TIME IS EMPTY!!! ",True,False,False,"10","Red")
		Set Res=IEX.LogComment("LogStringContainingEventInfo: "&LogStringContainingEventInfo ,True,False,False,"10","Red")
		Exit Function
	End If
     splitString=Split(LogStringContainingEventInfo,"-")

     eventStartTime=splitString(UBound(splitString)-4)
     eventEndTime=splitString(UBound(splitString)-3)
     eventEndTimeMinutes=(CInt(Split(eventEndTime,":")(0))*60)+CInt(Split(eventEndTime,":")(1))
     CurrentTime=Trim(Split(Trim(Split(splitString(UBound(splitString)),",")(0)),"[")(1))
     CurrentTimeMinutes=(CInt(Split(CurrentTime,":")(0))*60)+CInt(Split(CurrentTime,":")(1))
     If (eventEndTimeMinutes<CurrentTimeMinutes) Then
                             tdiff = eventEndTimeMinutes-CurrentTimeMinutes + (24*60)
     Else
                             tdiff=eventEndTimeMinutes-CurrentTimeMinutes
     End If
	Set Res=IEX.LogComment("Userlib : PauseOnEventEndPFBanner tdiff:"&tdiff&"minutes",True,False,False,"10","Orange")
     If (CInt(tdiff) > CInt(timeBeforeEventEnd)) Then

     Else
                 Set Res = IEX.Wait(CInt(tdiff)*60)
                 PauseOnEventEndPFBanner = True
     End If
     
Set Res=IEX.LogComment("Userlib : PauseOnEventEndPFBanner Exit with success ",True,False,False,"10","Blue")

End Function




Function PauseOnEventEndGuide(LogStringContainingEventInfo, timeBeforeEventEnd)
	Set Res=IEX.LogComment("Userlib : PauseOnEventEndPFBanner Entry ",True,False,False,"10","Blue")
	PauseOnEventEndGuide = False
	
	If LogStringContainingEventInfo=Empty Or LogStringContainingEventInfo="" Or timeBeforeEventEnd=Empty Or timeBeforeEventEnd="" Then
		Set Res=IEX.LogComment("Userlib : PauseOnEventEndGuide Exit with failure - LOG STRING or TIME IS EMPTY!!! ",True,False,False,"10","Red")
		'Set Res=IEX.LogComment("timeBeforeEventEnd: "&timeBeforeEventEnd ,True,False,False,"10","Red")
		Set Res=IEX.LogComment("LogStringContainingEventInfo: "&LogStringContainingEventInfo ,True,False,False,"10","Red")
		Exit Function
	End If
	eventInfoTime = Split(UCase(LogStringContainingEventInfo),"TIME")

	var1 = eventInfoTime(1)
	eventStartTimeString = Split(var1," ")

	eventStartTimeFetch = Split(eventStartTimeString(2),"-")
	eventStartTime = eventStartTimeFetch(0)
	eventEndTime = eventStartTimeFetch(1)

	currentTimeString = Split(LogStringContainingEventInfo,"[")(3)
    currentTimeFetch = Split(currentTimeString,",")
    CurrentTime = currentTimeFetch(0)

	tdiff = DateDiff("s",CurrentTime,eventEndTime)

	Set Res = EA.Debug.Values("LEAST_EVENT_DURATION",LeastEventDuration)

	'get the max time among timeBeforeEventEnd and LeastEventDuration
	If (CInt(LeastEventDuration)>CInt(timeBeforeEventEnd)) Then
		minTimeBeforeEventEnd=CInt(LeastEventDuration)*60
	Else
		minTimeBeforeEventEnd=CInt(timeBeforeEventEnd)*60
	End If

	If (tdiff < minTimeBeforeEventEnd) Then
		Set Res = IEX.Wait(tdiff)
		PauseOnEventEndGuide = True
	End If
Set Res=IEX.LogComment("Userlib : PauseOnEventEndPFBanner Exit ",True,False,False,"10","Blue")
	
End Function
'LogString is of the format [IEX]-CAFE-[IEX]-CAFE pvr planner list size is:
Function NumItemsInPlanner(LogString)
	Temp=Trim(Split(LogString,"is:")(1))
	NumItemsInPlanner=CInt(Trim(Split(Temp," ")(0)))
End Function


'LogString is of the format [IEX]-CAFE-[IEX]-CAFE-Planner-Event Highlighted
Function EventNameFromPlannerItem(LogString)
	Temp=Trim(Split(LogString,"Event:")(1))
	EventNameFromPlannerItem=Trim(Split(Temp,",")(0))
End Function


'LogString is of the format [IEX]-CAFE-[IEX]-CAFE-Planner-Event Highlighted
Function ServiceNumberFromPlannerItem(LogString)
	Temp=Trim(Split(LogString,"Service:")(1))
	ServiceNumberFromPlannerItem=Trim(Split(Temp,",")(0))
End Function

Function TimeForCurrentEventEnd(StoreString)

	eventInfoTime = Split(UCase(StoreString),"TIME")

	var1 = eventInfoTime(1)
	eventStartTimeString = Split(var1," ")

	eventStartTimeFetch = Split(eventStartTimeString(2),"-")
	eventStartTime = eventStartTimeFetch(0)
	eventEndTime = eventStartTimeFetch(1)

	currentTimeString = Split(StoreString,"[")(3)
    currentTimeFetch = Split(currentTimeString,",")
    CurrentTime = currentTimeFetch(0)

	Set Res = EA.Debug.Values("LEAST_EVENT_DURATION",LeastEventDuration)

	tdiff = DateDiff("s",CurrentTime,eventEndTime)
	'IEX.LogComment("tdiff:"&tdiff,True,False,False,"10","RED")

	TimeForCurrentEventEnd = tdiff
End Function

Function EmptyPVRList(IsRecordedPlanner, StartTimeInput)
	Set Res=IEX.LogComment("UserLib: EmptyPVRList: IsRecordedPlanner=" & CStr(IsRecordedPlanner) & ", StartTimeInput=" & CStr(StartTimeInput),True,False,False,"10","Blue")
	flag = True
	EmptyPVRList = True
	Set Res = EA.DEBUG.Values("DELETE_PVR_EVENTS",DeletePVREvents)

	Set Res = EA.DEBUG.Values("DISMISS_POPUP",DismissPopUp)

	Do While flag = True

		Set Res = EA.Debug.FindTrace("PVR_PLANNER",StartTimeInput,10.00000,StoreString)
		If Res.CommandSucceeded Then
			plannerSize=NumItemsInPlanner(StoreString)
			If plannerSize = 0 Then
				Set Res=IEX.LogComment("Planner list emtpy",True,False,False,"10","Blue")
				Exit Do
			Else
				Set Res=IEX.LogComment("Found " & CStr(plannerSize) & " items in planner", True, False, False, "10", "Blue")
				
			End If
		Else
			If FailStep("Failed To Fetchnumber items in Planner") Then Exit Function
			EmptyPVRList = False
			Exit Do
		End If
		
		'The delete flow is different for locked and unlocked event
		lockedEvent=True
	
		Set Res = EA.Debug.FindTrace("PLANNER_EVENT_LOCKED",StartTimeInput,10.00000,StoreString)
		If Not Res.CommandSucceeded Then
			lockedEvent=False
		End If
		
		StartTimeInput = IEX.SendToIex("GET_DATE_AND_TIME").ResponseString
		
		If lockedEvent Then
			If IsRecordedPlanner = True Then
				Set Res = EA.Debug.SendIRCommand(DeletePVREvents,"LOCKED_RECORDED_EVENT_DELETE_POPUP",StartTimeInput,EndTimeInput,StoreString,10.00000)
			Else
				Set Res = EA.Debug.SendIRCommand(DeletePVREvents,"LOCKED_BOOKING_CANCEL_POPUP",StartTimeInput,EndTimeInput,StoreString,10.00000)
				If Not Res.CommandSucceeded Then
					Set Res = EA.Debug.FindTrace("LOCKED_RECORDED_EVENT_DELETE_POPUP",StartTimeInput,10.00000,StoreString)
				End If
			End If
			If Res.CommandSucceeded Then
				Set Res = EA.Debug.NavigateTo("PIN_ENTER")
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to enter the PIN") Then Exit Function
					EmptyPVRList = False
				End If
				Set Res = IEX.Wait(2.00000)

			Else
				Set Res=IEX.LogComment("Failed to delete entry from planner",True,False,False,"10","Orange")
				EmptyPVRList = False
			End If
		Else
			If IsRecordedPlanner = True Then
				Set Res = EA.Debug.SendIRCommand(DeletePVREvents,"RECORDED_EVENT_DELETE_POPUP",StartTimeInput,EndTimeInput,StoreString,10.00000)
			Else
				Set Res = EA.Debug.SendIRCommand(DeletePVREvents,"BOOKING_CANCEL_POPUP",StartTimeInput,EndTimeInput,StoreString,10.00000)
				If Not Res.CommandSucceeded Then
					Set Res = EA.Debug.FindTrace("RECORDED_EVENT_DELETE_POPUP",StartTimeInput,10.00000,StoreString)
				End If
			End If
			If Res.CommandSucceeded Then
				Set Res = EA.Debug.SendIRCommand(DismissPopUp,"",StartTimeInput,EndTimeInput,StoreString,0.0000)
				Set Res = IEX.Wait(2.00000)
			Else
				Set Res=IEX.LogComment("Failed to delete entry from planner",True,False,False,"10","Orange")
				EmptyPVRList = False
			End If
		End If
	Loop
	Set Res=IEX.LogComment("UserLib: EmptyPVRList : End",True,False,False,"10","Blue")

End Function

Function HighlightEventInPlanner(SearchEventName,ChNumber,BookedEnterTime)
	pass = True

     Set Res = IEX.LogComment("Entering Userlib: HighlightEventInPlanner : Args -  "&SearchEventName&" , "&ChNumber&" , "&BookedEnterTime ,True,False,False,"12","ORANGE")

	Set Res = EA.DEBUG.Values("SCROLL_DOWN_ON_PLANNER",scrollDownPlanner)
	Set Res = EA.DEBUG.Values("SCROLL_UP_ON_PLANNER",scrollUpPlanner)

	Set Res = EA.Debug.FindTrace("PLANNER_RECORDED_EMPTY",BookedEnterTime,5.00000,StoreString)
	If Res.CommandSucceeded Then
		Set Res=IEX.LogComment("Planner list is emtpy cannot Scroll to specified event" & SearchEventName,True,False,False,"10","Orange")
		HighlightEventInPlanner = False
		Exit Function
	End If

	Set Res = EA.Debug.FindTrace("PVR_PLANNER",BookedEnterTime,5.00000,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to get the planner size") Then Exit Function
		pass=False
	End If

	plannerSize=NumItemsInPlanner(StoreString)

	Set Res = EA.Debug.FindTrace("GENERIC_PLANNER_EVENTS",BookedEnterTime,5.00000,StoreString)
	If Not Res.CommandSucceeded Then
		Set Res=IEX.LogComment("Could not highlight events as there are no events in planner" & SearchEventName,True,False,False,"10","Orange")
		pass=False
	End If

	If plannerSize = 1 Then
		Set Res=IEX.LogComment("Only one item in planner",True,False,False,"10","Orange")
		serviceNumBefore=ServiceNumberFromPlannerItem(StoreString)
		eventNameBefore=EventNameFromPlannerItem(StoreString)
		If CInt(serviceNumBefore)=CInt(ChNumber) And Not CBool(StrComp(eventNameBefore,SearchEventName,1)) Then
			eventPresentFlag=True
			pass = True
		End If

		If eventPresentFlag=False Then
		Set Res=IEX.LogComment("highlighted event name is different from expected event name" & SearchEventName,True,False,False,"10","Red")
			HighlightEventInPlanner = False
			pass=False
		End If

		If pass = True Then
			HighlightEventInPlanner = True
		End If

		Exit Function
	End If

	pass1 = False
	eventPresentFlag=False
	'Now check if the event is booked
	For i=1 To plannerSize -1
		serviceNumBefore=ServiceNumberFromPlannerItem(StoreString)
		eventNameBefore=EventNameFromPlannerItem(StoreString)
		If CInt(serviceNumBefore)=CInt(ChNumber) And Not CBool(StrComp(eventNameBefore,SearchEventName,1)) Then
			eventPresentFlag=True
			pass1 = True
			Exit For
		End If
		Set Res = EA.Debug.SendIRCommand(scrollDownPlanner,"GENERIC_PLANNER_EVENTS",BookedEnterTime,EndTimeInput,StoreString)
	Next

	If (pass1 = False) Then
		For i=1 To plannerSize - 1
			serviceNumBefore=ServiceNumberFromPlannerItem(StoreString)
			eventNameBefore=EventNameFromPlannerItem(StoreString)
			If CInt(serviceNumBefore)=CInt(ChNumber) And Not CBool(StrComp(eventNameBefore,SearchEventName,1)) Then
				eventPresentFlag=True
				pass1 = True
				Exit For
			End If
			Set Res = EA.Debug.SendIRCommand(scrollUpPlanner,"GENERIC_PLANNER_EVENTS",BookedEnterTime,EndTimeInput,StoreString)
		Next
	End If

	If eventPresentFlag=False Then
	Set Res=IEX.LogComment("Failed to highlight the event name" & SearchEventName,True,False,False,"10","Orange")
		'If FailStep("Failed to highlight the event name " & SearchEventName) Then Exit Function
		HighlightEventInPlanner = False
		pass=False
	End If

	If pass = True Then
		HighlightEventInPlanner = True
	End If

End Function

Function EventNameFromPFBanner(LogString)
 SplitString=Split(LogString,"-")
 If UBound(SplitString)<3 Then
  Set Res=IEX.LogComment("Failed to get event name ",True,False,False,"10","Red")
  If FailStep("Log that was passed is"& LogString) Then Exit Function
 End If
 EventNameFromPFBanner=Trim(SplitString(3))
End Function

Function EventDateFromPFBanner(LogString)
 SplitString=Split(LogString,"-")
 If UBound(SplitString)<6 Then
  Set Res=IEX.LogComment("Failed to get event date ",True,False,False,"10","Red")
  If FailStep("Log that was passed is"& LogString) Then Exit Function
 End If
 EventDateFromPFBanner=Trim(SplitString(6))
End Function
Function SetOptions(IniLabelHighlighted,IniLabelOnEntry,Navigationkey,NumberOfOptions,StartTimeInput)

	Set Res = EA.Debug.FindTrace(IniLabelOnEntry,StartTimeInput,1.000,StoreString1)

	If Res.CommandSucceeded Then
		SetOptions = 1
		Exit Function
    End If

	'Setting
	For i = 1 To CInt(NumberOfOptions)
		Set res = EA.Debug.SendIRCommand(Navigationkey,IniLabelHighlighted,StartTime,EndTime,StoreString,1)
		If Not res.CommandSucceeded Then
		'	If FailStep("UserLib:Test failed / not getting expected log") Then Exit Sub
		Else
			Set Res = IEX.LogComment("UserLib: Setting entry point to ",True,False,False,"10","blue")
		'	Set res = IEX.LogComment (Temp,True ,False ,True,"20","Green")
			SetOptions = 2
			Exit For
		End If
	Next

 	If i>CInt(NumberOfOptions) Then
		If FailStep("UserLib:Test failed not able to set the item as item not present") Then Exit Function
		SetOptions = 0
 	End If

End Function


Sub MoveToTopOfPlanner(plannerSize,CurrentHighlightedEventLog)
Set Res = EA.Debug.Values("SCROLL_UP_ON_PLANNER",scrollUpPlanner)
	CurrentHighlightedEventLog1 = CurrentHighlightedEventLog
		'Navigate to top end of the planner list
		If plannerSize > 1 Then
		'planner size  <= 1 implies highlight already on top
			For i=1 To plannerSize -1
				serviceNumBefore=ServiceNumberFromPlannerItem(CurrentHighlightedEventLog1)
				eventNameBefore=EventNameFromPlannerItem(CurrentHighlightedEventLog1)
				Set Res = EA.Debug.SendIRCommand(scrollUpPlanner,"GENERIC_PLANNER_EVENTS",StartTimeInput,EndTimeInput,CurrentHighlightedEventLog1)
				If Not res.CommandSucceeded Then
					Set Res=IEX.LogComment("Highlight is already on top of list",True,False,False,"10","Orange")
					Exit Sub
				End If
				serviceNumAfter=ServiceNumberFromPlannerItem(CurrentHighlightedEventLog1)
				eventNameAfter=EventNameFromPlannerItem(CurrentHighlightedEventLog1)
				If CInt(serviceNumBefore)=CInt(serviceNumAfter) And Not CBool(StrComp(eventNameBefore,eventNameAfter,1)) Then
					Exit For
				End If
			Next
		End If

End Sub
Function GetServiceNameFromGuide(LogString)
	ServiceName = Split(Trim(Split(LogString,"-")(4)),"  ")(0)
	GetServiceNameFromGuide = ServiceName
End Function
Function GetServiceNameFromList(LogString)
	ServiceName = Split(Trim(Split(LogString,"Service selected - ")(1)),"-")(0)
	GetServiceNameFromList = ServiceName
End Function
Function EmptyPlanner
'Check if PVR is supported
	SupportPVR = False
	Set Res = EA.Debug.Values("SUPPORT_PVR",SupportPVR)

	EmptyPlanner = True
	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move to absolute screen") Then Exit Function
		EmptyPlanner = False
	End If

	If (StrComp(SupportPVR,"True",1)) = 0 Then
	
		Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
		StartTimeInput=Res.ResponseString


		Set Res = EA.Debug.NavigateTo("PLANNER_SERIES")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to move to Planner series screen") Then Exit Function
			EmptyPlanner = False
		End If

		If (EmptySeriesLink(StartTimeInput) = False) then
			set Res = IEX.LogComment("Failed to empty the series planner",True,FAlse,false,"12","RED")
			EmptyPlanner = False
		End If

		Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to move to absolute screen") Then Exit Function
			EmptyPlanner = False
		End If
	
		Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
		StartTimeInput=Res.ResponseString

		Set Res = EA.Debug.NavigateTo("PLANNER_RECORDED")
		If Not Res.CommandSucceeded Then
			If FailStep("Navigation to Planner Recorded Screen Failed") Then Exit Function
			EmptyPlanner = False
		Else
			If (EmptyPVRList(True,StartTimeInput) = False) then
				set Res = IEX.LogComment("Failed to empty the recorded planner",True,FAlse,false,"12","RED")
				EmptyPlanner = False
			End If
		End If

		Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to move to absolute screen") Then Exit Function
			EmptyPlanner = False
		End If
	Else
		Set Res = IEX.LogComment("Skipping RECORD and BOOK screens as PVR is not supported",True,False,False,"10","BLUE")
	End If
	
	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput=Res.ResponseString

	Set Res = EA.Debug.NavigateTo("PLANNER_BOOKED")
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Planner Booked Screen Failed") Then Exit Function
		EmptyPlanner = False
	Else
		If (EmptyPVRList(False,StartTimeInput) = False) then
			set Res = IEX.LogComment("Failed to empty the booked planner",True,FAlse,false,"12","RED")
			EmptyPlanner = False
		End If
	End If

	Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move to absolute screen") Then Exit Function
		EmptyPlanner = False
	End If
	
	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput=Res.ResponseString

	Set Res = EA.Debug.NavigateTo("PLANNER_BOOKED_REMINDER")
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Planner Booked Screen Failed") Then Exit Function
		EmptyPlanner = False
	Else
		If (EmptyPVRList(False,StartTimeInput) = False) then
			set Res = IEX.LogComment("Failed to empty the booked planner",True,FAlse,false,"12","RED")
			EmptyPlanner = False
		End If
	End If

	Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move to absolute screen") Then Exit Function
		EmptyPlanner = False
	End If
End Function

Function EventNameFromSynopsisScreen(StoreString)
	set Res = iex.logcomment("On Entry log: "&StoreString,True,False,False,"10","BLUE")
 'Extract the event name
	 EventInfo=Trim(Split(StoreString,"Event Name :")(1))
	 set Res = iex.logcomment("After First Split: "&EventInfo,True,False,False,"10","BLUE")
	 EventName=Trim(Split(EventInfo,",")(0))
 EventNameFromSynopsisScreen = EventName
 set Res = iex.logcomment("On Exit log: "&EventNameFromSynopsisScreen,True,False,False,"10","BLUE")
End Function

Function setEGTandSGTtoMinimum
	Set Res = EA.Debug.Values("NUM_OF_STEPS_SGT",NumOfStepsInSGT)
	Set Res = EA.Debug.Values("NUM_OF_STEPS_EGT",NumOfStepsInEGT)
	Set Res = EA.Debug.Values("KEY_SAVE_CHANGES",saveKey)
	
	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	PVRSetupEntryTime=Res.ResponseString

	Set Res = EA.Debug.NavigateTo("PVR_SETUP")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move to PVR Setup screens") Then Exit Function
		pass = False
	End If

	'Set StartGuard Time

	Set Res = EA.Debug.NavigateTo("START_GUARD_TIME")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move Start record extension option") Then Exit Function
		pass = False
	End If

	status=SetMenuOptions("MIN_SGT_HIGHLIGHTED","MIN_SGT_ON_ENTRY",NumOfStepsInSGT,PVRSetupEntryTime)

	If status=2 Then
		Set Res = EA.Debug.SendIRCommand(saveKey,"MIN_SGT_ON_EXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to set Start Guard Time to minimum") Then Exit Function
			pass=False
		End If
	End If

	'Set End Guard Time
	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	PVRSetupEntryTime=Res.ResponseString

	Set Res = EA.Debug.SendIRCommand("SELECT","PVR_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
	If Not Res.CommandSucceeded Then
		If FailStep("Cannot enter into PVR Setup") Then Exit Function
	End If

	Set Res = EA.Debug.NavigateTo("END_GUARD_TIME")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move End record extension option") Then Exit Function
		pass = False
	End If

	status=SetMenuOptions("MIN_EGT_HIGHLIGHTED","MIN_EGT_ON_ENTRY",NumOfStepsInEGT,PVRSetupEntryTime)

	If status=2 Then
		Set Res = EA.Debug.SendIRCommand(saveKey,"MIN_EGT_ON_EXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to set End Guard Time to minimum") Then Exit Function
			pass=False
		End If
	End If

	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN")
 	If Not Res.CommandSucceeded Then
		If FailStep("Failed to goto Absolute Screen") Then Exit Function
		pass = False
	End If
End Function

Function markunmarkfunction(ToBeMarked,NumOfChannels,highlightedLog,marklog)

Set Res = EA.DEBUG.Values("MARK_UNMARK_KEY",markUnmark)
Set Res = EA.DEBUG.Values("SCROLL_ON_LISTS",scrollKey)

Log_to_check = highlightedLog
Dim flag
flag=False
	

For i=1 To CInt(NumOfChannels)

Set Res = EA.DEBUG.SendIRCommand(scrollkey,Log_to_check,StartTimeInput,EndTimeInput,StoreString,10.00000)

If  Not Res.CommandSucceeded Then
Set Res = EA.DEBUG.SendIRCommand(markUnmark,marklog,StartTimeInput,EndTimeInput,StoreString,10.00000)
If Not Res.CommandSucceeded Then
	If FailStep("Failed to select channel") Then Exit Function
			Else
				flag=True
End If
		else
flag=True

End If
Set res = IEX.Wait(2)

	Next
	
Set Res = IEX.Wait(2)

  markunmarkfunction=flag

End Function

Sub setParentalRating(setrating)
	Dim flag1
	flag1 = True
	Set res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput=res.ResponseString
	  Set Res = EA.Debug.Values("PARENTAL_DEFAULT_RATING",defaultRating)
       Set Res = EA.Debug.Values("PARENTAL_DEFAULT_MIN",minimumRating)
    Set Res = EA.Debug.Values("KEY_SAVE_CHANGES",saveKey)
	If StrComp(setrating,defaultRating) = 0 Then
	Navigation_to_set_rating="PARENTAL_RATING_1_TO_DEFAULT"
	Set Res = EA.Debug.Values("PARENTAL_RATING_DEFAULT_ON_ENTRY",ratingonentry)

	Else
	Navigation_to_set_rating="PARENTAL_RATING_1_TO_MIN"
	Set Res = EA.Debug.Values("PARENTAL_RATING_MIN_ON_ENTRY",ratingonentry)
	End If

	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN")
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Absolute Screen Failed") Then Exit Sub
	End If

	Set res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput1=res.ResponseString

	Set Res = EA.Debug.NavigateTo("SET_RATING")
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Set Rating failed") Then Exit Sub
		pass = False
	End If

	Set Res = EA.Debug.FindTrace(ratingonentry,StartTimeInput1)
	If  Res.CommandSucceeded Then
		flag1 = False
	End If

	If flag1 = False Then


		Set Res= EA.Debug.SendIRCommand("BACK_UP")
		If Not Res.CommandSucceeded Then
						If FailStep("Not able to go back to Parental control screen") Then Exit Sub
						pass = False
					End If

				Else

		Set Res = EA.Debug.NavigateTo(Navigation_to_set_rating)
		If Not Res.CommandSucceeded Then
			If FailStep("Navigation to lowest Rating failed") Then Exit Sub
			pass = False
		End If

		set Res = EA.Debug.SendIRCommand("BACK_UP")
		Set Res= EA.Debug.SendIRCommand(saveKey,setrating,startTime)
		If Not Res.CommandSucceeded Then
			Set Res = EA.Debug.FindTrace(setrating,startTime)
			If Res.CommandSucceeded Then
				Set Res= EA.Debug.SendIRCommand(saveKey,setrating)
					If Not Res.CommandSucceeded Then
						If FailStep("Proper Rating  was not set") Then Exit Sub
						pass = False
					End If
			End If
		End If

End If


	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN") 
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Absolute Screen Failed") Then Exit Sub
	End If
	
End Sub
	

Function setEGTandSGTtoDefault
	Set Res = EA.Debug.Values("NUM_OF_STEPS_SGT",NumOfStepsInSGT)
	Set Res = EA.Debug.Values("NUM_OF_STEPS_EGT",NumOfStepsInEGT)
	Set Res = EA.Debug.Values("KEY_SAVE_CHANGES",saveKey)

	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	PVRSetupEntryTime=Res.ResponseString

	Set Res = EA.Debug.NavigateTo("PVR_SETUP")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move to PVR Setup screens") Then Exit Function
		pass = False
	End If

	'Set StartGuard Time

	Set Res = EA.Debug.NavigateTo("START_GUARD_TIME")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move Start record extension option") Then Exit Function
		pass = False
	End If

	status=SetMenuOptions("DEFAULT_SGT_HIGHLIGHTED","DEFAULT_SGT_ON_ENTRY",NumOfStepsInSGT,PVRSetupEntryTime)

	If status=2 Then
		Set Res = EA.Debug.SendIRCommand(saveKey,"DEFAULT_SGT_ON_EXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to set Start Guard Time to default") Then Exit Function
			pass=False
		End If
	End If

	'Set End Guard Time
	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	PVRSetupEntryTime=Res.ResponseString

	Set Res = EA.Debug.SendIRCommand("SELECT","PVR_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
	If Not Res.CommandSucceeded Then
		If FailStep("Cannot enter into PVR Setup") Then Exit Function
	End If

	Set Res = EA.Debug.NavigateTo("END_GUARD_TIME")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move End record extension option") Then Exit Function
		pass = False
	End If

	status=SetMenuOptions("DEFAULT_EGT_HIGHLIGHTED","DEFAULT_EGT_ON_ENTRY",NumOfStepsInEGT,PVRSetupEntryTime)

	If status=2 Then
		Set Res = EA.Debug.SendIRCommand(saveKey,"DEFAULT_EGT_ON_EXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to set End Guard Time to default") Then Exit Function
			pass=False
		End If
	End If

	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN")
 	If Not Res.CommandSucceeded Then
		If FailStep("Failed to goto Absolute Screen") Then Exit Function
		pass = False
	End If
End Function

'LogString should be of the format [IEX]-CAFE-Audio Language Selected

Function SubtitleLanguageLangBanner(LogString)

            MyArray = Split(LogString, "-", -1)
			log1=Trim(MyArray(3))
			language1= Split(log1,",", -1)
			language=Trim(language1(0))
			SubtitleLanguageLangBanner=language

End Function

'LogString should be of the format [IEX]-CAFE-Audio Language Selected
Function AudioLanguageLangBanner(LogString)

			MyArray = Split(LogString, "-", -1)
			log1=Trim(MyArray(3))
			language1= Split(log1,",", -1)
			language=Trim(language1(0))
			AudioLanguageLangBanner=language

End Function

'LogString is of the form [IEX]-CAFE-Tuned to Channel - 106
Function ServiceNumFromTunedLog(LogString)
	If LogString=Empty Or LogString="" Then
		Exit Function
	End If

	ServiceNumFromTunedLog=Trim(Split(LogString,"-")(3))
End Function

' Function SubtitleLanguageLangBanner(LogString)

' SubtitleLanguageLangBanner=Trim(Split(LogString,"-")(3))

' End Function

' To fetch the event time from the PF banner
Function EventTimeFromPFBanner(LogString)
SplitString=Split(LogString," - ")
EvTime = split(SplitString(2),"-[")
  If UBound(SplitString)<2 Then
  Set Res=IEX.LogComment("Failed to get event time ",True,False,False,"10","Red")
  If FailStep("Log that was passed is"& LogString) Then Exit Function
End If
EventTimeFromPFBanner=Trim(EvTime(0))
End Function
'LogString in the format [IEX]-CAFE-[IEX]-CAFE- Reminder Notification Popup- Service: 101, Event: 101_55629_Event_1016
Function ServiceNumberReminderPopUp(LogString)

	If LogString=Empty Or LogString="" Then
		If FailStep("Failed because the passed Log was empty or null") Then Exit Function
	End If

	SplitString=Trim(Split(LogString, "Service:")(1))
	ServiceNumberReminderPopUp=Trim(Split(SplitString,",")(0))
End Function

'LogString in the format [IEX]-CAFE-[IEX]-CAFE- Reminder Notification Popup- Service: 101, Event: 101_55629_Event_1016
Function EventNameReminderPopUp(LogString)

	If LogString=Empty Or LogString="" Then
		If FailStep("Failed because the passed Log was empty or null") Then Exit Function
	End If

	SplitString=Trim(Split(LogString, "Event:")(1))
	EventNameReminderPopUp=Trim(Split(SplitString,",")(0))
End Function

'LOG used -[IEX]-CAFE-Channel Block - on entry- Total services blocked : <num>
Function NumOfServicesSelected(LogString)
                MyArray = Split(LogString, "-", -1)
                NumOfChannels=MyArray(4)
                MyArray1 = Split(NumOfChannels, ":", -1)
                NumOfChannelsFound=Trim(MyArray1(1))
                NumOfServicesSelected =NumOfChannelsFound
End Function

Function ServiceNumFavHighlight(LogString)
	Temp=Trim(Split(LogString,"- Service")(1))
	ServiceNumFavHighlight=Trim(Split(Temp," ")(0))
End Function

'to delete all the series link recordings by going to series planner (both locked and un-locked)
'SeriesPlannerEnterTime : Timestamp when you enter the Series Planner(State: 2060)
Function EmptySeriesLink(SeriesPlannerEnterTime)

    EmptySeriesLink = True
    Set Res = EA.Debug.FindTrace("SERIES_PLANNER_EMPTY",SeriesPlannerEnterTime,10.00000,StoreString)
    If Res.CommandSucceeded Then
        Exit Function
    End If

    Set Res = EA.Debug.FindTrace("SERIES_PLANNER_SIZE_GENERIC",SeriesPlannerEnterTime,10.00000,StoreString)
    If Res.CommandSucceeded Then
        plannerSize=NumItemsInPlanner(StoreString)
    End If

    If plannerSize=0 Or IsEmpty(plannerSize) Or IsNull(plannerSize) Then
        If FailStep("Failed to get number of series in planner") Then Exit Function
        EmptySeriesLink = False
        Exit Function
    End If

    LockFlag = True
    count = 1
    For i=1 To plannerSize
        Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
        StartTimeInput=Res.ResponseString

        Set Res = EA.Debug.NavigateTo("DELETE_SERIES_LINK_EVENTS_PLANNER")
        If Not Res.CommandSucceeded Then
            Set Res = EA.Debug.FindTrace("SERIES_LOCKED_POPUP",StartTimeInput,10.00000,StoreString)
            If Res.CommandSucceeded Then
                Set Res=EA.Debug.NavigateTo("PIN_ENTER")
                If Not Res.CommandSucceeded Then
                    If FailStep("Failed to enter pin after getting the PIN popup") Then Exit Function
                    EmptySeriesLink = False
                End If
            Else
                Set Res = EA.Debug.FindTrace("SERIES_UNLOCK",StartTimeInput,10.00000,StoreString)
                If Res.CommandSucceeded Then
                    Set Res=EA.Debug.NavigateTo("PIN_ENTER")
                    If Not Res.CommandSucceeded Then
                        If FailStep("Failed to enter pin after getting the PIN popup") Then Exit Function
                        EmptySeriesLink = False
                    End If
                Else
                    LockFlag = False
                End If
            End If

            If LockFlag = False Then
                If FailStep("Failed to delete the series events from the planner") Then Exit Function
                EmptySeriesLink = False
            End If

        Else
            Set Res = IEX.Logcomment("Deleted the Series Events",True,False,False,"12","BLUE")
            Set Res = EA.Debug.FindTrace("SERIES_PLANNER_EMPTY",StartTimeInput,10.00000,StoreString)
            If Res.CommandSucceeded Then
                Exit Function
            Else
                count = count + 1
            End If
        End If

        If count > plannerSize Then
            Set Res = IEX.logcomment("Counter Exceeds Maximum planner size, so exiting the Function",True,False,False,"12","RED")
            Exit Function
        End If
    Next
End Function

Function ServiceNumGuide(LogString)
  	Temp=Trim(Split(LogString,"Service Number -")(1))
 	ServiceNumGuide=Trim(Split(Temp," ")(0))
End Function

Function ParentalRatingFromPFbanner(Store)

  Set Res = IEX.LogComment("Entering Userlib: ParentalRatingFromPFbanner " ,True,False,False,"12","ORANGE")
  TempArr = Split(Store," Parental Rating :")(1)
  TempArr1  = Split(TempArr,"-[")
  ParentalRatingFromPFbanner = TempArr1(0)
  Set Res = IEX.LogComment("Exiting Userlib: ParentalRatingFromPFbanner : " &Rating ,True,False,False,"12","ORANGE")
  
End Function


'*****************************************************************************************************************************
' Function: setParentalRatingTo
' Author: Bharath Pai
' Description: sets the parental rating to the required option based on the passed OnSelectedLog
' Arguments: EntryTime,Rating
' Returns: Nil
' Prereq: The function must be called after navigating to the Set Parental Rating screen
'*****************************************************************************************************************************
Function setParentalRatingTo(EnterTime,Rating)
	setParentalRatingTo = True
	Set Res = IEX.LogComment("Entering Userlib Function : setParentalRatingTo , Args - " & EntryTime & "," & Rating,True,False,False,"12","ORANGE")

	Set Res = EA.Debug.Values("NO_OF_PARENTAL_RATING",numDiffRating)
	Set Res = EA.Debug.Values("KEY_SAVE_CHANGES",SaveKey)
	Set Res = EA.Debug.Values("SCROLL_ON_PARENTAL_RATING_SCREEN",ScrollDirection)
	Set Res = EA.Debug.Values("BACK_KEY",Back_key)

	Set Res = EA.Debug.FindTrace("PARENTAL_RATING_"+Rating+"_ON_ENTRY",EnterTime,10.0000,StoreString)
	If Res.CommandSucceeded Then
		Set Res = EA.Debug.SendIRCommand(Back_key)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to go to previous screen") Then Exit Function
			setParentalRatingTo = False
		End If
	Else
'Scroll to the required Parental Rating
		status = HighlightMenuOption(ScrollDirection,numDiffRating,"PARENTAL_RATING_"+Rating+"_ON_SELECT",False)
		If status = True Then
'Press the save key to save changes
			Set Res = EA.Debug.NavigateTo("SAVE_PARENTAL_RATING_SETTINGS")
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to apply changes in the settings") Then Exit Function
				setParentalRatingTo = False
			End If
		Else
			If FailStep("Failed to Highlight option PARENTAL_RATING_"&Rating&"_ON_SELECT") Then Exit Function
			setParentalRatingTo = False
		End If
	End If
	Set Res = IEX.LogComment("Exiting Userlib: setParentalRatingTo",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: HighlightMenuOption
' Author: Bharath Pai
' Description: Highlights the option by first checking whether the options are having horizontal and vertical scroll
' Arguments: ScrollDirection,NoOfScrolls,OnSelectedLog,OnlyNavigation
'		OnlyNavigation = True for popup handling
'		OnlyNavigation = Flase if Select needled while navigating(eg: navigating parental rating)
' Returns: Nil
' Prereq: The function must be called after navigating to the option
'*****************************************************************************************************************************
Function HighlightMenuOption(ScrollDirection,NoOfScrolls,OnSelectedLog,OnlyNavigation)

	Set Res = IEX.LogComment("Entering Userlib Function : HighlightMenuOption , Args - " & ScrollDirection & "," & NoOfScrolls & "," & OnSelectedLog,True,False,False,"12","ORANGE")
	HighlightMenuOption = False
'Find out the opposite scroll direction
	Select Case ScrollDirection
		Case "SELECT_UP"
			OppScrollDirection = "SELECT_DOWN"
		Case "SELECT_DOWN"
			OppScrollDirection = "SELECT_UP"
		Case "SELECT_RIGHT"
			OppScrollDirection = "SELECT_LEFT"
		Case "SELECT_LEFT"
			OppScrollDirection = "SELECT_RIGHT"
	End Select
	
'Scroll one single direction until the required option is highlighted.
	For Index = 1 To CInt(NoOfScrolls) - 1
		Set Res = EA.Debug.SendIRCommand(ScrollDirection,,StartTimeInput,EndTimeInput,5.00000)
		If OnlyNavigation=False Then
			Set Res = EA.Debug.SendIRCommand("SELECT")
		End If
		Set Res = EA.Debug.FindTrace(OnSelectedLog,StartTimeInput,10.0000,StoreString)
		If Res.CommandSucceeded Then
'Option is found
			OptionFound = True
			Exit For
		End If
		
'Option Not Found
		OptionFound = False
	Next
	
'Scroll the opposite direction if the option is not found
	If OptionFound = False Then
		For Index = 1 To CInt(NoOfScrolls) - 1
			Set Res = EA.Debug.SendIRCommand(OppScrollDirection,,StartTimeInput,EndTimeInput,5.00000)
			If OnlyNavigation=False Then
				Set Res = EA.Debug.SendIRCommand("SELECT")
			End If
			Set Res = EA.Debug.FindTrace(OnSelectedLog,StartTimeInput,10.0000,StoreString)
			If Res.CommandSucceeded Then
'Option is found
				OptionFound = True
				Exit For
			End If
		Next
	End If
	
'Option not found even after the scrolling in both directions
	If OptionFound = False Then
		Set Res = IEX.LogComment("Option not found!!" & OnSelectedLog,True,False,False,"12","RED")
	Else
		HighlightMenuOption = True
	End If
	
	Set Res = IEX.LogComment("Exiting Userlib: HighlightMenuOption",True,False,False,"12","ORANGE")

End Function

'Check for SI on GUIDE
'It returns "True" on SI found
'Tune to the channel you want to check SI for, before calling this
Function CheckSIOnGuide()
	SIFound=False
	For i=1 To 5
		Set res=IEX.SendToIEX("GET_DATE_AND_TIME")
		StartTimeInput1=res.ResponseString

		Set Res=EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to go To full screen") Then Exit Function
		End If

		Set Res = EA.Debug.NavigateTo("GUIDE_FROM_FULLSCREEN")
		If Not Res.CommandSucceeded Then
			If FailStep("Guide from Full Screen not launched") Then Exit Function
		End If

		Set Res=EA.Debug.FindTrace("EVENT_HIGHLIGHTED_ON_LIST",StartTimeInput1,30.00000,StoreString1)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to get guide event highlighted log") Then Exit Function
			pass=False
		Else
			If InStr(StoreString1,"No Information Available") Then
				If i<5 Then
					IEX.Wait(120)
				End If
			Else			
				SIFound=True
				Exit For
			End If
		End If
	Next
	CheckSIOnGuide=SIFound
End Function

Function FetchPVRBannerTimeFromPlanner(LogString)	
	Temp=Trim(Split(LogString,"Banner Time -")(1))
	FetchPVRBannerTimeFromPlanner=Trim(Split(Temp,"-")(0))
End Function

'[IEX]-CAFE-PVR setup - on entry: Review buffer depth 60 minutes
Function FetchRBOnEntryLog(LogString)	
	Temp=Trim(Split(LogString,"Review buffer depth")(1))

	'If (StrComp(Temp,"Disabled",vbTextCompare) = 0) Then
	If (InStr(1,"Disabled",Temp) = 0) Then
		FetchRBOnEntryLog = Trim(Split(Temp,"-[")(0))
	Else
		FetchRBOnEntryLog=Trim(Split(Temp,"minutes")(0))
	End If

End Function

'[IEX]-CAFE-PVR setup - 45 minutes is highlighted
 '[IEX]-CAFE-PVR setup - Highlighted : Review buffer depth Disabled-[15:.
Function FetchRBDepthHighlight(LogString)	
	Temp=Trim(Split(LogString,"Review buffer depth")(1))

	'If (StrComp(Temp,"Disabled",vbTextCompare) = 0) Then
	If (InStr(1,"Disabled",Temp) = 0) Then
		FetchRBDepthHighlight = Trim(Split(Temp,"-[")(0))
	Else
		FetchRBDepthHighlight=Trim(Split(Temp,"minutes")(0))
	End If

End Function

'[IEX]-CAFE-PVR setup - on exit: Review buffer depth 0 minutes
Function FetchRBDepthOnExit(LogString)	
	Temp=Trim(Split(LogString,"Review buffer depth")(1))
	'If (StrComp(Temp,"Disabled",vbTextCompare) = 0) Then
	If (InStr(1,"Disabled",Temp) = 0) Then
		FetchRBDepthOnExit = Trim(Split(Temp,"-[")(0))
	Else
		FetchRBDepthOnExit=Trim(Split(Temp,"minutes")(0))
	End If
End Function

'[IEX]-CAFE-PVR setup - on entry: Review buffer depth 60 minutes
Function FetchDiskModeOnEntryValue(LogString)	
	Temp=Trim(Split(LogString,"Disk space mode")(1))
	FetchDiskModeOnEntryValue=Trim(Split(Temp,"-[")(0))
End Function

Function FetchDiskModeHighlightValue(LogString)	
	Temp=Trim(Split(LogString,"Disk space mode")(1))
	FetchDiskModeHighlightValue=Trim(Split(Temp,"-[")(0))
End Function

Function FetchDiskModeOnExitValue(LogString)	
	Temp=Trim(Split(LogString,"Disk space mode")(1))
	FetchDiskModeOnExitValue=Trim(Split(Temp,"-[")(0))
End Function

Function SetVolumeLevelToMid

Set Res = EA.DEBUG.Values("VOL_UP_KEY",volumeplus)

Set Res = EA.DEBUG.Values("VOL_DOWN_KEY",volumeminus)

Set Res = EA.DEBUG.Values("NUM_OF_SCROLL_ON_VOL_BAR ",scrollonvolbar)

scrollonvolmid=(CInt(scrollonvolbar)/2)

' Set Volume to Max
Set Res = EA.DEBUG.SendIRCommand(volumeplus,,StartTimeInput,EndTimeInput,0.00000)

Set Res = EA.DEBUG.FindTrace("MAX_VOL_PLUS",StartTimeInput,0.00000,StoreString)

  If Not Res.CommandSucceeded Then
        For i=1 To scrollonvolbar
        Set Res = EA.DEBUG.SendIRCommand(volumeplus,"MAX_VOL_PLUS",StartTimeInput,1.00000,StoreString)
	         	If Res.CommandSucceeded Then
		       Set Res = IEX.LogComment("Reason : Max volume reached. "& Reason,True,,,"12","blue")
		       Exit For
		      End If
       Next
  Else
        Set Res = IEX.LogComment("Reason : Max volume reached. "& Reason,True,,,"12","blue")
End If

   ' Set Volume to Mid 
	Set res=IEX.SendToIex("GET_DATE_AND_TIME")
    StartTimeInput=res.ResponseString

    Set Res = EA.DEBUG.SendIRCommand(volumeminus)

Set Res = EA.DEBUG.FindTrace("VOL_MINUS_50PERCENT",StartTimeInput,0.00000,StoreString)

  If Not Res.CommandSucceeded Then
        For i=1 To scrollonvolmid
        Set Res = EA.DEBUG.SendIRCommand(volumeminus,"VOL_MINUS_50PERCENT",StartTimeInput,1.00000,StoreString)
	         	If Res.CommandSucceeded Then
		       Set Res = IEX.LogComment("Reason : 50% volume reached. "& Reason,True,,,"12","blue")
		       Exit For
		      End If
       Next
  Else
         Set Res = IEX.LogComment("Reason : 50% volume reached. "& Reason,True,,,"12","blue")

End If
End Function

Function EventDateFromSynopsisScreen(StoreString)
 'Extract the event date

     EventInfo=Trim(Split(StoreString,"Date :")(1))
	 EventDate=Trim(Split(EventInfo,",")(O))
     EventDateFromSynopsisScreen = EventDate
End Function


Function EventTimeFromSynopsisScreen(StoreString)
 'Extract the event date

     EventInfo=Trim(Split(StoreString,"Time :")(1))
	 EventTime=Trim(Split(EventInfo,",")(O))
     EventTimeFromSynopsisScreen = EventTime
End Function

Function ExtractEventStart(StoreString)
	String1 =Split(StoreString,"-")
	String2 = Split(String1(2)," ")
	ExtractEventStart = Trim(String2(5))
End Function
Function ExtractEventEnd(StoreString)
	String1 =Split(StoreString,"-")
	String2 = Split(String1(3)," ")
	ExtractEventEnd = Trim(String2(0))
End Function
Function CheckEventPos(StartTime,EndTime,StartTimeEvent2)
	StartTimeDiff = DateDiff("s", StartTime, StartTimeEvent2)
	Set Res = IEX.LogComment("StartTimeDiff:"&StartTimeDiff,True,False,False,"10","BLUE")
	EndTimeDiff = DateDiff("s", StartTimeEvent2, EndTime)
	Set Res = IEX.LogComment("EndTimeDiff:"&EndTimeDiff,True,False,False,"10","BLUE")
	If StartTimeDiff >0 And EndTimeDiff > 0 Then
			CheckEventPos = 0
	Else
			CheckEventPos = 1
	End If
	Set Res = IEX.LogComment("CheckEventPos:"&CheckEventPos,True,False,False,"10","BLUE")
End Function
Function ExtractCurrentTime(StoreString)
	Set Res = IEX.LogComment("StoreString:"&StoreString,True,False,False,"10","BLUE")
	String2 = Split(StoreString,"-[")
	Set Res = IEX.LogComment("String2:"&String2(1),True,False,False,"10","BLUE")
	String3 = Split(String2(1), ",")
	ExtractCurrentTime = Trim(String3(0))
	Set Res = IEX.LogComment("ExtractCurrentTime:"&ExtractCurrentTime,True,False,False,"10","BLUE")
End Function
Function ExtractCurrentTimeFromReminderPopUp(StoreString)
	Set Res = IEX.LogComment("StoreString:"&StoreString,True,False,False,"10","BLUE")
	String2 = Split(StoreString,"-[")
	Set Res = IEX.LogComment("String2:"&String2(2),True,False,False,"10","BLUE")
	String3 = Split(String2(2), ",")
	ExtractCurrentTimeFromReminderPopUp = Trim(String3(0))
End Function
Function GetRecStatusFromRecPlanner(StoreString)
	String1 = Split(StoreString,"Status:")
	String2 = Split(String1(1),",")
	GetRecStatusFromRecPlanner = Trim(String2(0))
End Function


'********************************************************************************************
' Function : SearchAlignedEventOnGuide
' Author : Francis L
' Description : Searches for an event in the currently tuned service which matches the reference event.
' 			Matching is done by the criteria specified in args.
' Arguments :
'		Input -
'			RefStartTime: Start time of the reference event
'			RefEndTime: End time of the reference event
'			ScrollLimit: Max scrolls to find the matching event
'		Output -
'			RetEventStoreString: Returns the log containing details of the matching event
' Return value :
'		(bool) True: If matching event is found
'		(bool) False: If matching event is not found
' NOTE on usage :
' Matching criterion is derived from the values of RefStartTime and RefEndTime
' If either of them is zero then it is not used for matching
'
'********************************************************************************************

Function SearchAlignedEventOnGuide(RefStartTime,RefEndTime,ScrollLimit,RetEventStoreString)

	Set Res = IEX.LogComment("Userlib : SearchAlignedEventOnGuide Entry",True,False,False,"10","BLUE")
	Set Res = IEX.LogComment("Userlib : RefStartTime-"&RefStartTime&"RefEndTime-"&RefEndTime&" ScrollLimit-"&ScrollLimit,True,False,False,"10","BLUE")
	
	Set Res = EA.DEBUG.Values("SCROLL_EVENTS_ON_GUIDE_RIGHT", ScrollOnGuide)
	
	IsAligned = False
	LoopCount = 0
'define the match criterion
	If RefStartTime = 0 Then
		Criterion = "END_ALIGNED"
		Set Res = IEX.LogComment("Userlib : Criterion="&Criterion,True,False,False,"10","BLUE")
	ElseIf  RefEndTime  = 0 Then
		Criterion = "START_ALIGNED"
		Set Res = IEX.LogComment("Userlib : Criterion="&Criterion,True,False,False,"10","BLUE")
	Else
		Criterion = "BOTH_ALIGNED"
		Set Res = IEX.LogComment("Userlib : Criterion="&Criterion,True,False,False,"10","BLUE")
	End If
	Set res=IEX.SendToIex("GET_DATE_AND_TIME")
	TimeStamp=res.ResponseString
	
	Set Res = EA.Debug.NavigateTo("GUIDE")
	If Not Res.CommandSucceeded Then
	   Set Res = IEX.LogComment("Failed to Navigate to Guide",True,False,False,"12","RED") 
	   Exit Function
	Else  
		'Search for the aligned event
		Do While LoopCount < ScrollLimit
			'fetch log for the current highlighted event
			Set Res = EA.Debug.FindTrace("EVENT_TIME_INFO",TimeStamp,0.0,RetEventStoreString)
			If Not Res.CommandSucceeded Then
				Set Res = IEX.LogComment("Couldn't fetch event info from Guide. LoopCount:" & LoopCountTrue,True,False,False,"12","RED") 
				Exit Function
			Else
				StartTimeEvt = ExtractEventStart(RetEventStoreString)
				EndTimeEvt = ExtractEventEnd(RetEventStoreString)
				Select Case Criterion
					Case "START_ALIGNED"
																	If StrComp(StartTimeEvt,RefStartTime) = 0 Then
																	IsAligned = True
																	End If
					Case "END_ALIGNED"
																	If StrComp(EndTimeEvt,RefEndTime) = 0 Then
																	IsAligned = True
																	End If
					Case "BOTH_ALIGNED"
																	If (StrComp(StartTimeEvt,RefStartTime) = 0) And (StrComp(EndTimeEvt,RefEndTime) = 0 ) Then
																	IsAligned = True
																	End If
				End Select

			End If

			If IsAligned Then
				Exit Do
			Else
				Set res=IEX.SendToIex("GET_DATE_AND_TIME")
				TimeStamp=res.ResponseString

				Set Res = EA.Debug.SendIRCommand(ScrollOnGuide)
				If Not Res.CommandSucceeded Then
					Set Res = IEX.LogComment("Couldn't scroll to next event on guide. LoopCount:" & LoopCount,True,False,False,"12","RED")
				End If
			End If
			
			LoopCount = LoopCount + 1
		Loop
	End If 'Navigate to Guide
	
	If IsAligned <> True Then
		Set Res = IEX.LogComment("Couldn't find a matched event from Guide. LoopCount:" & LoopCount,True,False,False,"12","RED")
	End If

	SearchAlignedEventOnGuide = IsAligned
	
	Set Res = IEX.LogComment("Userlib : SearchAlignedEventOnGuide Exit. Return = "& IsAligned,True,False,False,"10","BLUE")
End Function
'[IEX]-CAFE-LTC highlight - Service number : 115 , Service name : CI-SD-CLR1, Event name : 115_55643_Event_372-[14:10:1, 23/3/2011]
Function GetEventAndChannelNumberFromLTC(StoreString1,returnChannelNumber)
				StoreString1 = LCase(StoreString1)
                 FetchEventInfo = Split(StoreString1,"event name :")
                 EventName = Split(Trim(FetchEventInfo(1)),"-[")
                 EventName1 = EventName(0)

                 ChannelNumInfo = Split(StoreString1,"service number :")
                 ChannelNum = Split(Trim(ChannelNumInfo(1)),",")
                 ChannelNum1 = Trim(ChannelNum(0))

                 GetEventAndChannelNumberFromLTC = EventName1
                 returnChannelNumber = ChannelNum1

End Function

Function GetChannelNumFromRecordNotificationLog(StoreString)
				StoreString1 = LCase(StoreString)
                 FetchInfo = Split(StoreString1,"channel:")
                 FetchChNum = Split(Trim(FetchInfo(1)),"-[")
                 ChNum = FetchChNum(0)

                 GetChannelNumFromRecordNotificationLog = ChNum
End Function

Function HighlightEventInPlannerReturnLog(SearchEventName,ChNumber,BookedEnterTime,returnLog)
	pass = True

     Set Res = IEX.LogComment("Entering Userlib: HighlightEventInPlanner : Args -  "&SearchEventName&" , "&ChNumber&" , "&BookedEnterTime ,True,False,False,"12","ORANGE")

	Set Res = EA.DEBUG.Values("SCROLL_DOWN_ON_PLANNER",scrollDownPlanner)
	Set Res = EA.DEBUG.Values("SCROLL_UP_ON_PLANNER",scrollUpPlanner)

	Set Res = EA.Debug.FindTrace("PLANNER_RECORDED_EMPTY",BookedEnterTime,5.00000,StoreString)
	If Res.CommandSucceeded Then
		Set Res=IEX.LogComment("Planner list is emtpy cannot Scroll to specified event" & SearchEventName,True,False,False,"10","Orange")
		HighlightEventInPlannerReturnLog = False
		Exit Function
	End If

	Set Res = EA.Debug.FindTrace("PVR_PLANNER",BookedEnterTime,5.00000,StoreString)
	If Not Res.CommandSucceeded Then
		'If FailStep("Failed to get the planner size") Then Exit Function
		Set Res = IEX.LogComment("Failed to get the planner size",False,False,False,"12","RED")
		pass=False
	End If

	plannerSize=NumItemsInPlanner(StoreString)

	Set Res = EA.Debug.FindTrace("GENERIC_PLANNER_EVENTS",BookedEnterTime,5.00000,StoreString)
	If Not Res.CommandSucceeded Then
		'If FailStep("Failed to verify the cafe stream") Then Exit Function
		Set Res = IEX.LogComment("Failed to verify the cafe stream",False,False,False,"12","RED")
		pass=False
	End If
	
	pass1 = False
	eventPresentFlag=False
	
	If plannerSize = 1 Then
		serviceNumBefore=ServiceNumberFromPlannerItem(StoreString)
		eventNameBefore=EventNameFromPlannerItem(StoreString)
		If CInt(serviceNumBefore)=CInt(ChNumber) And Not CBool(StrComp(eventNameBefore,SearchEventName,1)) Then
			eventPresentFlag=True
			pass1 = True
		End If

		If eventPresentFlag=False Then
		Set Res=IEX.LogComment("highlighted event name is different from expected event name" & SearchEventName,True,False,False,"10","Red")
			HighlightEventInPlannerReturnLog = False
			pass=False
		End If

		If pass = True Then
			HighlightEventInPlannerReturnLog = True
			returnLog = StoreString
		End If
		Exit Function
	End If

	'Now check if the event is booked
	For i=1 To plannerSize-1
		serviceNumBefore=ServiceNumberFromPlannerItem(StoreString)
		eventNameBefore=EventNameFromPlannerItem(StoreString)
		If CInt(serviceNumBefore)=CInt(ChNumber) And Not CBool(StrComp(eventNameBefore,SearchEventName,1)) Then
			eventPresentFlag=True
			pass1 = True
			Exit For
		End If
		Set Res = EA.Debug.SendIRCommand(scrollDownPlanner,"GENERIC_PLANNER_EVENTS",BookedEnterTime,EndTimeInput,StoreString)
	Next

	If (pass1 = False) Then
		For i=1 To plannerSize-1
			serviceNumBefore=ServiceNumberFromPlannerItem(StoreString)
			eventNameBefore=EventNameFromPlannerItem(StoreString)
			If CInt(serviceNumBefore)=CInt(ChNumber) And Not CBool(StrComp(eventNameBefore,SearchEventName,1)) Then
				eventPresentFlag=True
				pass1 = True
				Exit For
			End If
			Set Res = EA.Debug.SendIRCommand(scrollUpPlanner,"GENERIC_PLANNER_EVENTS",BookedEnterTime,EndTimeInput,StoreString)
		Next
	End If

	If eventPresentFlag=False Then
		'If FailStep("Failed to highlight the event name " & SearchEventName) Then Exit Function
		Set Res = IEX.LogComment("Failed to highlight the event name " & SearchEventName,False,False,False,"12","RED")
		HighlightEventInPlannerReturnLog = False
		pass=False
	End If

	If pass = True Then
		HighlightEventInPlannerReturnLog = True
		returnLog = StoreString
	End If

End Function

Function ExtractCurrentTimeFromRecString(StoreString)
	String2 = Split(StoreString,"-[")
	String3 = Split(String2(1), ",")
	ExtractCurrentTimeFromRecString = Trim(String3(0))
End Function






'Format for StoreString :  "[IEX]-CAFE-Banner Highlight: NON - 103_55643_Event_745 - 14:05-14:10"
Function ExtractEventStartfromPF(StoreString)
                String1 =Split(StoreString,"-")
                String2 =Split(String1(4)," ")
                ExtractEventStartfromPF= Trim(String2(1))
End Function

Function ExtractEventEndfromPF(StoreString)
                String1 =Split(StoreString,"-")
                String2 =Split(String1(5)," ")
                ExtractEventEndfromPF= Trim(String2(1))
End Function

Function CheckEventPosStartSame(StartTimeEvent1,EndTimeEvent1,StartTimeEvent2)
	StartTimeDiff = DateDiff("s", StartTimeEvent1, StartTimeEvent2)
	Set Res = IEX.LogComment("StartTimeDiff:"&StartTimeDiff,True,False,False,"10","BLUE")
	EndTimeDiff = DateDiff("s", StartTimeEvent2, EndTimeEvent1)
	Set Res = IEX.LogComment("EndTimeDiff:"&EndTimeDiff,True,False,False,"10","BLUE")
	If StartTimeDiff =0 And EndTimeDiff = 0 Then
			CheckEventPosStartSame = 0
	Else
			CheckEventPosStartSame = 1
	End If
	Set Res = IEX.LogComment("CheckEventPos:"&CheckEventPosStartSame,True,False,False,"10","BLUE")
End Function


'********************************************************************************************
' Function : FetchEventStatus
' Author : Francis L
' Description : Extracts event details from planner highlight log
'	[IEX]-CAFE-[IEX]-CAFE-Planner-Event Highlighted- Service:101, Event: 101_55643_Event_745, Duration:300000, Status:COMP-[19:35:57, 23/3/2011]
' Arguments :
'		Input -
'			HighlightLog: Planner highlight log
'		Output -
'			EventStatus: Returns the event status
' Return value :
'		(bool) True: If matching extraction succeeded
'		(bool) False: If matching extraction failed
'********************************************************************************************

Function FetchEventStatus(HighlightLog, EventStatus)
	flag = False
	if HighlightLog <> Empty Or HighlightLog <> "" Then
		String1 =Split(HighlightLog,"Status:")
		String2 = Trim(String1(1))
		String3 =Split(String2,"-")
		EventStatus = Trim(String3(0))
		flag = True
	Else
		Set Res = IEX.LogComment("ERROR!! Userlib: FetchEventStatus - Input log is empty",True,False,False,"10","RED")
	End If
	
	FetchEventStatus = flag
	
End Function

Function EventStartEndTimeFromPFBanner(StoreString,ByRef EventStartTime,ByRef EventEndTime)
pass = True
If StoreString <> Empty Then
    If InStr(StoreString,"-") > 0 Then
       String1=Split(StoreString,"-")
       If UBound(String1)<6 Then
          Set Res=IEX.LogComment("Failed to get event Start Time ",True,False,False,"10","Red")
          EventStartEndTimeFromPFBanner = False
          If FailStep("Log that was passed is"& LogString) Then Exit Function
       End If
      EventStartTime = Trim(String1(4))
      EventEndTime = Trim(String1(5))
    Else
        Set Res=IEX.LogComment("Failed to get proper log ",True,False,False,"10","Red")
        pass = False
    End If
Else
    Set Res=IEX.LogComment("The StoreString is empty",True,False,False,"10","Red")
     pass = False
End If
EventStartEndTimeFromPFBanner = pass
End Function

'Handle a PIN Entry Screen
'returns True if PIN Submitted successfully
Function HandlePINEntry(pinValue)

	Set Res = IEX.LogComment("PIN value provided: " & pinValue,True,False,False,"10","BLUE")

	'Validate the PIN provided
	If (pinValue =  "") Then
		Set Res = IEX.LogComment("The PIN Entry provided is Empty : " & pinValue,True,False,False,"10","RED")
		HandlePINEntry = False
		Exit Function
	End If

	'If PIN not empty then proceed
	'Send the PIN
	Set Res = EA.Debug.SendIRCommand(pinValue)
	If Not Res.CommandSucceeded Then
		Set Res = IEX.LogComment("PIN Entry Failed",True,False,False,"10","RED")
		HandlePINEntry = False
		Exit Function
	End If
	'Submit
	Set Res = EA.Debug.SendIRCommand("SELECT")
	If Not Res.CommandSucceeded Then
		Set Res = IEX.LogComment("PIN Entry failed to Submit!") 
		HandlePINEntry = False
		Exit Function
	End If

	' Set the return Values
	Set Res = IEX.LogComment("PIN Entered Successfully!",True,False,False,"10","BLUE")
	HandlePINEntry = True
	
End Function

Function GetEventTime ( EventLog , retStartTime, retEndTime )

	'[IEX]-CAFE-[IEX Logger] Event Time : 14:15-14:20 Event Name : 114_55643_Event_171 Parental Rating : 0 Content rating : 0 Current Time : 23/03/2011 14:18 Service Name : CI-SD-SCR2 Service Number : 114-[14:17:49, 23/3/2011] 
	EventTime = Split(Trim(Split(Split( EventLog, "Event Time :")(1), "Event Name :")(0)),"-")
	retStartTime = EventTime(0)
	retEndTime = EventTime(1)

End Function
Sub GetEventNameFromBookedEvent( EventInfoArray , EventName )
	EventName = EventInfoArray(2)
End Sub

Sub GetEventTimesFromBookedEvent( EventInfoArray , StartTime , EndTime )
	StartTime = EventInfoArray(0)
	EndTime = EventInfoArray(1)
End Sub


Function populateEpisodeInfoArray (EpisodeInfoLog, ByRef EpisodeInfoArray)

	Dim TempArr
	ReDim TempArr(10)
	
	If (EpisodeInfoLog = Empty OR EpisodeInfoLog = "" ) Then
		Set Res = IEX.LogComment("EpisodeInfoLog is Empty!",True,False,False,"12","BLUE")
		populateEpisodeInfoArray = false
		Exit Function
	End If
	
	Set Res = EA.Debug.Values("STB_CURRENT_TIME_DELIMITER",StbTimeDelim)
	
	'Sample : [IEX]-CAFE-Planner-Event Highlighted- Service:116, Event: 116_55643_Event_87, Duration:600000, Status:BOOK-[14:19:39, 23/3/2011]
	TempArr = Split(EpisodeInfoLog, ",")
	numAttr = Ubound(TempArr)
	
	ReDim EpisodeInfoArray(numAttr)
	
	'remove trailling STB time
	TempArr(numAttr - 1) = Split(TempArr(numAttr - 1), StbTimeDelim)(0)
	For i = 0 To (numAttr - 1)
		EpisodeInfoArray(i) = Trim(Split(TempArr(i), ":")(1))
		Set Res = IEX.LogComment("EpisodeInfoArray("& i &") -  "& EpisodeInfoArray(i),True,False,False,"12","BLUE")
	Next
	
	populateEpisodeInfoArray = True
End Function
Function populateEventInfoArray (ByRef EventInfoArray, EventInfoLog)
	Set Res = EA.Debug.Values("STB_CURRENT_TIME_DELIMITER",StbTimeDelim)
	
	Dim TempArr
	ReDim TempArr(20)

	If (EventInfoLog = Empty OR EventInfoLog = "") Then
		Set Res = IEX.LogComment("EventInfoLog is Empty!",True,False,False,"12","BLUE")
		populateEventInfoArray = False
		Exit Function
	End If
	'Sample: EventInfoLog = "'[IEX]-CAFE-[IEX Logger] Event Time : 14:15-14:20 Event Name : 114_55643_Event_171 Parental Rating : 0 Content rating : 0 Current Time : 23/03/2011 14:18 Service Name : CI-SD-SCR2 Service Number : 114-[14:17:49, 23/3/2011]"	
	TempArr = Split(EventInfoLog, " : ")
	
	'Test for error "(10021) Can't allocate large array"
	'numAttr = UBound(TempArr)
	numAttr = UBound(Split(EventInfoLog, " : "))
	
	ReDim EventInfoArray(numAttr + 1)
	
	err_ret = GetEventTime (EventInfoLog, EventInfoArray(0), EventInfoArray(1))

	'remove trailling STB time
	TempArr(numAttr) = Split(TempArr(numAttr), StbTimeDelim)(0)
	
	For i = 2 To numAttr
			EventInfoArray(i) = Trim(Split(TempArr(i), " ")(0))
	Next
	Call FetchCurrentSTBTime(EventInfoLog, EventInfoArray(i))
	populateEventInfoArray = True
End Function



Function HighlightSynopsisAction ( Action )

	Set Res = IEX.LogComment("Entering Userlib: HighlightSynopsisAction : Action -  "& Action,True,False,False,"12","ORANGE")

	flag = True
	Set Res = EA.Debug.Values("INFO_KEY",InfoKey)
	Set Res = EA.Debug.Values("MAX_SYNOPSIS_ACTIONS",maxSynonpisActions)
	
	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	SynopsisEntryTime = Res.ResponseString
	
	Set Res = EA.DEBUG.SendIRCommand(InfoKey)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to send synopsis key") Then Exit Function
		flag = False
	Else
		Set Res = EA.Debug.FindTrace("SYNOPIS_HIGHLIGHT_"+Action,SynopsisEntryTime,2.00000,CurrentHighlightLog)
		If Not Res.CommandSucceeded Then
			flag = False
			For i = 1 To CInt(maxSynonpisActions)
	'###### Hardcoding of loop limit to be removed		
				Set Res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","SYNOPIS_HIGHLIGHT_"+Action,StartTimeInput,EndTimeInput,StoreString,5.00000) 
				If Res.CommandSucceeded Then
					flag = True
					Exit For
				End If
			Next

			If flag = False Then
				Set Res = IEX.LogComment("Navigation to " & Action & "failed ",True,False,False,"12","RED")
						
			End If
		End If
	End If

	HighlightSynopsisAction = flag
	Set Res = IEX.LogComment("Exiting Userlib: HighlightSynopsisAction : Return -  "& HighlightSynopsisAction,True,False,False,"12","ORANGE")
End Function

Function HighlightSpinnerAction ( Action , NavKey )

Set Res = IEX.LogComment("Entering Userlib: HighlightSpinnerAction : Action -  "& Action,True,False,False,"12","ORANGE")

	flag = True
	' need to change to max_spinner_actions
	Set Res = EA.Debug.Values("MAX_SLIDER_ACTIONS",maxSliderActions)
	
	If (NavKey = "" OR NavKey = Empty) Then
		NavKey = "SELECT"
	End If
	
	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	SliderPopupTime = Res.ResponseString
	
	Set Res = EA.DEBUG.SendIRCommand(NavKey)
	If Not Res.CommandSucceeded Then
		Set Res = IEX.LogComment("Failed to send key : "& NavKey,True,False,False,"12","RED")
		If FailStep("Failed to send key") Then Exit Function
		flag = False
	Else
		Set Res = EA.Debug.FindTrace("POPUP_HIGHLIGHT_"+Action,SliderPopupTime,5.00000,CurrentHighlightLog)
		If Not Res.CommandSucceeded Then
			flag = False
			For i = 1 To CInt(maxSliderActions) 
			'###### Hardcoding of loop limit to be removed		
			Set Res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","POPUP_HIGHLIGHT_"+Action,StartTimeInput,EndTimeInput,StoreString,5.00000) 
				If Res.CommandSucceeded Then
					flag = True
					Exit For
				End If
			Next

			if flag = False Then
				Set Res = IEX.LogComment("Navigation to " & Action & " failed !",True,False,False,"12","RED")
						
			End if
		End If
	End If

	HighlightSpinnerAction = flag
	Set Res = IEX.LogComment("Exiting Userlib: HighlightSpinnerAction : Return -  "& HighlightSpinnerAction,True,False,False,"12","ORANGE")
	
End Function

Function HighlightMultiOptionAction ( Action , NavKey )

Set Res = IEX.LogComment("Entering Userlib: HighlightMultiOptionAction : Action -  "& Action,True,False,False,"12","ORANGE")

	flag = True
	' need to change to max_spinner_actions
	Set Res = EA.Debug.Values("MAX_SLIDER_ACTIONS",maxSliderActions)
	
	If (NavKey = "" OR NavKey = Empty) Then
		NavKey = "SELECT"
	End If
	
	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	SliderPopupTime = Res.ResponseString
	
	Set Res = EA.DEBUG.SendIRCommand(NavKey)
	If Not Res.CommandSucceeded Then
		Set Res = IEX.LogComment("Failed to send key : "& NavKey,True,False,False,"12","RED")
		If FailStep("Failed to send key") Then Exit Function
		flag = False
	Else
		Set Res = EA.Debug.FindTrace("POPUP_HIGHLIGHT_"+Action,SliderPopupTime,5.00000,CurrentHighlightLog)
		If Not Res.CommandSucceeded Then
			flag = False
			For i = 1 To CInt(maxSliderActions) 
			'###### Hardcoding of loop limit to be removed	
				Set Res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","POPUP_HIGHLIGHT_"+Action,StartTimeInput,EndTimeInput,StoreString,5.00000) 
				If Res.CommandSucceeded Then
					flag = True
					Exit For
				End If	
			Next

			if flag = False Then
				Set Res = IEX.LogComment("Navigation to " & Action & " failed !",True,False,False,"12","RED")
						
			End if
		End If
	End If

	HighlightMultiOptionAction = flag
	Set Res = IEX.LogComment("Exiting Userlib: HighlightMultiOptionAction : Return -  "& HighlightMultiOptionAction,True,False,False,"12","ORANGE")
	
End Function


Function HighlightSliderAction ( Action , NavKey )

	Set Res = IEX.LogComment("Entering Userlib: HighlightSliderAction : Action -  "& Action,True,False,False,"12","ORANGE")

	flag = True
	Set Res = EA.Debug.Values("MAX_SLIDER_ACTIONS",maxSliderActions)
	
	If (NavKey = "" OR NavKey = Empty) Then
		NavKey = "SELECT"
	End If
	
	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	SliderPopupTime = Res.ResponseString
	
	Set Res = EA.DEBUG.SendIRCommand(NavKey)
	If Not Res.CommandSucceeded Then
		Set Res = IEX.LogComment("Failed to send key : "& NavKey,True,False,False,"12","RED")
		If FailStep("Failed to send key") Then Exit Function
		flag = False
	Else
		Set Res = EA.Debug.FindTrace("SLIDER_HIGHLIGHT_"+Action,SliderPopupTime,5.00000,CurrentHighlightLog)
		If Not Res.CommandSucceeded Then
			flag = False
			For i = 1 To CInt(maxSliderActions) 
			'###### Hardcoding of loop limit to be removed		
				Set Res = EA.DEBUG.SendIRCommand("SELECT_RIGHT","SLIDER_HIGHLIGHT_"+Action,StartTimeInput,EndTimeInput,StoreString,5.00000) 
				If Res.CommandSucceeded Then
					flag = True
					Exit For
				End If
			Next

			if flag = False Then
				Set Res = IEX.LogComment("Navigation to " & Action & " failed !",True,False,False,"12","RED")
						
			End if
		End If
	End If

	HighlightSliderAction = flag
	Set Res = IEX.LogComment("Exiting Userlib: HighlightSliderAction : Return -  "& HighlightSliderAction,True,False,False,"12","ORANGE")
End Function


' Script to add a offset in minutes
' baseTime 		- The base time to which the offset needs to be added
'				  If its not provided then it will offset to the current time
' offsetInMins 	- The offset in minutes
' offsetTime	- The offset time after conversion is returned in this variables
Function AddOffsetMins(baseTime, offsetInMins, StoreString, offsetTime)

	Set Res = IEX.LogComment("Entering Userlib: AddOffsetMins baseTime : " & baseTime & " offsetInMins : " & offsetInMins ,True,False,False,"12","ORANGE")
	
	If (baseTime = "" Or baseTime = Empty) Then
		Set Res = EA.Debug.Values("STB_CURRENT_TIME_DELIMITER",StbTimeDelim)
		TempArr = Split(StoreString,StbTimeDelim)
		baseTime = TempArr(UBound(TempArr))
		'baseTime = Hour(Time) & ":" &Minute(Time) 
	End If
	
	If (offsetInMins = "" Or offsetInMins = Empty) Then
		Set Res = IEX.LogComment(" Invalid offset in minutes provided ! : " & offsetTime,True,False,False,"12","RED")
	    AddOffsetMins = False
		Exit Function
	End If

	baseTimeHour = CInt(Split(baseTime,":")(0))
	baseTimeMins = CInt(Split(baseTime,":")(1))
	
	baseTimeMins = baseTimeMins + offsetInMins

	If baseTimeMins >= 60 Then
		'Hour
		offsetTimeHour = CInt(baseTimeMins/60)
		baseTimeHour = baseTimeHour + offsetTimeHour

		If baseTimeHour >= 24 Then
			baseTimeHour = baseTimeHour Mod 24	
			If baseTimeHour <=9 Then
				baseTimeHour = "0"&baseTimeHour
			End If	
		End If
		
		'Minutes
		offsetTimeMins = baseTimeMins Mod 60
		baseTimeMins = offsetTimeMins
		If baseTimeMins <=9 Then
			baseTimeMins = "0"&baseTimeMins
		End If
	End If

	
	offsetTime = baseTimeHour & ":" & baseTimeMins
	AddOffsetMins = True
	
	Set Res = IEX.LogComment("Exiting Userlib: AddOffsetMins return : " & AddOffsetMins & " offsetTime : " & offsetTime ,True,False,False,"12","ORANGE")
	
End Function
Function ScrollToPos (TargetPos , BasePos , retEventInfoLog)
	Set Res = IEX.LogComment("Entering Userlib: ScrollToPos Args : TargetPos " & TargetPos & " BasePos : " & BasePos ,True,False,False,"12","ORANGE")
	ret = True

	Set Res = EA.DEBUG.Values("EVENTS_TO_SERVICES",EventToServkey)
	Set Res = EA.DEBUG.Values("SERVICES_TO_EVENTS",ServToEventsKey)
	Set Res = EA.DEBUG.Values("SERVICE_PANE_SUPPORT",ServicePaneSupport)

	ScrollOffset = CInt(TargetPos - BasePos)
	If ScrollOffset > 0 Then
		NavKey = "SELECT_DOWN"
	Else
		NavKey = "SELECT_UP"
	End If

	If (StrComp(Ucase(ServicePaneSupport),"TRUE",1)) = 0 Then
		Set Res = EA.DEBUG.SendIRCommand(EventToServkey,"CH_HIGHLIGHTED_ON_GUIDE_GENERIC",ScrollTime,EndTimeInput,StoreString,2.00000)
		If Not Res.CommandSucceeded Then
			Set Res = IEX.LogComment("Could not move from events to service listing",True,False,False,"12","RED")
			ret = False
		End if
	Else
		Set res=IEX.SendToIex("GET_DATE_AND_TIME")
		StartTimeInput=res.ResponseString
		For i = 1 To Abs(ScrollOffset)
			Set Res = EA.DEBUG.SendIRCommand(NavKey,"CH_HIGHLIGHTED_ON_GUIDE_GENERIC",StartTimeInput,EndTimeInput,Storestring,2.00000)
			If Not Res.CommandSucceeded Then
				Set Res = IEX.LogComment("Sending "&NavKey&" on guide failed. i = " & i,True,False,False,"12","RED")
			End If
		Next
		
		'Log : [IEX]-CAFE-[IEX Logger] Guide Selected Service Name - Service Number - 101  Default-[14:57:55, 10/6/2011
		Currservice=Split(Trim(Split(Storestring,"Service Number - ")(1))," ")(0)
		CurrPos = EA.DEBUG.GetChannelAttribute(Currservice,"posOnGuide")
		
		If CurrPos <> TargetPos Then
			'Key miss.. try scrolling again once
			ScrollOffset = CInt(TargetPos - CurrPo)
			If ScrollOffset > 0 Then
				NavKey = "SELECT_DOWN"
			Else
				NavKey = "SELECT_UP"
			End If
			
			For i = 1 To Abs(ScrollOffset)
				Set Res = EA.DEBUG.SendIRCommand(NavKey,"CH_HIGHLIGHTED_ON_GUIDE_GENERIC",StartTimeInput,EndTimeInput,Storestring,2.00000)
				If Not Res.CommandSucceeded Then
					Set Res = IEX.LogComment("Sending "&NavKey&" on guide failed. i = " & i,True,False,False,"12","RED")
				End If
			Next
			
			Currservice=Split(Trim(Split(Storestring,"Service Number - ")(1))," ")(0)
			CurrPos = EA.DEBUG.GetChannelAttribute(Currservice,"posOnGuide")
			
			If CurrPos <> TargetPos Then
				Set Res = IEX.LogComment("Failed to scroll to Guidepos :  " &TargetPos,True,False,False,"12","RED")
				ret = False
			End If
		Else
			If (StrComp(ServicePaneSupport,"TRUE",1)) = 0 Then
				Set Res = EA.DEBUG.SendIRCommand(ServToEventsKey,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,retEventInfoLog,2.00000)
				If Not Res.CommandSucceeded Then
					Set Res = IEX.LogComment("Could not move from service to event listing on guide",True,False,False,"12","RED")
					ret = False
				End If
			else
				Set Res = EA.Debug.FindTrace("EVENT_TIME_INFO",StartTimeInput,5.00000,retEventInfoLog)
				If Not Res.CommandSucceeded Then
					Set Res = IEX.LogComment("Could not get the time info from guide",True,False,False,"12","RED")
					ret = False
				End if
			End IF
		End If
	End if 

	ScrollToPos = ret
	Set Res = IEX.LogComment("Exiting Userlib: ScrollToPos return :  " & ScrollToPos ,True,False,False,"12","ORANGE")

End Function

'********************************************************************************************
' Function                            : GetEventProperty
' Author                              : Fahim G/Harish A
' Description                         : Fetches the current day of STB
' Arguments                           :
'                                       Input   : PlannerType-BOOKED or RECORDED or SERIES
                                                  'StoreString-Highlighted log from planner
                                                  'LockStoreString - Highlighted Lock Status     
                                                                                                                                           'EventProperty-string with comma separated properties-P1-Eventname P2-Service Num....
'                                       Output  : EventProperty-returns string with comma separated properties
' Return value                        :  No return value
' NOTE on usage                       :  This function after entering any planner
                                         
'********************************************************************************************
Function GetEventProperty(PlannerType,StoreString,LockStoreString,EventProperty)
'ReDim Preserve Ev_Property(3)
Status = True

If((PlannerType = "BOOKED") Or (PlannerType = "RECORDED")) Then

                '[IEX]-CAFE-[IEX]-CAFE-Planner-Event Highlighted- Service:101, Event: 101_55718_Event_175, Duration:300000, Status:COMP-[14:48:6, 6/6/2011]
                                Ev_Property=Split(StoreString,",")
                                ServiceID = Split(Ev_Property(0),"Service:")(1)
                                EventName = Split(Ev_Property(1),"Event:")(1)
                                EventStatus = Split(Split(Ev_Property(3),"-")(0),":")(1)
                                if LockStoreString <> "" Then
                                                EventLockStatus = Trim(Split(Split(LockStoreString,"status :")(1),"-")(0))
                                Else
                                                EventLockStatus = ""
                                ENd IF
                                EventProperty = EventName + "," + ServiceID + "," + EventStatus + "," + EventLockStatus
                                
                Else
                                If(PlannerType = "SERIES") Then
                                                SeriesEventName = Trim(Split(Split(StoreString,"series :")(1),"-")(0))
                                                
                                                if LockStoreString <> "" Then      
                                                                EventLockStatus = Trim(Split(Split(LockStoreString,"status :")(1),"-")(0))
                                                Else
                                                                EventLockStatus = ""
                                                ENd IF   
                                                EventProperty = SeriesEventName & "," & EventLockStatus

                                
                                End If
                End If

GetEventProperty = Status
                
End Function
'***************************************************************************************************************************************************
' Function                            	: GetEventInfoFromPlanner
' Author                              	: Fahim G/Harish A
' Description                         	: Searches an event in planner and gets the properties of each event as a string in array
' Arguments                           	:
'                                                Input Parameter                   
'							:SearchEventName-Event name to be checked, 
'							:ServiceID-Service Num of that event
'							:BookedEnterTime-Timestamp of Planner Launch
'							:PlannerType-BOOKED or RECORDED or SERIES
'							:Options:-
'									ALL is for get all events properties from planner
'									SPECIFIC_EVENT is for get selected event's properties from planner
'									EVENT_CHECKING is Checking provided Event is Present in planner
'                                                Output  Parameter                 
'							:RetEventProperty-Event properties in comma separated string. Format is "<EventName>,<ServiceID>,<Property1>,...
'							:EventCount-No of events matched 
'							:IsEventFound - Returen the Status of event in Planner [TRUE/FALSE]
' Return value                        	:  GetEventInfoFromPlanner successful/failure  [TRUE/FALSE]
'Precondition				: Reuired Planner should be displayed
' NOTE on usage           		:With Options:-
'									1 :GetEventInfoFromPlanner("","",BookedEnterTime,PlannerType,EventCount,IsEventFound,"ALL")
'									2 :GetEventInfoFromPlanner(SearchEventName,ServiceID,BookedEnterTime,PlannerType,EventCount,IsEventFound,"SPECIFIC_EVENT")
'									3 :GetEventInfoFromPlanner(SearchEventName,ServiceID,BookedEnterTime,PlannerType,EventCount,IsEventFound,"EVENT_CHECKING")
'Dependent Functions 		:NumItemsInPlanner(),MoveToTopOfPlanner(),ComparePlannerData(),GetEventProperty()
'***************************************************************************************************************************************************



Function GetEventInfoFromPlanner(SearchEventName,ServiceID,BookedEnterTime,PlannerType,RetEventProperty,EventCount,IsEventFound,Options)


                '**************************************************Local Variable*************************************************************************************************

                pass = True
                Status = True
                EventCount=0
                IsEventFound = False
                
                '**************************************************Getting Log Information from INI*************************************************************************************************

                If PlannerType="SERIES" Then
                                  HighlightedLog="GENERIC_SERIES_EVENTS_HIGHLIGHT"
                                  plannersizelog="PVR_PLANNER"
                                  lockstatuslog="GENERIC_SERIES_EVENT_LOCK"
                Else
                                  HighlightedLog="GENERIC_PLANNER_EVENTS"
                                  plannersizelog="PVR_PLANNER"
                                  lockstatuslog="GENERIC_PLANNER_EVENT_LOCK"
                End If
'****************************************************************Initial verification*************************************************************************



     Set Res = IEX.LogComment("Entering Userlib: GetEventInfoFromPlanner : Args -  "+SearchEventName+" , "+ServiceID+" , "+BookedEnterTime+","+PlannerType+" , " +Options,True,False,False,"12","ORANGE")

     Set Res = EA.DEBUG.Values("SCROLL_DOWN_ON_PLANNER",scrollDownPlanner)

     Set Res = EA.Debug.FindTrace("PLANNER_RECORDED_EMPTY",BookedEnterTime,5.00000,StoreString)
     If Res.CommandSucceeded Then
                                Set Res=IEX.LogComment("Planner list is emtpy cannot Scroll to specified event" & SearchEventName,True,False,False,"10","Orange")
                                Status = False
                                GetEventInfoFromPlanner = Status
                                Exit Function
     End If

     Set Res = EA.Debug.FindTrace(plannersizelog,BookedEnterTime,5.00000,StoreString)
     If Not Res.CommandSucceeded Then
                                Set Res = IEX.LogComment("Failed to get the planner size",False,False,False,"12","RED")
                                pass=False
                                Status = False
                                GetEventInfoFromPlanner = Status
                                Exit Function
     End If

     Set Res = EA.Debug.FindTrace(lockstatuslog,BookedEnterTime,5.00000,LockStoreString)
     If Not Res.CommandSucceeded Then
                                Set Res = IEX.LogComment("Failed to get the Lock Status size",False,False,False,"12","BLUE")
     End If
     
'****************************************************************Major Procesing*************************************************************************

     plannerSize=NumItemsInPlanner(StoreString)

     Set Res = EA.Debug.FindTrace(HighlightedLog,BookedEnterTime,5.00000,StoreString)
     If Not Res.CommandSucceeded Then
                                Set Res = IEX.LogComment("Failed to get highlighted event",False,False,False,"12","RED")
                                pass=False
                                Status = False
                                GetEventInfoFromPlanner = Status
                                Exit Function     
     End If

     If plannerSize = 0 Then
                                Set Res = IEX.LogComment("Planner is Empty.",False,False,False,"12","RED")
                                pass=False
                                Status = False
                                GetEventInfoFromPlanner = Status
                                Exit Function
     End If

     ReDim              RetEventProperty(plannerSize)

If(PlannerType <> "SERIES") Then
  Call  MoveToTopOfPlanner(plannerSize,StoreString)
End If   

'**********************************Is Event is Present In Planner***********************
                     For i=1 To plannerSize
                                
                                Status =  GetEventProperty(PlannerType,StoreString,LockStoreString,EventProperty)

                                                                If Status <> True Then
                                                                                GetEventInfoFromPlanner = Status
                                                                                If FailStep("GetEventProperty is return an error") Then Exit Function
                                                                End If
                                                                
                                                                EventPropertyList = Split(EventProperty,",")
                                                                
                                                                If(PlannerType = "SERIES") Then
                                                                                EventName=Trim(EventPropertyList(0))
                                                                                EventLockStatus = Trim(EventPropertyList(1))
                                                                                
                                                                Else
                                                                                EventName=Trim(EventPropertyList(0))
                                                                                ServiceNum=Trim(EventPropertyList(1))
                                                                                EventStatus = Trim(EventPropertyList(2))
                                                                                EventLockStatus = Trim(EventPropertyList(3))

                                                                End If

                                
                                
                                If Options="ALL" Then 'Get Collection of all events
                                                Value=True
                                Else
                                                If Options ="SPECIFIC_EVENT" Then 'Search for all Specific event
                                                                Value= ComparePlannerData(PlannerType,EventName,SearchEventName,ServiceNum,ServiceID)
                                                End If
                                                If Options ="EVENT_CHECKING" Then 'Search for Specific event
                                                                Value= ComparePlannerData(PlannerType,EventName,SearchEventName,ServiceNum,ServiceID)
                                                                If Value = True Then
                                                                                EventDetailsString=EventName & "," & ServiceNum & "," & EventStatus & "," & EventLockStatus
                                                                                RetEventProperty(0)=EventDetailsString
                                                                                IsEventFound = True
                                                                                EventCount=EventCount + 1
                                                                                GetEventInfoFromPlanner = Status
                                                                                Exit Function
                                                                End If
                                                End If
                                End If

'**********************************Is Event is Present In Planner***********************
                                                                
                                If Value=True Then
                                                                                                Status=True
                                                IsEventFound = True
                                                EventCount=EventCount + 1
                                                EventDetailsString=EventName & "," & ServiceNum & "," & EventStatus & "," & EventLockStatus
                                                RetEventProperty(EventCount-1)=EventDetailsString
                                                                End If



                        Set Res = EA.Debug.SendIRCommand(scrollDownPlanner,HighlightedLog,BookedEnterTime,EndTimeInput,StoreString)

                                                Set Res = EA.Debug.FindTrace(lockstatuslog,BookedEnterTime,5.00000,LockStoreString)
                                                If Not Res.CommandSucceeded Then
                                                                            Set Res = IEX.LogComment("Failed to get the Lock Status size",False,False,False,"12","BLUE")
                                                End If
     
                     Next
'*******************************************************************************************************************************************************************

                                IF EventCount = 0 Then
                                                
                                                                                                Set Res = IEX.LogComment("Event is NOT Present in " & PlannerType & " Planner " ,False,False,False,"12","RED")
                                                Status = False
                                                                End If

GetEventInfoFromPlanner = Status
Set Res = IEX.LogComment("Entering  Userlib: GetEventInfoFromPlanner return status " & Status ,True,False,False,"12","ORANGE")
End Function

Function HandleEventEdge ( serviceId, serviceLabel , waitThreshold )
	Set Res = IEX.LogComment("Entering  Userlib: HandleEventEdge  Args : " & serviceId & " " & serviceLabel ,True,False,False,"12","ORANGE")
	pass = True
	Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
 	If Not Res.CommandSucceeded Then
		If FailStep("Failed to goto Absolute Screen") Then Exit Function
		pass = False
	End If
	
	Set Res = EA.Debug.NavigateTo("GUIDE_FROM_FULLSCREEN")
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Guide Screen Failed") Then Exit Function
		pass = False
	End If

	Set res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput1=res.ResponseString
	
	Set Res = EA.Debug.SendIRCommand(serviceId)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to enter the channel number in guide: " & serviceId) Then Exit Function
		pass = False
	End If
	
	IEX.Wait(4)
	
	Set Res = EA.Debug.SendIRCommand("SELECT",serviceLabel,StartTimeInput,EndTimeInput,StoreString,10.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to tune to channel : " & serviceId) Then Exit Function
			pass = False
	End If

	Set Res = EA.Debug.FindTrace("GENERIC_EVENT_INFO_IN_GUIDE",StartTimeInput1,5.0000,StoreString1)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to get guide event highlighted log on service:" &serviceId) Then Exit Function
		pass = False
	Else
		If InStr(StoreString1,"No Information Available") Then
			If FailStep("NO SI on guide!!") Then Exit Function
			pass=False
		Else
			Set res=IEX.SendToIex("GET_DATE_AND_TIME")
			StartTimeInput2 =res.ResponseString

			Stat =  PauseOnEventEndGuide(StoreString1,waitThreshold)

			Set Res = EA.Debug.NavigateTo("GUIDE_FROM_FULLSCREEN")
			If Not Res.CommandSucceeded Then
				If FailStep("Navigation to Guide Screen Failed") Then Exit Function
				pass = False
			End If
		End If
	End If
	
	HandleEventEdge = pass
	
	Set Res = IEX.LogComment("Exiting  Userlib: HandleEventEdge  Return : " & HandleEventEdge  ,True,False,False,"12","ORANGE")

End Function


Sub FetchCurrentSTBTime ( LogString , ByRef STBTime )
		
	Set Res = IEX.LogComment("Entering Userlib: FetchCurrentSTBTime " ,True,False,False,"12","ORANGE")
	
	Set Res = EA.Debug.Values("STB_CURRENT_TIME_DELIMITER",StbTimeDelim)
	TempArr = Split(LogString,StbTimeDelim)
	baseTime = TempArr(UBound(TempArr))
	
	STBTime = Trim(Split(baseTime,":")(0)) & ":" & Trim(Split(baseTime,":")(1))&":"&Trim(Split(Split(baseTime,":")(2),",")(0))
	
	Set Res = IEX.LogComment("Exiting Userlib: FetchCurrentSTBTime Return Time : " &STBTime ,True,False,False,"12","ORANGE")
End Sub 

'********************************************************************************************
' Function		: PowerCycle
' Author        : Smitha R
' Modified By 	: Shruthi H.M
' Description   : Send power on/off/cycle to STB as per user input
' Arguments     :
'               Input     : PowerOption - String with values - "OFF", "ON", "POWER_CYCLE"
'               Output  : No o/p params
' Return value                : Boolean status
' NOTE on usage               :
'Off:  for power off, ON: for power on, Power_Cycle: for power cycle, POWER_CYCLE_FTI: If FTI is required, POWER_CYCLE_CLEARNV: If clear nvram and format are required
'********************************************************************************************


Function PowerCycle(PowerOption)

	Set Res = EA.DEBUG.Values("MOUNT_FILE_NAME",FlashFileTxt)
	Set Res = EA.DEBUG.Values("LOAD_IMAGE_FILE_NAME",FlashMorEpgTxt)
	Set Res = EA.DEBUG.Values("BOOT_TIME",BootTime)
	Set Res = EA.DEBUG.Values("CONFIG_TIME_WITHOUT_CLEARNVRAM",ConfigTime)
	Set Res = EA.DEBUG.Values("IMAGE_LOAD_TIME_WITHOUT_CLEARNVRAM",ImageLoadTime)
	Status = True
	
	loginValidateFile = IniFilePath+"loginValidateFile.txt"
	dhcpNwFile = IniFilePath+"dhcpNwFile.txt"
	MountFile = IniFilePath+"CI_nfsMount.txt"
	targetFile = IniFilePath+FlashFileTxt
	Flashmorepg =  IniFilePath+FlashMorEpgTxt
	Criterion = PowerOption
	NeedFTI = False
	Select Case Criterion
		Case "POWER_OFF"
			Set Res = IEX.SendPowerCycle("OFF")
			If Not Res.CommandSucceeded Then
				Status = Status And Res.CommandSucceeded
				If FailStep("Failed to power off!!") Then Exit Function
			End If
			PowerCycle = Status
			Exit Function
		Case "POWER_ON"
			Set res=IEX.SendToIex("GET_DATE_AND_TIME")
			StartTimeInput=res.ResponseString 
			
			Set Res = IEX.SendPowerCycle("ON")
			If Not Res.CommandSucceeded Then
				Status = Status And Res.CommandSucceeded
				If FailStep("Failed to power on!!") Then Exit Function
			End If
			
		Case "POWER_CYCLE"
			Set res=IEX.SendToIex("GET_DATE_AND_TIME")
			StartTimeInput=res.ResponseString
			
			Set Res = IEX.SendPowerCycle("POWER_CYCLE")
			If Not Res.CommandSucceeded Then
				Status = Status And Res.CommandSucceeded
				If FailStep("Failed to power cycle!!") Then Exit Function
			End If
			
		Case "POWER_CYCLE_FTI"  
			Set res=IEX.SendToIex("GET_DATE_AND_TIME")
			StartTimeInput=res.ResponseString
			
			Set Res = IEX.SendPowerCycle("POWER_CYCLE")
			If Not Res.CommandSucceeded Then
				Status = Status And Res.CommandSucceeded
				If FailStep("Failed to power cycle!!") Then Exit Function
			Else
				NeedFTI = True
			End If
			Set Res = EA.DEBUG.Values("CONFIG_TIME",ConfigTime)
		Case "POWER_CYCLE_CLEARNV"
			Set res=IEX.SendToIex("GET_DATE_AND_TIME")
			StartTimeInput=res.ResponseString
			
			Set Res = IEX.SendPowerCycle("POWER_CYCLE")
			If Not Res.CommandSucceeded Then
				Status = Status And Res.CommandSucceeded
				If FailStep("Failed to power cycle!!") Then Exit Function
			End If
			Set Res = EA.DEBUG.Values("CONFIG_TIME",ConfigTime)
			NeedClearnv = True
			NeedFTI = True
	End Select
	
	Set Res = IEX.Wait(BootTime)
	Set Res = EA.Debug.epgFlash(loginValidateFile)
	set Res = iex.wait(2)
	Set Res = EA.Debug.epgFlash(dhcpNwFile)
	set Res = iex.wait(2)
	Set Res = EA.Debug.epgFlash(MountFile)
	set Res = iex.wait(2)
	Set Res = EA.Debug.epgFlash(targetFile)
	If Not Res.CommandSucceeded Then
		Status = Status And Res.CommandSucceeded
		If FailStep("Failed to flash mount commands!!") Then Exit Function
	End If
	Set Res = EA.Debug.FindTrace("MOUNT_SUCCESS",StartTimeInput,20.0000,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("MOUNT COMMAND FAILED") Then Exit Function
		Exit Function
    End If
	Set Res = IEX.Wait(ConfigTime)
	If NeedClearnv = True Then
		Set Res = EA.Debug.Values("CLEARNVRAM_FILE_NAME",FormatFile)
		FormatFile=IniFilePath+FormatFile
		'Clear nvram and format disk
		EA.Debug.epgFlash(FormatFile)
		Set Res = EA.Debug.FindTrace("FORMAT_END",StartTimeInput,20.0000,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed To format disk") Then Exit Function
			pass = False
		End If
	End If
	'Launching Application
	Set Res = EA.Debug.epgFlash(Flashmorepg)
	If Not Res.CommandSucceeded Then
		Status = Status And Res.CommandSucceeded
		If FailStep("Failed to flash morepg!!") Then Exit Function
	End If
	Set Res = IEX.Wait(ImageLoadTime)
	PowerCycle = Status
	
	If NeedFTI = True Then
		Set Res = IEX.LogComment("VERIFYING THE ONE MOMENT SCREEN",False,False,False,"12","ORANGE")

		Set Res = EA.Debug.FindTrace("ONE_MOMENT",StartTimeInput,0.00000,StoreString)
		If Not Res.CommandSucceeded Then
			Status = Status And Res.CommandSucceeded
			If FailStep("FAILED TO  VERIFY THE ONE MOMENT SCREEN") Then Exit Function
		End If

		Call FirstTimeInstallation

		Set Res = EA.Debug.FindTrace("CAFESTREAM",StartTimeInput,60.00000,StoreString)
		If Not Res.CommandSucceeded Then
			Status = Status And Res.CommandSucceeded
			If FailStep("Failed to verify the cafe stream") Then Exit Function
		End If

		Set Res = IEX.Wait(ImageLoadTime)
		PowerCycle = Status
	End If
	
End Function





Function ServiceNumberFromEvent(StoreString, ByRef EventName, ByRef StartTime, ByRef EndTime, ByRef ServiceNumber)
	pass = True
   ServiceNumberFromEvent = False
	Set Res = IEX.LogComment("ServiceNumberFromEvent: Args: StoreString:"&StoreString&" EventName:"&EventName&" StartTime:"&StartTime&" EndTime"&EndTime&" ServiceNumber:"&ServiceNumber,True,False,False,"10","BLUE")
	Set Res = EA.DEBUG.Values("SERVICE_NUMBER_LOG_AVAILABLE",ServiceNumberLogAvailable)
	ServiceNumberLogAvailable = CBool(ServiceNumberLogAvailable)
	Set Res = EA.DEBUG.Values("INFO_KEY",InfoKey)
	Set Res = EA.DEBUG.Values("BACK_UP_KEY",BackUpKey)
'Go to next event for getting the channel number from Snopsis screen
    Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
    StartTimeInput1 = Res.ResponseString
	If ServiceNumberLogAvailable = False Then
		Set Res = EA.DEBUG.SendIRCommand(InfoKey,"SYNOPSIS_SCREEN_EVENT_NAME_FROM_GUIDE",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to go to synopsis banner") Then Exit Function
			pass = False
		End If
        Set Res = EA.DEBUG.FindTrace("PROGRAM_INFO_ON_INFO_SCREEN",StartTimeInput1,0.00000,StoreString)
        If Not Res.CommandSucceeded Then
            If FailStep("Failed to get program information on snopsis screen") Then Exit Function
            pass = False
        End If
'Getting the service number from the stored string
		If StoreString <> Empty Then
			ChannelNumber = Split(StoreString,",")
			EventName1 = Split(ChannelNumber(0),":")
		    EventName = EventName1(3)
			ChannelNumber1 = Split(ChannelNumber(3),":")
			ChannelNumber2 = ChannelNumber1(1)
		Else
			If FailStep("Failed to get program info") Then Exit Function
			pass = False
		End If
'Coming back to guide
		Set Res = EA.DEBUG.SendIRCommand(BackUpKey,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to come back to guide") Then Exit Function
			pass = False
		End If
        StartTime = ExtractEventStart(StoreString)
        EndTime = ExtractEventEnd(StoreString)
        ServiceNumber = ChannelNumber2
	Else
'Once if service number available along with event information, extract channel number from here!
'[IEX]-CAFE- Event Time : 15:10-15:15 , Event Name : 109_55643_Event_758 , Parental Rating : 0 , Content rating : 0 , Service      Name : CI_MP4_SCR , Service Number : 109-[13:49:12, 23/3/2011]
		Set Res = IEX.LogComment("Inside else part: ServiceNumberFromEvent: Args: StoreString:"&StoreString&" EventName:"&EventName&" StartTime:"&StartTime&" EndTime"&EndTime&" ServiceNumber:"&ServiceNumber,True,False,False,"10","BLUE")
        If StoreString <> Empty Then
            If InStr(StoreString, ",") > 0 Then
               ' EventInfo = Split(StoreString," ")

                EventTimeInfo = Split(StoreString,"Event Time :")
                EventTimeInfo1 = Split(LTrim(EventTimeInfo(1)),"-")
                EventTimeInfo2 = Split(LTrim(EventTimeInfo1(1))," ")
                StartTime = Trim(EventTimeInfo1(0))
                EndTime = Trim(EventTimeInfo2(0))

                EventNameInfo = Split(StoreString,"Event Name :")
                EventNameInfo1 = Split(LTrim(EventNameInfo(1)),"Parental Rating :")
                EventName = LTrim(Trim(EventNameInfo1(0)))

                ServiceNumberInfo =Split(StoreString,"Service Number :")
                ServiceNumberInfo1 = Split( LTrim(ServiceNumberInfo(1)), "-[")
                ServiceNumber = LTrim(Trim(ServiceNumberInfo1(0)))
            Else
                    pass = False
            End If
        Else
            pass = False
        End If
    End If

	ServiceNumberFromEvent = pass

End Function

'********************************************************************************************
' Subroutine	: CheckBoxBootup
' Author		: Smitha Rani
' Description	: To check if one moment screen and default screen is loaded after reboot
' Arguments		:
'                 Input		: time stamp (Send timestamp before powercycle/power on)
'                 Output	: None
' Return value	: None
' NOTE on usage : 
'
'********************************************************************************************
Function CheckBoxBootup(StartTime)
	Set Res = EA.Debug.Values("WAIT_TIME_ONE_MOMENT",WaitTimeForOneMoment)
	Set Res = EA.Debug.Values("WAIT_TIME_STREAM1_STARTED",WaitTimeForStream1Start)
	Set Res = EA.Debug.Values("WAIT_TIME_DEFAULT_SCREEN_LOAD",WaitTimeForDefScreenLoad)

	CheckBoxBootup = True

	Set res = EA.Debug.FindTrace("ONE_MOMENT",StartTime,WaitTimeForOneMoment,StoreString)
	If Not res.CommandSucceeded Then
		If FailStep("Failed to load one moment screen after wait of:"&WaitTimeForOneMoment&"s") Then Exit Function
		CheckBoxBootup = False
	End If

	Set res = EA.Debug.FindTrace("STREAM_STARTED_TYPE1",StartTime,WaitTimeForStream1Start,StoreString)
	If Not res.CommandSucceeded Then
		If FailStep("Failed to get stream started [type 1 - live] log after wait of:"&WaitTimeForStream1Start&"s") Then Exit Function
		CheckBoxBootup = False
	End If

	Set res = EA.Debug.FindTrace("DEFAULT_SCREEN_AFTER_BOOT_UP",StartTime,WaitTimeForDefScreenLoad,StoreString)
	If Not res.CommandSucceeded Then
		If FailStep("Failed to load default screen after wait of:"&WaitTimeForDefScreenLoad&"s") Then Exit Function
		CheckBoxBootup = False
	End If
End Function

'****************************************************************************************************************
' Function		: GetChannelNumFromRecNotify
' Author		: Smitha Rani
' Description	: Send storestring to get channel number
' Arguments		:
'                 Input		: storestring
'                 Output	:
' Return value	: Channel number
' NOTE on usage :
'String pattern: [IEX]-CAFE-[IEX]-CAFE-Got the record notification Type: RECORD_STOPPED, Reason: 0, channel: 115
'*****************************************************************************************************************
Function GetChannelNumFromRecNotify(StoreString)
	String1 = Split(StoreString,"channel:")
	String2 = Split(String1(1),"-[")
	GetChannelNumFromRecNotify = Trim(String2(0))
End Function

Function FetchRecordingDurationFromPlanner(StoreString)
	'Fetch the record duration from planner log will be like--- " [IEX]-CAFE-[IEX]-CAFE-On Entry- Program info- Record duration :5 Mins-[17:8:39, 23/3/2011] "
	Set Res =IEX.LogComment("On entry to synopsis screen of Info Key, Function called  FetchRecordingDurationFromPlanner",True,False,False,"12","ORANGE")

	CaseSensString = LCase(StoreString)
	Duration = Split(CaseSensString,"record duration :")
	RecDur = Split(Trim(Duration(1)),"mins")

	FetchRecordingDurationFromPlanner = Trim(RecDur(0))

	Set Res =IEX.LogComment("On exit Function called  FetchRecordingDurationFromPlanner",True,False,False,"12","ORANGE")

End Function
' Function to book an Event Scheduled, Series or Reminder
' serviceId			- The Service Identifier on which the event needs to be booked
'
' bookingType 		- RECORD, SERIES, REMINDER or SEARCH
'					- If SEARCH then it searches for the event and skips the scheduling
'
' scheduleType		-
'				[default]	CURRENT - For Current booking
'							FUTURE 	- For Future booking
'							OVERLAP - Booking Based on Criteria provided
'
' RefVar1 	 		- If scheduleType is FUTURE 
'							then it specifies the event offset. By default its value is 1.		
'					- If scheduleType is OVERLAP 
'							then it specifies the Start time of the reference event 
'							(provided in case of an overlap required)
'
' RefVar2 	 		- If scheduleType is FUTURE 
'							then it specifies the time offset in minutes.
'					- If scheduleType is OVERLAP
'							then it specifies the End time of the reference event 
'							(provided in case of an overlap required)
'
' stOverlapCond 	- Start Overlap Condition (Incase of an overlap required)
'							FULL	- Full start time overlap required.
'							AFTER	- Start time of current event is After the reference event start time.
'							BEFORE	- Start time of current event is Before the reference event start time.
'				[default]	NA		- Start time has no dependency on the creation of current event.
'
' endOverlapCond 	- End Overlap Condition (Incase of an overlap required)
'							FULL	- Full start time overlap required.
'							AFTER	- End time of current event is After the reference event end time.
'							BEFORE	- End time of current event is Before the reference event end time.
'				[default]	NA		- End time has no dependency on the creation of current event.
'
' retArray			 - Reference Array for returing the booked event parameters
'							retArray(0) --> Event Start Time
'							retArray(1) --> Event End Time
'							retArray(2) --> Event/Series Name 
'							retArray(3) --> Parental Rating
'							retArray(4) --> Content rating
'							retArray(5) --> Current Date
'							retArray(6) --> Service Name
'							retArray(7) --> Service Number
'							retArray(8) --> Current STB Time

Function BookEvent(serviceId,  bookingType, scheduleType, RefVar1, RefVar2, stOverlapCond, endOverlapCond, retArray)

	Set Res = IEX.LogComment("Entering Userlib: BookEvent : Args -  "&serviceId&" , "&bookingType&" , "&scheduleType ,True,False,False,"12","ORANGE")


	Set Res = EA.Debug.Values("SCROLL_EVENTS_ON_GUIDE",GuideScrollKey)
	
	'Cleaning the input params
	bookingType = UCase(bookingType)
	scheduleType = UCase(scheduleType)
	stOverlapCond = UCase(stOverlapCond)
	endOverlapCond = UCase(endOverlapCond)
		
	'default control values to skip time traversing
	ClauseExitStart = false 
	ClauseExitEnd = false
	matchingEventFound = false
	LTC_LP_Active = false
	err_ret = true
	pass = True

	' Navigate to Guide
	Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
	
	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	GuideEntryTime = Res.ResponseString
	
	Set Res = EA.Debug.NavigateTo("GUIDE")
	If Not Res.CommandSucceeded Then
		'#### CRITICAL FAILURE
		Set Res = IEX.LogComment("Critical Failure : Navigation to guide Failed",True,False,False,"12","RED")
		BookEvent = False
		Exit Function
	End If
		
	Set Res = EA.Debug.FindTrace("EVENT_TIME_INFO",GuideEntryTime,5.00000,EventInfoLog)
	If Res.CommandSucceeded Then
		CurrentTunedService = Split(Trim(Split(EventInfoLog,"Service Number :")(1)),"-")(0)
		If Not (CurrentTunedService = serviceId) Then
			'Scroll to the ServiceId
			If Not serviceId = Empty Then
						'				serviceLabel = EA.DEBUG.GetChannelAttribute(serviceId,"DebugOnLive")
						'				Set Res = IEX.LogComment("Userlib: BookEvent : Args -  "&serviceIdLabel,True,False,False,"12","ORANGE")

						'				Set Res = EA.DEBUG.SendIRCommand(serviceId,serviceLabel,ZapTime,EndTimeInput,StoreString,10.00000)
						'				If Not Res.CommandSucceeded Then
						'					Set Res = EA.Debug.FindTrace("SETTING_CONFIRMATION_POPUP",ZapTime,3.00000,StoreString)
						'					Set Res2 = EA.Debug.FindTrace("LTC",ZapTime,3.00000,StoreString)
						'					If (Res.CommandSucceeded Or Res2.CommandSucceeded) Then
						'						Set Res = IEX.LogComment("Failed to tune to the service due to LTC or LP. Proceeding to scroll from "&CurrentTunedService&" to "&serviceId,True,False,False,"12","ORANGE")
												
						'						Set Res = EA.DEBUG.SendIRCommand("BACK_UP")
						'						If Not Res.CommandSucceeded Then
						'							Set Res = IEX.LogComment("Sending back key on popup failed",True,False,False,"12","RED")
						'						End If
						
				TargetPos = EA.DEBUG.GetChannelAttribute(serviceId,"posOnGuide")
				BasePos = EA.DEBUG.GetChannelAttribute(CurrentTunedService,"posOnGuide")
				
				ret = ScrollToPos (TargetPos , BasePos , EventInfoLog)
				
				If ret = False Then
					Set Res = IEX.LogComment("Critical Failure : Failed to scroll to service " &serviceId & " on guide" ,True,False,False,"12","RED")
					Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
					BookEvent = False
					Exit Function
				End If
						
'						LTC_LP_Active = true
'					End If
'				Else
'					' Update Evetn Info log
'					Set Res = EA.Debug.FindTrace("EVENT_TIME_INFO",ZapTime,5.00000,EventInfoLog)
'				End If
			Else
				Set Res = IEX.LogComment("Service ID Empty!!",True,False,False,"12","RED")
				pass = False
			End If
		End If
	Else
		Set Res = IEX.LogComment("Critical Failure : Event info not available exiting function",True,False,False,"12","RED")
		BookEvent = False
		Exit Function
	End If 
	

'Set default conditions
	If Not (scheduleType = "CURRENT" OR scheduleType = "FUTURE" OR scheduleType = "OVERLAP") Then 
		Set Res = IEX.LogComment("Critical Failure : Unknown Scheduling Type provided :" & scheduleType,True,False,False,"12","RED")
		BookEvent = False
		Exit Function
		'scheduleType = "CURRENT"
	End If
	
	If scheduleType = "CURRENT" Then	
		stOverlapCond = "NA"
		endOverlapCond = "NA"
	End If 
	
	If Not (stOverlapCond = "FULL" OR stOverlapCond = "AFTER" OR stOverlapCond = "BEFORE" OR stOverlapCond = "NA") Then
		stOverlapCond = "NA"
	End If
	
	If Not (endOverlapCond = "FULL" OR endOverlapCond = "AFTER" OR endOverlapCond = "BEFORE" OR endOverlapCond = "NA") Then
		endOverlapCond = "NA"
	End If
	
	If Not ( bookingType = "SERIES" OR bookingType = "RECORD" OR bookingType = "REMINDER" OR bookingType = "SEARCH") Then
		If FailStep("Wrong booking type") Then Exit Function
	End If
	
	If scheduleType = "CURRENT" Then
		If Not (bookingType = "RECORD" OR bookingType = "SERIES" OR bookingType = "SEARCH") Then
			Set Res = IEX.LogComment("Wrong booking type for current event. Type = " & bookingType ,True,False,False,"12","RED")
			BookEvent = False
			Exit Function
		End If
		matchingEventFound = true
	ElseIf scheduleType = "FUTURE" Then
		Offset = 0
		matchingEventFound = true
		' Future booking
		' Decide on the traverse criterion
		If RefVar1 = "" Or RefVar1 = Empty Then
			If RefVar2 = "" Or RefVar2 = Empty Then
				Offset = 1
			Else
				'Time based Traversal
				err_ret = AddOffsetMins("", RefVar2, EventInfoLog, futureBookingTime)
				ClauseStart = "DateDiff(""s"",CurrEvStartTime,futureBookingTime) <= 0" 
				ClauseExitStart = "DateDiff(""s"",CurrEvStartTime,futureBookingTime) > 0"
				ClauseEnd = True
				ClauseExitEnd = false
			End if
		Else
			'Offset based
			Offset = RefVar1
		End If
		
		If Offset > 0 Then
			For i = 1 To Offset
				Set Res = EA.DEBUG.SendIRCommand(GuideScrollKey,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,EventInfoLog,5.00000) 
			Next
		End If
		
	ElseIf scheduleType = "OVERLAP" Then
	' Critria based booking
	' scheduleType, stOverlapCond, endOverlapCond, RefVar1, RefVar2,
		If stOverlapCond = "FULL" Then
			'Check : CurrEvStartTime = RefVar1
			ClauseStart = "DateDiff(""s"",CurrEvStartTime,RefVar1) = 0" 
			'Fail  : CurrEvStartTime > RefVar1
			ClauseExitStart = "DateDiff(""s"",CurrEvStartTime,RefVar1) >= 0"
		ElseIf stOverlapCond = "AFTER" Then
			'Check : CurrEvStartTime > RefVar1"
			ClauseStart = "DateDiff(""s"",CurrEvStartTime,RefVar1) < 0"
			'Fail  : CurrEvStartTime > RefVar2"
			ClauseExitStart = "DateDiff(""s"",CurrEvStartTime,RefVar2) > 0"
		ElseIf stOverlapCond = "BEFORE" Then
			'Check : CurrEvStartTime < RefVar1
			ClauseStart = "DateDiff(""s"",CurrEvStartTime,RefVar1) > 0"
			'Fail  : CurrEvStartTime > RefVar1
			ClauseExitStart = "DateDiff(""s"",CurrEvStartTime,RefVar1) > 0"
		ElseIf stOverlapCond = "NA" Then
			'Tricky scenario 
			If (endOverlapCond = "BEFORE") Then
				ClauseStart = "DateDiff(""s"",CurrEvEndTime,RefVar1) < 0"
			Else 
				ClauseStart = True	
			End If
			ClauseExitStart = false
		End If
	
		If endOverlapCond = "FULL" Then
			'Check : CurrEvEndTime = RefVar2
			ClauseEnd = "DateDiff(""s"",CurrEvEndTime,RefVar2) = 0"
			'Fail  : CurrEvEndTime > RefVar2
			ClauseExitEnd =  "DateDiff(""s"",CurrEvEndTime,RefVar2) >= 0"
		ElseIf endOverlapCond = "AFTER" Then
			'Check : CurrEvEndTime > RefVar2
			ClauseEnd =  "DateDiff(""s"",CurrEvEndTime,RefVar2) < 0"
			'Fail  : CurrEvStartTime > RefVar2
			ClauseExitEnd =  "DateDiff(""s"",CurrEvStartTime,RefVar2) > 0"
		ElseIf endOverlapCond = "BEFORE" Then
			'Tricky Scenario
			If 	(stOverlapCond = "BEFORE") Then
				'Check : CurrEvEndTime < RefVar2
				ClauseEnd =  "DateDiff(""s"",CurrEvEndTime,RefVar2) > 0 AND DateDiff(""s"",CurrEvEndTime,RefVar1) < 0"
			Else		
				'Check : CurrEvEndTime < RefVar2
				ClauseEnd =  "DateDiff(""s"",CurrEvEndTime,RefVar2) > 0"
			End If	
			'Fail  : CurrEvEndTime > RefVar2
			ClauseExitEnd =  "DateDiff(""s"",CurrEvEndTime,RefVar2) > 0"
		ElseIf endOverlapCond = "NA" Then
			'Tricky Scenario
			If (stOverlapCond = "BEFORE") Then
				ClauseEnd = "DateDiff(""s"",CurrEvEndTime,RefVar1) < 0"
			Else
				ClauseEnd = True
			End If		
			ClauseExitEnd = false
		End If
		
	End If

'	If (LTC_LP_Active = true) Then
'		err_ret = GetEventTime   (retHIghlightLog , CurrEvStartTime , CurrEvEndTime )
'	Else
		err_ret = GetEventTime   ( EventInfoLog , CurrEvStartTime , CurrEvEndTime )
'	End If

	While ( eval (ClauseExitStart) OR eval (ClauseExitEnd) )
		
'###### Logging/Null check for times
		
		If ( eval(ClauseStart) And eval(ClauseEnd) ) Then
			'Matching event found exit the loop
			matchingEventFound = true
			ClauseExitStart = false
			ClauseExitEnd = false
		Else		
			Set Res = EA.DEBUG.SendIRCommand(GuideScrollKey,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,EventInfoLog,5.00000)
			If Not Res.CommandSucceeded Then
				Set Res = IEX.LogComment("Could not find EVENT_TIME_INFO log",True,False,False,"12","ORANGE")
				BookEvent = False
				Exit Function
			End If
		End If
		
		'Repopulate the current event start and end time
		CurrEvStartTime = ""
		CurrEvEndTime = ""
		
		err_ret = GetEventTime ( EventInfoLog , CurrEvStartTime , CurrEvEndTime )
	Wend
	
	' If matching event not found then exit the loop
	If (matchingEventFound = false) then
		Set Res = IEX.LogComment("Could not find a matching event based on the criterion on this stream",True,False,False,"12","RED")
		BookEvent = False
		Exit Function
	End If	
	
	If Not bookingType = "SEARCH" Then
		retval = HighlightSynopsisAction ( bookingType )
		If Not retVal Then
			Set Res = IEX.LogComment("Could not find the synopsis action for booking type : " &bookingType ,True,False,False,"12","RED")
			BookEvent = False
			Exit Function
		End If
		
	'	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	'	SynopsisActionTime = Res.ResponseString
		Set Res = EA.DEBUG.SendIRCommand("SELECT","BOOKED_FOR_"+bookingType)

		If Not Res.CommandSucceeded Then
			Set Res = IEX.LogComment("Failed to book the matching event ",True,False,False,"12","RED")
			BookEvent = False
			Exit Function
		Else 
			err_ret = populateEventInfoArray(retArray, EventInfoLog)
			If err_ret = false Then
				Set Res = IEX.LogComment("Failed to fetch details for the matching event ",True,False,False,"12","RED")
				BookEvent = False
				Exit Function
			End If
		End If
		
		'Navigate to Full Screen on success
		Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
	Else 
		err_ret = populateEventInfoArray(retArray, EventInfoLog)
		If err_ret = false Then
			Set Res = IEX.LogComment("Failed to fetch details for the matching event ",True,False,False,"12","RED")
			BookEvent = False
			Exit Function
		End If
	End If	

	BookEvent = true
	
End Function

Function SetSgtEgt(SGT,EGT)
	Set Res = EA.Debug.Values("NUM_OF_STEPS_SGT",NumOfStepsInSGT)
	Set Res = EA.Debug.Values("NUM_OF_STEPS_EGT",NumOfStepsInEGT)
	Set Res = EA.Debug.Values("KEY_SAVE_CHANGES",saveKey)

	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	PVRSetupEntryTime=Res.ResponseString

	Set Res = EA.Debug.NavigateTo("PVR_SETUP")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move to PVR Setup screens") Then Exit Function
		pass = False
	End If

	'Set StartGuard Time

	Set Res = EA.Debug.NavigateTo("START_GUARD_TIME")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move Start record extension option") Then Exit Function
		pass = False
	End If

	status=SetMenuOptions(CStr(SGT)+"_SGT_HIGHLIGHTED",CStr(SGT)+"_SGT_ON_ENTRY",NumOfStepsInSGT,PVRSetupEntryTime)

	If status=2 Then
		Set Res = EA.Debug.SendIRCommand(saveKey,CStr(SGT)+"_SGT_ON_EXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to set Start Guard Time to "&SGT) Then Exit Function
			pass=False
		End If
	End If

	'Set End Guard Time
	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	PVRSetupEntryTime=Res.ResponseString

	Set Res = EA.Debug.SendIRCommand("SELECT","PVR_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
	If Not Res.CommandSucceeded Then
		If FailStep("Cannot enter into PVR Setup") Then Exit Function
	End If

	Set Res = EA.Debug.NavigateTo("END_GUARD_TIME")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to move End record extension option") Then Exit Function
		pass = False
	End If

	status=SetMenuOptions(CStr(EGT)+"_EGT_HIGHLIGHTED",CStr(EGT)+"_EGT_ON_ENTRY",NumOfStepsInEGT,PVRSetupEntryTime)

	If status=2 Then
		Set Res = EA.Debug.SendIRCommand(saveKey,CStr(EGT)+"_EGT_ON_EXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to set End Guard Time to "&EGT) Then Exit Function
			pass=False
		End If
	End If

	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN")
 	If Not Res.CommandSucceeded Then
		If FailStep("Failed to goto Absolute Screen") Then Exit Function
		pass = False
	End If

End Function

Function getCurrentTimeFromLog(StoreString)
	var1 = Split(StoreString,"-[")
	splitVar1 = Split(Trim(var1(2)),",")
	LogTime = Trim(splitVar1(0))

	getCurrentTimeFromLog = LogTime
End Function

Function BringPFBanner
	pass = True
	BringPFBanner = False

	Set Res = EA.DEBUG.Values("LAUNCH_BANNER_KEY",LaunchBannerKey)
	Set Res = EA.DEBUG.Values("DISMISS_BANNER_KEY",DismissBannerKey)

	Set Res = EA.Debug.SendIRCommand(LaunchBannerKey,"PROG_BANNER",StartTimeInput,EndTimeInput,StoreString,5.00000)
	If Not Res.CommandSucceeded Then
		Set Res = EA.Debug.FindTrace("PROGRESS_BAR_INFO_PRESENT",StartTimeInput,5.00000,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to bring PF banner") Then Exit Function
			pass = False
		Else
			Set Res = EA.Debug.SendIRCommand(DismissBannerKey,"PF_BANNER_DOWN",StartTimeInput,EndTimeInput,StoreString,5.00000)
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to dismiss PF banner") Then Exit Function
				pass = False
			Else
				Set Res = EA.Debug.SendIRCommand(LaunchBannerKey,"PROG_BANNER",StartTimeInput,EndTimeInput,StoreString,5.00000)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to bring PF banner") Then Exit Function
					pass = False
				End If
			End If
		End If
	End If

	BringPFBanner = pass
End Function

Function GetRBDepth(ByRef RBDepth)
	GetRBDepth = False
	pass = True

	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	PFBannerEntryTime=Res.ResponseString
'Bring PF banner
	If BringPFBanner() = False Then
		If FailStep("Failed to bring PF banner") Then Exit Function
		pass=False
	End If

	Set Res = EA.DEBUG.FindTrace("PF_BANNER_RB_DEPTH",PFBannerEntryTime,0.00000,StoreString)
	If  Not Res.CommandSucceeded Then
		 Set res=IEX.LogComment("Failed to get the log for RB depth",True,False,False,"10","ORANGE")
		pass=False
	Else
'Measure RB depth value
'[IEX]-CAFE-[IEX]-CAFE-Program Banner-RB status - Depth : 4725-[14:46:53, 23/3/2011]
		If StoreString <> Empty Then
			PFInfo = Split(StoreString,"Depth :")
			RBDepthInfo = Split(LTrim(PFInfo(1)),"-[")
			RBDepth = CInt(RBDepthInfo(0))
		Else
			pass = False
		End If
	End If

	GetRBDepth = pass

End Function

'Function expects the highlight is on the recorded event for which the record duration needed on the recorded planner
Function GetRecordedDuration(ByRef RecordDuration)
	GetRecordedDuration = False
	pass = True

	Set res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput=res.ResponseString
'Navigate to snopsis screen
	Set Res = EA.DEBUG.NavigateTo("PLANNER_INFO")
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to planner info banner failed") Then Exit Function
		pass = False
	End If
	Set Res = EA.DEBUG.FindTrace("RECORD_DURATION_ON_PLANNER",StartTimeInput,0.00000,StoreString)
	If  Not Res.CommandSucceeded Then
		If FailStep("Failed to find the record duration") Then Exit Function
		pass=False
	End If
'Converting to lower case
	CaseSensString = LCase(StoreString)
	
'[IEX]-CAFE-[IEX]-CAFE-On Entry- Program info- Record duration :7 Mins-[14:20:27, 23/3/2011]
	If CaseSensString <> Empty Then
		If InStr(CaseSensString,"record duration :") Then
			RecordDurationInfo = Split(CaseSensString,"record duration :")
			RecordDurationInfo1 = Split(RecordDurationInfo(1),"mins")
			RecordDuration = RecordDurationInfo1(0)
'Conversion to seconds
			RecordDuration = RecordDuration*60
		Else
			pass = False
		End If
	Else
		pass = False
	End If

	GetRecordedDuration = Pass

End Function

Function GetEventAndChannelNumberFromBookingConflict(StoreString, ByRef EventName, ByRef ChannelNumber)
	GetEventAndChannelNumberFromBookingConflict = False
	pass = True

'[IEX]-CAFE-BookingConflictPopup-On highlight- ServiceNumber : 102, EventName : 102_55643_Event_751, StartTime : 14:35, EndTime : 14:40-[14:35:36, 23/3/2011]
	If StoreString <> Empty Then
		If InStr(StoreString,"EventName :") > 0 Then
			EventInfo = Split(StoreString,"EventName :")
			EventInfo1 = Split(LTrim(EventInfo(1)),",")
			EventName = EventInfo1(0)
		Else
			pass = False
		End If

		If InStr(StoreString,"ServiceNumber :") > 0 Then
			ChannelNumInfo = Split(StoreString,"ServiceNumber :")
			ChannelNumInfo1 = Split(LTrim(ChannelNumInfo(1)),",")
			ChannelNumber = ChannelNumInfo1(0)
		Else
			pass = False
		End If
	Else
		pass = False
	End If
	GetEventAndChannelNumberFromBookingConflict = pass
End Function
Function ServiceNumberFromPFBanner(StoreString, ByRef ChannelNumber)

	ServiceNumberFromPFBanner = False
	pass =True

	If StoreString <> Empty Then
'[IEX]-CAFE-Program Banner - 103 is a favorite-[14:20:51, 23/3/2011]
'[IEX]-CAFE-PF Banner: Channel - 103-[14:20:51, 23/3/2011]
		ChannelInfo = Split(StoreString,"Banner")(1)
		ChannelNumberInfo = Split(ChannelInfo,"-")(1)
		If InStr(ChannelNumberInfo,"is") > 0 Then
			ChannelNumber = Trim(Split(ChannelNumberInfo,"is")(0))
		Else
			ChannelNumber = Trim(ChannelNumberInfo)
		End If
	Else
		If FailStep("Store string is empty") Then Exit Function
		pass = False
	End If
	ServiceNumberFromPFBanner = pass

End Function

Function SetVolumeLevel(VolumeLevel)

	Set Res = EA.DEBUG.Values("VOL_UP_KEY",volumeplus)
	Set Res = EA.DEBUG.Values("VOL_DOWN_KEY",volumeminus)
	Set Res = EA.DEBUG.Values("NUM_OF_LEVELS_ON_VOL_BAR",scrollonvolbar)

	Set res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput=res.ResponseString

VolFlag=True
	Set Res = EA.DEBUG.SendIRCommand(volumeplus,,StartTimeInput,EndTimeInput,0.00000)
                Set Res = EA.DEBUG.FindTrace("VOL_GENERIC",StartTimeInput,0.00000,StoreString)
	If Not Res.CommandSucceeded Then
		Set Res = EA.DEBUG.SendIRCommand(volumeminus,,StartTimeInput,EndTimeInput,0.00000)
		Set Res = EA.DEBUG.FindTrace("VOL_GENERIC",StartTimeInput,0.00000,StoreString)
		If Not Res.CommandSucceeded Then
			VolFlag=False
			Set Res = IEX.LogComment("Reason : Failed to Change the volume ",True,,,"12","blue")
			 Exit Function
			End If
		End If
If VolFlag=True Then
 		volActualLevel = Trim(Split(StoreString,"percentage -")(1))
		ActualLevel=Trim(Split(volActualLevel,"-")(0))
		If  CInt(ActualLevel) = CInt(VolumeLevel) Then
			Exit Function
		End If
		valu = CInt(ActualLevel) > CInt(VolumeLevel)
		If valu = True Then
			For i=1 To scrollonvolbar
				Set Res = EA.DEBUG.SendIRCommand(volumeminus,"VOL_DECREASE_"&VolumeLevel,StartTimeInput,1.00000,StoreString)
				If Res.CommandSucceeded Then
					Set Res = IEX.LogComment("Reason : volume reached. "+VolumeLevel,True,,,"12","blue")
					Exit For
				End If
			Next
		Else
			For i=1 To scrollonvolbar
				Set Res = EA.DEBUG.SendIRCommand(volumeplus,"VOL_INCREASE_"&VolumeLevel,StartTimeInput,1.00000,StoreString)
				If Res.CommandSucceeded Then
					Set Res = IEX.LogComment("Reason : volume reached. "+VolumeLevel,True,,,"12","blue")
					Exit For
				End If
			Next
		End If

	End If

End Function

Function ThreeFutureOVerlappingEvents(ByRef ServiceA, ByRef ServiceB, ByRef ServiceC)
	Set Res = EA.DEBUG.Values("SCROLL_EVENTS_ON_GUIDE_RIGHT",ScrollEventsOnGuide)
	Set Res = EA.DEBUG.Values("SCROLL_SERVICES_ON_GUIDE_DOWN",ScrollServicesOnGuideDown)
	Set Res = EA.DEBUG.Values("REQ_MINIMUM_SECS",ReqMinimumSecs)
	Set Res = EA.DEBUG.Values("NUM_OF_FUTURE_EVENTS_TO_CHECK",NumOfFutureEventsToCheck)
	Set Res = EA.DEBUG.Values("NUM_OFSERVICES_TO_CHECK",NumberOfServicesToCheck)
	
	ReDim ServiceA(4)
	ReDim ServiceB(4)
	ReDim ServiceC(4)

	MaxServiceCheck = 0
	Do
		OverlapABCFlag = True
		Set Res = EA.DEBUG.NavigateTo("GUIDE")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to navigate to Guide") Then Exit Function
			pass = False
		End If
		'Go to next event for getting the channel number from Snopsis screen
		Set Res = EA.DEBUG.SendIRCommand(ScrollEventsOnGuide,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to go to next event") Then Exit Function
				pass = False
		End If

'Get the Channel Number of the current event
		pass = ServiceNumberFromEvent(StoreString, EventName, StartTimeEventA, EndTimeEventA, ChannelNumber)
		EventA = Trim(EventName)
		ChannelNumberA = Trim(ChannelNumber)

'Move down to next serviceB on the guide
		Set Res = EA.DEBUG.SendIRCommand(ScrollServicesOnGuideDown,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to go to next service") Then Exit Function
			OverlapABCFlag = False
		End If

'Get the Channel Number of the current event
		OverlapABCFlag = ServiceNumberFromEvent(StoreString, EventName, StartTimeEventB, EndTimeEventB, ChannelNumber)
		EventB = Trim(EventName)
		ChannelNumberB = Trim(ChannelNumber)
		CurrentTime =  ExtractCurrentTimeFromReminderPopUp(StoreString)

		StartTimeDiffAB = -1
		StartBEndATimeDiff = -1
		MaxLoop = 0
		ServiceBFound = False
		Do While (  ServiceBFound = False  And (StartTimeDiffAB < 0 Or StartBEndATimeDiff < 0) And MaxLoop < NumOfFutureEventsToCheck)
			StartTimeDiffAB = DateDiff("s",StartTimeEventA,StartTimeEventB)
			StartBEndATimeDiff = DateDiff("s",StartTimeEventB,EndTimeEventA)
			EndAEndBDiff = DateDiff("s",EndTimeEventA, EndTimeEventB)
			CurrentTimeStartBDiff = DateDiff("s",CurrentTime,StartTimeEventB)

			If EndAEndBDiff >= 0 And StartBEndATimeDiff > ReqMinimumSec Then
				If CurrentTimeStartBDiff > ReqMinimumSec Then
					ServiceBFound = True
				Else
'Move down to next serviceB on the guide
					Set Res = EA.DEBUG.SendIRCommand(ScrollServicesOnGuideDown,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,StoreString,0.00000)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to go to next service") Then Exit Function
						OverlapABCFlag = False
					Else
						OverlapABCFlag = ServiceNumberFromEvent(StoreString, EventName, StartTimeEventB, EndTimeEventB, ChannelNumber)
						EventB = Trim(EventName)
						ChannelNumberB = Trim(ChannelNumber)
						CurrentTime = ExtractCurrentTimeFromReminderPopUp(StoreString)
						StartTimeDiffAB = -1
						StartBEndATimeDiff = -1
					End If
				End If
		'Move to next event
			Else
				If (StartTimeDiffAB < 0 Or StartBEndATimeDiff<0) Then
					Set Res = EA.DEBUG.SendIRCommand(ScrollEventsOnGuide,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,StoreString,0.00000)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to go to next service") Then Exit Function
						OverlapABCFlag = False
					Else
						'Get the start and end time of the highlighted event
						OverlapABCFlag = ServiceNumberFromEvent(StoreString, EventName, StartTime, EndTime, ChannelNumber)
						EventB = Trim(EventName)
						StartTimeEventB = StartTime
						EndTimeEventB = EndTime
						ChannelNumberB = Trim(ChannelNumber)
						CurrentTime = ExtractCurrentTimeFromReminderPopUp(StoreString)
					End If
				Else
					Set Res = EA.DEBUG.SendIRCommand(ScrollServicesOnGuideDown,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,StoreString,0.00000)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to go to next service") Then Exit Function
						OverlapABCFlag = False
					Else
						OverlapABCFlag = ServiceNumberFromEvent(StoreString, EventName, StartTimeEventB, EndTimeEventB, ChannelNumber)
						EventB = Trim(EventName)
						ChannelNumberB = Trim(ChannelNumber)
						CurrentTime = ExtractCurrentTimeFromReminderPopUp(StoreString)
						StartTimeDiffAB = -1
						StartBEndATimeDiff = -1
					End If
				End If
			End If
			MaxLoop = MaxLoop+1
		Loop

		If MaxLoop = NumOfFutureEventsToCheck Then
			If FailStep("Failed to find an eventB which overlaps with eventA") Then Exit Function
			OverlapABCFlag = False
		End If

'Move down to next serviceC on the guide
		Set Res = EA.DEBUG.SendIRCommand(ScrollServicesOnGuideDown,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to go to next service") Then Exit Function
			OverlapABCFlag = False
		End If

'Get the Channel Number of the current event
		OverlapABCFlag = ServiceNumberFromEvent(StoreString, EventName, StartTimeEventC, EndTimeEventC, ChannelNumber)
		EventC = Trim(EventName)
		ChannelNumberC = Trim(ChannelNumber)
		CurrentTime =  ExtractCurrentTimeFromReminderPopUp(StoreString)
		
		StartTimeDiffBC = -1
		StartCEndBTimeDiff = -1
		EndAStartCTimeDiff = ReqMinimumSecs
		EndBStartCTimeDiff = ReqMinimumSecs
		MaxLoop = 0
		ServiceCFound = False
		Do While (ServiceCFound = False And (StartTimeDiffBC < 0 Or StartCEndBTimeDiff < 0 Or EndAStartCTimeDiff >= ReqMinimumSecs  Or EndBStartCTimeDiff >= ReqMinimumSec) And MaxLoop < NumOfFutureEventsToCheck)
			StartTimeDiffBC = DateDiff("s",StartTimeEventB,StartTimeEventC)
			StartCEndBTimeDiff = DateDiff("s",StartTimeEventC,EndTimeEventB)
			EndAStartCTimeDiff = DateDiff("s",EndTimeEventA,StartTimeEventC)
			EndBStartCTimeDiff = DateDiff("s",EndTimeEventB,StartTimeEventC)
			EndAEndCDiff = DateDiff("s",EndTimeEventA, EndTimeEventC)
			CurrentTimeStartCDiff = DateDiff("s",CurrentTime,StartTimeEventC)
			If EndAEndCDiff >= 0  And StartCEndBTimeDiff > ReqMinimumSec Then
				If CurrentTimeStartCDiff > ReqMinimumSec Then
					ServiceCFound = True
				Else
'Move down to next serviceB on the guide
					Set Res = EA.DEBUG.SendIRCommand(ScrollServicesOnGuideDown,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,StoreString,0.00000)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to go to next service") Then Exit Function
						OverlapABCFlag = False
					Else
						OverlapABCFlag = ServiceNumberFromEvent(StoreString, EventName, StartTimeEventB, EndTimeEventB, ChannelNumber)
						EventB = Trim(EventName)
						ChannelNumberB = Trim(ChannelNumber)
						CurrentTime = ExtractCurrentTimeFromReminderPopUp(StoreString)
						StartTimeDiffAB = -1
						StartBEndATimeDiff = -1
					End If
				End If
			Else
'Move to next event
				If (StartTimeDiffBC < 0 Or StartCEndBTimeDiff<0 Or EndAStartCTimeDiff > ReqMinimumSecs Or EndBStartCTimeDiff > ReqMinimumSecs) Then
					Set Res = EA.DEBUG.SendIRCommand(ScrollEventsOnGuide,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,StoreString,0.00000)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to go to next service") Then Exit Function
						OverlapABCFlag = False
					Else
'Get the start and end time of the highlighted event
						OverlapABCFlag = ServiceNumberFromEvent(StoreString, EventName, StartTimeEventC, EndTimeEventC, ChannelNumber)
						EventC = Trim(EventName)
						ChannelNumberC = Trim(ChannelNumber)
					End If
				Else
'Move down to next serviceB on the guide
					Set Res = EA.DEBUG.SendIRCommand(ScrollServicesOnGuideDown,"EVENT_TIME_INFO",StartTimeInput,EndTimeInput,StoreString,0.00000)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to go to next service") Then Exit Function
						OverlapABCFlag = False
					Else
						OverlapABCFlag = ServiceNumberFromEvent(StoreString, EventName, StartTimeEventB, EndTimeEventB, ChannelNumber)
						EventB = Trim(EventName)
						ChannelNumberB = Trim(ChannelNumber)
						CurrentTime = ExtractCurrentTimeFromReminderPopUp(StoreString)
						StartTimeDiffAB = -1
						StartBEndATimeDiff = -1
					End If
				End If
			End If
			MaxLoop = MaxLoop+1
		Loop
		If MaxLoop = NumOfFutureEventsToCheck Then
			If FailStep("Failed to find an eventB which overlaps with eventA") Then Exit Function
			OverlapABCFlag = False
		End If
		If ServiceBFound = False Or ServiceCFound = False Then
			Set Res=EA.DEBUG.NavigateTo("FULLSCREEN_NAVIGATION")
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to go To full screen") Then Exit Function
			End If
'Move to next channel to check recursively
			Set Res = EA.DEBUG.SendIRCommand("CH_+","CHANNEL_TUNE_GENERIC",StartTimeInput,EndTimeInput,StoreString,0.00000)
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to tune to next service") Then Exit Function
				OverlapABCFlag = False
			End If
		Else
			ServiceA(0) = EventA
			ServiceA(1) = StartTimeEventA
			ServiceA(2) = EndTimeEventA
			ServiceA(3) = ChannelNumberA
			ServiceB(0) = EventB
			ServiceB(1) = StartTimeEventB
			ServiceB(2) = EndTimeEventB
			ServiceB(3) = ChannelNumberB
			ServiceC(0) = EventC
			ServiceC(1) = StartTimeEventC
			ServiceC(2) = EndTimeEventC
			ServiceC(3) = ChannelNumberC
		End If
		MaxServiceCheck = MaxServiceCheck +1
	Loop Until (OverlapABCFlag = True Or MaxServiceCheck >= NumberOfServicesToCheck)
End Function

Function SetDifferentSgtEgt(SGT,EGT)
     Set Res = EA.Debug.Values("NUM_OF_STEPS_SGT",NumOfStepsInSGT)
     Set Res = EA.Debug.Values("NUM_OF_STEPS_EGT",NumOfStepsInEGT)
     Set Res = EA.Debug.Values("KEY_SAVE_CHANGES",saveKey)

     Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
     PVRSetupEntryTime=Res.ResponseString

     Set Res = EA.Debug.NavigateTo("PVR_SETUP")
     If Not Res.CommandSucceeded Then
                 If FailStep("Failed to move to PVR Setup screens") Then Exit Function
                 pass = False
     End If

     'Set StartGuard Time

     Set Res = EA.Debug.NavigateTo("START_GUARD_TIME")
     If Not Res.CommandSucceeded Then
                 If FailStep("Failed to move Start record extension option") Then Exit Function
                 pass = False
     End If

      status=SetMenuOptions(CStr(SGT)+"_SGT_HIGHLIGHTED",CStr(SGT)+"_SGT_ON_ENTRY",NumOfStepsInSGT,PVRSetupEntryTime)
      
     If status=2 Then
                 Set Res = EA.Debug.SendIRCommand(saveKey,CStr(SGT)+"_SGT_ON_EXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
                 If Not Res.CommandSucceeded Then
                             If FailStep("Failed to set Start Guard Time to "&SGT) Then Exit Function
                             pass=False
                 End If
     End If

     'Set End Guard Time
     Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
     PVRSetupEntryTime=Res.ResponseString

     Set Res = EA.Debug.SendIRCommand("SELECT","PVR_SETUP",StartTimeInput,EndTimeInput,StoreString,0.00000)
     If Not Res.CommandSucceeded Then
                 If FailStep("Cannot enter into PVR Setup") Then Exit Function
     End If

     Set Res = EA.Debug.NavigateTo("END_GUARD_TIME")
     If Not Res.CommandSucceeded Then
                 If FailStep("Failed to move End record extension option") Then Exit Function
                 pass = False
     End If

     status=SetMenuOptions(CStr(EGT)+"_EGT_HIGHLIGHTED",CStr(EGT)+"_EGT_ON_ENTRY",NumOfStepsInEGT,PVRSetupEntryTime)

     If status=2 Then
                 Set Res = EA.Debug.SendIRCommand(saveKey,CStr(EGT)+"_EGT_ON_EXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
                 If Not Res.CommandSucceeded Then
                             If FailStep("Failed to set End Guard Time to "&EGT) Then Exit Function
                             pass=False
                 End If
     End If

     Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN")
    If Not Res.CommandSucceeded Then
                 If FailStep("Failed to goto Absolute Screen") Then Exit Function
                 pass = False
     End If

End Function

Function RB_ValidateDepth()
	Set Res = IEX.LogComment("Entering Userlib: RB_ValidateDepth " ,True,False,False,"12","ORANGE")
	RB_ValidateDepth = False

	Set Res = EA.DEBUG.Values("NO_OF_STEPS_RB",NumberOfOptions)
	Set Res = EA.DEBUG.Values("RB_HIGHLIGHT_GENERIC",HighlightLog)
	Set Res = EA.DEBUG.Values("RB_DEPTH_DEFAULT_INDEX",DefaultIndex)

	ReDim DefinedArray(NumberOfOptions)
	For i =0 To NumberOfOptions-1
		Set Res = EA.DEBUG.Values("RB_DEPTH_"&CStr(i),Depth)
		DefinedArray(i) = Depth
	Next
	Set Res = IEX.LogComment("RBHighlightLog"&RBHighlightLog ,True,False,False,"12","ORANGE")
	RB_ValidateDepth = ValidateSliderData(DefinedArray,NumberOfOptions,DefaultIndex,HighlightLog)
	Set Res = IEX.LogComment("Exiting Userlib: TBR_ValidateFrequency " ,True,False,False,"12","ORANGE")
End Function

'[IEX]-CAFE-RTC  highlight - Service number : 114, event name : 114_55718_Event_185, status: Scheduled to record-[15:24:23, 6/6/2011]
'[IEX]-CAFE-RTC  highlight - Service number : 116, event name : 116_55718_Event_92, status: Recording-[15:25:9, 6/6/2011]
Function GetEventAndChannelNumberFromRTC(StoreString, ByRef ChannelNumber, ByRef EventName, ByRef Status)
	GetEventAndChannelNumberFromRTC = False
	pass = True
	If StoreString <> Empty Then
	     ChannelNumInfo = Split(StoreString,"Service number :")
	     ChannelNum = Split(Trim(ChannelNumInfo(1)),",")
	     ChannelNumber = Trim(ChannelNum(0))

	     FetchEventInfo = Split(StoreString,"event name :")
	     EventNameInfo = Split(Trim(FetchEventInfo(1)),",")
	     EventName = EventNameInfo(0)

   	     StatusInfo = Split(StoreString,"status:")
	     StatusInfo1 = Split(Trim(StatusInfo(1)),"-[")
	     Status = Trim(StatusInfo1(0))
	Else
			If FailStep("The input parameter storestring is empty") Then Exit Function
			pass = False
	End If
	GetEventAndChannelNumberFromRTC = pass
End Function
'***************************************************************************
'TBR SECTION START
'***************************************************************************
'********************************************************************************************
' Function : PlayBackRecordedEvent
' Author : Madhu Thomas
' Description : Plays Back a Recorded Event With or Without Trickmodes
' Arguments :
'		Input -
'			RecordedEventName: Channel On Which TBR need To Be Booked
'			Level: 1 for Playback Without Trickmodes and 2 For PlayBack With Trickmodes
'		Output -
'			Nil
' Return value :
'		(bool) True: If Playing Back of Recorded Event Succeeded
'		(bool) False: If Playing Back of Recorded Event Failed
'********************************************************************************************
Function PlayBackRecordedEvent(RecordedEventName,Level)
	Set Res = IEX.LogComment("Entering Userlib: PlayBackRecordedEvent : Args -  "&RecordedEventName&" , "&Level ,True,False,False,"12","ORANGE")
	pass = True

	Set Res = EA.Debug.NavigateTo("PLANNER_RECORDED")
	If Not Res.CommandSucceeded Then
		If FailStep("Navigation to Planner Recorded Screen Failed") Then Exit Function
		pass=False
	End If

	'HighlightEventInPlanner(RecordedEventName,ChNumber,BookedEnterTime)

	Set Res = EA.Debug.NavigateTo("PLAYBACK_FROM_PLANNER")
	If Not Res.CommandSucceeded Then
		If FailStep("Playback not initiated") Then Exit Function
		pass = False
	End If

	Set Res = IEX.Wait(10)

	If Level = 2 Then

		Set Res = EA.Debug.SendIRCommand("PAUSE","PAUSE_RECORDED",StartTimeInput,EndTimeInput)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to Pause the event ") Then Exit Function
			pass = False
		End If


		   'Getting StartTimeInput for the FindTrace command
	        Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	         StartTimeInputEOF = Res.ResponseString


		Set Res = EA.Debug.NavigateTo("FWD_TRICKMODES")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to do a forward trickmode") Then Exit Function
			pass = False
		End If


		'wait for EOF pop up
		Set res = EA.Debug.FindTrace("EOF",StartTimeInputEOF,120)
		If Not Res.CommandSucceeded Then
		If FailStep("EOF not reached on Playback") Then Exit Function
		pass = False
		End If


		'Getting StartTimeInput for the FindTrace command
	        Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	         StartTimeInputBOF = Res.ResponseString

		Set Res = EA.Debug.SendIRCommand("BACK_UP","PAUSE_RECORDED",StartTimeInput,EndTimeInput,StoreString,0.00000)
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to dismiss EOF pop up") Then Exit Function
		pass = False
			End If

		Set Res = EA.Debug.NavigateTo("REW_TRICKMODES")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to reach EOF") Then Exit Function
			pass = False
		End If


		'wait for BOF pop up
		Set res = EA.Debug.FindTrace("BOF",StartTimeInputBOF,120)
		If Not Res.CommandSucceeded Then
		If FailStep("BOF not reached on Playback") Then Exit Function
		pass = False
		End If

	End If
	If pass = True Then
		PlayBackRecordedEvent = True
	Else
		PlayBackRecordedEvent = False
	End If

	Set Res = IEX.LogComment("Exiting Userlib: PlayBackRecordedEvent " ,True,False,False,"12","ORANGE")

End Function

'********************************************************************************************
' Function : TBR_BookTBR
' Author : Madhu Thomas
' Description : Books a Time Based Recording Based On The Parameters
' Arguments :
'		Input -
'			TBR_Channel: Channel On Which TBR need To Be Booked
'			DayName: Day to be set like "Monday" "Tuesday" "Wednesday" "Thursday"
'					 "Friday" "Saturday" "Sunday" "Today"
'			StartTimeOffset: Starttime Offset from Current Time
'			Duration: Duration of Recording for TBR
'			Frequency: Frequency to be set like "Once" "Daily" "Weekdays" "Weekly"
'		Output -
'			Nil
' Return value :
'		(bool) True: If Booking TBR Succeeded
'		(bool) False: If Booking TBR Failed
'********************************************************************************************
Function TBR_BookTBR(TBR_Channel,TBR_Channel_Name,DayName,StartTimeOffset,Duration,Frequency)
	Set Res = IEX.LogComment("Entering Userlib: TBR_BookTBR : Args -  "&TBR_Channel&","&TBR_Channel_Name&","&DayName&","&StartTimeOffset&","&Duration&","&Frequency,True,False,False,"12","ORANGE")
	pass = True
	Set Res = EA.DEBUG.Values("TBR_OPTIONS_SEQUENCE_STRING",TBR_Options_Sequence_String)
	TBR_Channel_Label =  EA.DEBUG.GetChannelAttribute(TBR_Channel,"DebugOnLive")

	Set res=IEX.SendToIex("GET_DATE_AND_TIME")
	TimeStamp=res.ResponseString

	TBR_Options =Split(TBR_Options_Sequence_String,":")
	Number_Of_TBR_Options = CInt((UBound(TBR_Options))) + 1

	For j = 0 To (Number_Of_TBR_Options-1)

		Criterion = TBR_Options(j)
		Select Case Criterion
			Case "TBR_CHANNEL_NUMBER"


													Set Res = EA.DEBUG.SendIRCommand(TBR_Channel,TBR_Channel_Label,StartTimeInput,EndTimeInput,StoreString,0.00000)
													If Not Res.CommandSucceeded Then
														If FailStep("Failed to tune to TBR_Channel "&TBR_Channel) Then Exit Function
														pass = False
													End If
													
													Set Res = EA.DEBUG.NavigateTo("TBR_SCREEN")
													If Not Res.CommandSucceeded Then
														If FailStep("Failed to move to TBR screen") Then Exit Function
														pass = False
													End If
													
													If j <> 0 Then
														Set Res = EA.Debug.FindTrace("TBR_CHANNEL_NUMBER",TimeStamp,5.00000,StoreString)
														If Not Res.CommandSucceeded Then
															If FailStep("Failed to move to TBR Channel Number Option") Then Exit Function
															pass = False
														End If
													End If

													If pass <> True Then
														If FailStep("Failed to move to set TBR Channel  "&TBR_Channel) Then Exit Function
														pass = False
													End If
													
			Case "TBR_CHANNEL_NAME"

													If j <> 0 Then
														Set Res = EA.Debug.FindTrace("TBR_CHANNEL_NAME",TimeStamp,5.00000,StoreString)
														If Not Res.CommandSucceeded Then
															If FailStep("Failed to move to TBR Channel Name Option") Then Exit Function
															pass = False
														End If
													End If

			Case "TBR_DAY"
													If j <> 0 Then
														Set Res = EA.Debug.FindTrace("TBR_DAY",TimeStamp,5.00000,StoreString)
														If Not Res.CommandSucceeded Then
															If FailStep("Failed to move to TBR Day Option") Then Exit Function
															pass = False
														End If
													End If

													pass  = TBR_SetRequiredDay(DayName,TimeStamp,DayToBeSelected,DayOnEntry)
													If pass <> True Then
														If FailStep("Failed to Set Day : "&DayName) Then Exit Function
														pass = False
													End If
			Case "TBR_START_TIME"

													If j <> 0 Then
														Set Res = EA.Debug.FindTrace("TBR_START_TIME",TimeStamp,5.00000,StoreString)
														If Not Res.CommandSucceeded Then
															If FailStep("Failed to move to TBR Start Time Option") Then Exit Function
															pass = False
														End If
													End If

													pass  = TBR_SetValidStartTime(StartTimeOffset,StartTime,"DEFAULT_STORESTRING")
													If pass <> True Then
														If FailStep("Failed to Set Start Time: "&StartTime) Then Exit Function
														pass = False
													End If
			Case "TBR_DURATION"
													If j <> 0 Then
														Set Res = EA.Debug.FindTrace("TBR_DURATION",TimeStamp,5.00000,StoreString)
														If Not Res.CommandSucceeded Then
															If FailStep("Failed to move to TBR Duration Option") Then Exit Function
															pass = False
														End If
													End If

													pass  = TBR_SetDuration(Duration,"DEFAULT_STORESTRING")
													If pass <> True Then
														If FailStep("Failed to Set Duration "&Duration) Then Exit Function
														pass = False
													End If

			Case "TBR_END_TIME"
													If j <> 0 Then
														Set Res = EA.Debug.FindTrace("TBR_END_TIME",TimeStamp,5.00000,StoreString)
														If Not Res.CommandSucceeded Then
															If FailStep("Failed to move to TBR End Time Option") Then Exit Function
															pass = False
														End If
													End If

													pass  = TBR_SetValidStartTime(Duration,StartTime,"DEFAULT_STORESTRING")
													If pass <> True Then
														If FailStep("Failed to Set End Time: "&StartTime) Then Exit Function
														pass = False
													End If

			Case "TBR_FREQUENCY"
													If j <> 0 Then
														Set Res = EA.Debug.FindTrace("TBR_FREQUENCY",TimeStamp,5.00000,StoreString)
														If Not Res.CommandSucceeded Then
															If FailStep("Failed to move to TBR Channel Number Option") Then Exit Function
															pass = False
														End If
													End If

													pass  = TBR_SetFrequency(Frequency,TimeStamp,FrequencyToBeSelected,FrequencyOnEntry)
													If pass <> True Then
														If FailStep("Failed to Set Frequency: "&Frequency) Then Exit Function
														pass = False
													End If

			Case "TBR_DUMMY1"
' 													For Case to be added in Future

		End Select
		
		Set Res = EA.DEBUG.SendIRCommand("SELECT_DOWN","",TimeStamp,EndTimeInput,StoreString,0.00000)
	Next

	If pass = True Then
		TBR_BookTBR = True
	Else
		TBR_BookTBR = False
	End If

	Set Res = IEX.LogComment("Exiting Userlib: TBR_BookTBR " ,True,False,False,"12","ORANGE")

End Function

'********************************************************************************************
' Function : TBR_SetChannelNumber
' Author : Madhu Thomas
' Description : Enters the Channel Number For TBR
' Arguments :
'		Input -
'			ChannelNo: Log For Data To be Highlighted
'		Output -
'			Nil
' Return value :
'		(bool) True: If Setting Channel Number Succeeded
'		(bool) False: If Setting Channel Number Failed
'********************************************************************************************
Function TBR_SetChannelNumber(ChannelNo)

	Set Res = IEX.LogComment("Entering Userlib: TBR_SetChannelNumber : Args -  "&ChannelNo ,True,False,False,"12","ORANGE")
	pass = True
	TBR_SetChannelNumber = True
	TBR_Channel_Name =  EA.DEBUG.GetChannelAttribute(ChannelNo,"ChannelName")
	If TBR_Channel_Name = Empty Then
		If FailStep("Could not fetch channel name for the Given Channel Number from Stream info for TBR") Then Exit Function
		pass = False
		status = False
		TBR_SetChannelNumber = False
	Else
		TBR_Channel_Number_Highlight =  EA.DEBUG.GetChannelAttribute(ChannelNo,"TBR_Channel_Number_Highlight")
		If TBR_Channel_Number_Highlight = Empty Then
			If FailStep("Could not fetch channel Number Highlight log in TBR Screen from Stream info") Then Exit Function
			pass = False
		End If
  	End If
	If pass = True Then

		Set Res = EA.DEBUG.SendIRCommand(ChannelNo,TBR_Channel_Number_Highlight,StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Could not Highlight Channel Number in TBR Screen:"&ChannelNo) Then Exit Function
			pass = False
		End If

		Set Res = EA.DEBUG.FindTrace("TBR_CHANNEL_NOT_AVAILABLE",StartTimeInput,3.00000,StoreString)
		If Res.CommandSucceeded Then
			If FailStep("In TBR Channel Not Available"&ChannelNo) Then Exit Function
			pass = False
		End If

		Set Res = EA.DEBUG.FindTrace(TBR_Channel_Name,StartTimeInput,0.00000,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("TBR Channel Name Not Highlighted"&TBR_Channel_Name) Then Exit Function
			pass = False
		End If
	End If

	If pass = True Then
		TBR_SetChannelNumber = True
	Else
		TBR_SetChannelNumber = False
	End If

	Set Res = IEX.LogComment("Exiting Userlib: TBR_SetChannelNumber " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : SelectSliderData
' Author : Madhu Thomas
' Description : Highlights the data on the Slider
' Arguments :
'		Input -
'			DataToBeHighlighted: Log For Data To be Highlighted
'			DataHighlightedOnEntry: Log For Data Selected On Entry
'			NumberOfOptions: Number of Options in the Slider
'			StartTimeInput: Time Stamp from which the log should be checked
'		Output -
'			Nil
' Return value :
'		(bool) True: If Highlighting of Selected Data Succeeded
'		(bool) False: If Highlighting of Selected Data Failed
'********************************************************************************************
Function SelectSliderData(DataToBeHighlighted,DataHighlightedOnEntry,NumberOfOptions,StartTimeInput)
	Set Res = IEX.LogComment("Entering Userlib: SelectSliderData : Args -  "&DataToBeHighlighted&" , "&DataHighlightedOnEntry&" , "&NumberOfOptions&", "&StartTimeInput ,True,False,False,"12","ORANGE")
	SelectSliderData = False

	Set Res = EA.DEBUG.FindTrace(DataHighlightedOnEntry,StartTimeInput,1.000,StoreString1)
	If Res.CommandSucceeded Then
		SelectSliderData = True
		Exit Function
    End If

	'Setting
	For i = 1 To CInt(NumberOfOptions)
		Set res = EA.DEBUG.SendIRCommand("SELECT_RIGHT",DataToBeHighlighted,StartTime,EndTime,StoreString,1.000)
		If res.CommandSucceeded Then
			Set Res = IEX.LogComment("SelectSliderData: Setting Data to "&DataToBeHighlighted,True,False,False,"10","blue")
			SelectSliderData = True
			Exit For
		End If
	Next

 	If i>CInt(NumberOfOptions) Then
		If FailStep("SelectSliderData: Function failed as it could not set the item as it is not present in the slider "&DataToBeHighlighted) Then Exit Function
	End If
	Set Res = IEX.LogComment("Exiting Userlib: SelectSliderData " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : TBR_SetRequiredDay
' Author : Madhu Thomas
' Description : Sets the Day for TBR
' Arguments :
'		Input -
'			DayName: Day to be set like "Monday" "Tuesday" "Wednesday" "Thursday"
'					 "Friday" "Saturday" "Sunday" "Today"
'			TBRScreenEntryTime: Time Stamp when TBR Screen is Entered
'			DayToBeSelected: Generic Part of Log for Day to be Selected
'			DayOnEntry: Generic Part of Log for Day On Entry
'		Output -
'			Nil
' Return value :
'		(bool) True: If Setting of Day Succeeded
'		(bool) False: If Setting of Day Failed
'********************************************************************************************
Function TBR_SetRequiredDay(DayName,TBRScreenEntryTime,DayToBeSelected,DayOnEntry)
	Set Res = IEX.LogComment("Entering Userlib: TBR_SetRequiredDay : Args -  "&DayName&" , "&TBRScreenEntryTime&" , "&DayToBeSelected&", "&DayOnEntry ,True,False,False,"12","ORANGE")
	TBR_SetRequiredDay = False

	Set Res = EA.DEBUG.Values("TBR_NUMBER_OF_DAY_OPTIONS",NumberOfOptions)
	DayToBeSelected = "TBR_DAY_HIGHLIGHT_"&UCase(DayName)
	DayOnEntry = "TBR_DAY_ONENTRY_HIGHLIGHT_"&UCase(DayName)
	TBR_SetRequiredDay = SelectSliderData(DayToBeSelected,DayOnEntry,7,TBRScreenEntryTime)
	Set Res = IEX.LogComment("Exiting Userlib: TBR_SetRequiredDay " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : TBR_SetFrequency
' Author : Madhu Thomas
' Description : Sets the Frequency for TBR
' Arguments :
'		Input -
'			Frequency: Frequency to be set like "Once" "Daily" "Weekdays" "Weekly"
'			TBRScreenEntryTime: Time Stamp when TBR Screen is Entered
'			FrequencyToBeSelected: Generic Part of Log for Frequency to be Selected
'			FrequencyOnEntry: Generic Part of Log for Frequency On Entry
'		Output -
'			Nil
' Return value :
'		(bool) True: If Setting of Frequency Succeeded
'		(bool) False: If Setting of Frequency Failed
'********************************************************************************************
Function TBR_SetFrequency(Frequency,TBRScreenEntryTime,FrequencyToBeSelected,FrequencyOnEntry)
	Set Res = IEX.LogComment("Entering Userlib: TBR_SetFrequency : Args -  "&Frequency&" , "&TBRScreenEntryTime&" , "&FrequencyToBeSelected&", "&FrequencyOnEntry ,True,False,False,"12","ORANGE")
	TBR_SetFrequency = False

	Set Res = EA.DEBUG.Values("TBR_NUMBER_OF_FREQUENCY_OPTIONS",NumberOfOptions)
	FrequencyToBeSelected = "TBR_FREQUENCY_HIGHLIGHT_"&UCase(Frequency)
	FrequencyOnEntry = "TBR_FREQUENCY_ONENTRY_HIGHLIGHT_"&UCase(Frequency)

	TBR_SetFrequency = SelectSliderData(FrequencyToBeSelected,FrequencyOnEntry,NumberOfOptions,TBRScreenEntryTime)
	Set Res = IEX.LogComment("Exiting Userlib: TBR_SetFrequency " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : TBR_SetValidStartTime
' Author : Madhu Thomas
' Description : Enters Valid Start Time into the text field after adding offset to the current
'               time and Validates the expected log
' Arguments :
'		Input -
'			TBR_Time_Offset: Starttime Offset to be entered into the text box field
'			LogToVerify: Log to be verified after entering Invalid Starttime
'		Output -
'			StartTime: Starttime that is entered into the text box field
' Return value :
'		(bool) True: If Valid Start Time is entered and successfully verified the expected log
'		(bool) False: If Valid Start Time entry or Expected log validation Failed
'********************************************************************************************
Function TBR_SetValidStartTime(TBR_Time_Offset,StartTime,LogToVerify)
	Set Res = IEX.LogComment("Entering Userlib: TBR_SetValidStartTime : Args -  "&TBR_Time_Offset&" , "&StartTime&" , "&LogToVerify ,True,False,False,"12","ORANGE")
	TBR_SetValidStartTime = False

	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTime=Res.ResponseString

	Set res = EA.DEBUG.SendIRCommand("SELECT_LEFT","DEFAULT_STORESTRING",StartTime,EndTime,StoreString,1)
	If Not Res.CommandSucceeded Then
		If FailStep("Could not fetch the Time String") Then Exit Function
		pass = False
	End If

	currentTimeString = Split(StoreString,"[")(3)
    currentTimeFetch = Split(currentTimeString,",")
    CurrentTime = currentTimeFetch(0)
	CurrentTimeHour=CInt(Split(CurrentTime,":")(0))
    CurrentTimeMinutes=CInt(Split(CurrentTime,":")(1))
	StartTimeMinutes=CInt(CurrentTimeMinutes)+CInt(TBR_Time_Offset)

	offsetTimeHour = Int(StartTimeMinutes/60)
	CurrentTimeHour = CurrentTimeHour + offsetTimeHour
	offsetTimeMinutes = CInt(offsetTimeHour * 60)

	StartTimeMinutes = CInt(StartTimeMinutes) - CInt(offsetTimeMinutes)
	CurrentTimeHour = CurrentTimeHour Mod 24


	If CInt(StartTimeMinutes) <=9 Then
		StartTimeMinutes = "0"&StartTimeMinutes
	End If

	If CInt(CurrentTimeHour) <=9 Then
	CurrentTimeHour = "0"&CurrentTimeHour
	End If

    StartTime = CurrentTimeHour&StartTimeMinutes
	TBR_SetValidStartTime = SetDataIntoTextBox(StartTime,4,LogToVerify)
	StartTime = CurrentTimeHour & ":" &StartTimeMinutes
	Set Res = IEX.LogComment("StartTime:"&StartTime,True,False,False,"10","BLUE")
	Set Res = IEX.LogComment("Exiting Userlib: TBR_SetValidStartTime " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : TBR_SetInvalidStartTime
' Author : Madhu Thomas
' Description : Enters the Invalid Start TIme into the text field and Validates the expected log
' Arguments :
'		Input -
'			InvalidStartTime: Invalid Starttime to be entered into the text box field
'			LogToVerify: Log to be verified after entering Invalid Starttime
'		Output -
'			Nil
' Return value :
'		(bool) True: If Invalid Start Time is entered and successfully verified the expected log
'		(bool) False: If Invalid Start Time entry or Expected log validation Failed
'********************************************************************************************
Function TBR_SetInvalidStartTime(InvalidStartTime,LogToVerify)
	Set Res = IEX.LogComment("Entering Userlib: TBR_SetInvalidStartTime : Args -  "&InvalidStartTime&" , "&LogToVerify ,True,False,False,"12","ORANGE")
	TBR_SetInvalidStartTime = False
	TBR_SetInvalidStartTime = SetDataIntoTextBox(InvalidStartTime,4,LogToVerify)
	Set Res = IEX.LogComment("Exiting Userlib: TBR_SetInvalidStartTime " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : TBR_SetDuration
' Author : Madhu Thomas
' Description : Enters Duration into the text field and Validates the expected log
' Arguments :
'		Input -
'			Duration: Duration to be entered into the text box field
'			LogToVerify: Log to be verified after entering duration
'		Output -
'			Nil
' Return value :
'		(bool) True: If Duration is entered and successfully verified the expected log
'		(bool) False: If Duration entry or Expected log validation Failed
'********************************************************************************************
Function TBR_SetDuration(Duration,LogToVerify)
	Set Res = IEX.LogComment("Entering Userlib: TBR_SetDuration : Args -  "&Duration&" , "&LogToVerify ,True,False,False,"12","ORANGE")
	TBR_SetDuration = False
	TBR_SetDuration = SetDataIntoTextBox(Duration,3,LogToVerify)
	Set Res = IEX.LogComment("Exiting Userlib: TBR_SetDuration " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : SetDataIntoTextBox
' Author : Madhu Thomas
' Description : Enters Data into the text field and Validates the expected log
' Arguments :
'		Input -
'			Data: Data to be entered into the text box field
'			Length: Length of Data
'			LogToVerify: Log to be verified after entering data
'		Output -
'			Nil
' Return value :
'		(bool) True: If Data is entered and successfully verified the expected log
'		(bool) False: If Data entry or Expected log validation Failed
'********************************************************************************************
Function SetDataIntoTextBox(Data,Length,LogToVerify)
	Set Res = IEX.LogComment("Entering Userlib: SetDataIntoTextBox : Args -  "&Data&" , "&Length&" , "&LogToVerify ,True,False,False,"12","ORANGE")
	SetDataIntoTextBox = False

	For i = 1 To CInt(Length)
		Set res = EA.DEBUG.SendIRCommand("SELECT_LEFT",,StartTime,EndTime,StoreString,1)
	Next

	Set res = EA.DEBUG.SendIRCommand(Data,LogToVerify,StartTime,EndTime,StoreString,1)
	If res.CommandSucceeded Then
		Set Res = IEX.LogComment("SetDataIntoTextBox: Setting Data to "&Data,True,False,False,"10","blue")
		SetDataIntoTextBox = True
		Exit Function
	End If
	Set Res = IEX.LogComment("Exiting Userlib: SetDataIntoTextBox " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : TBR_ValidateChannelNoAndName
' Author : Madhu Thomas
' Description : Validates all Channel Number and Corresponding Channel Name for TBR
' Arguments :
'		Input -
'			Nil
'		Output -
'			Nil
' Return value :
'		(bool) True: If Channel Number and Corresponding Channel Name Validation Succeeded
'		(bool) False: If Channel Number and Corresponding Channel Name Validation Failed
'********************************************************************************************
Function TBR_ValidateChannelNoAndName()
	Set Res = IEX.LogComment("Entering Userlib: TBR_ValidateChannelNoAndName " ,True,False,False,"12","ORANGE")
	TBR_ValidateChannelNoAndName = False
	pass = True

	Set Res = EA.DEBUG.Values("TOTAL_NUM_CHANNELS_TBR",NumberOfServicesInBouquet)
	ReDim TBR_Channel_Number(NumberOfServicesInBouquet)
	ReDim TBR_Channel_Name(NumberOfServicesInBouquet)
	Index =0
	For LoopStreamInfo = 1 To NumberOfServicesInBouquet
		Temp  =  EA.DEBUG.GetChannelNumber("posOnStrmInfo="&LoopStreamInfo&"C","Type=ITV, Type=Radio, Type=Unused")
		Set Res = IEX.LogComment("Channel Number"&Temp,True,False,False,"10","BLUE")
		If Temp <> Empty Then
			TBR_Channel_Number(Index) = Temp
			TBR_Channel_Name(Index) =  EA.DEBUG.GetChannelAttribute(TBR_Channel_Number(Index),"ChannelName")
			Index = Index+1

			Set Res = EA.DEBUG.SendIRCommand(TBR_Channel_Number(Index-1),TBR_Channel_Name(Index-1),StartTimeInput,EndTimeInput,StoreString,0.00000)
			If Not Res.CommandSucceeded Then
				If FailStep("Could not find channel name for channel:"&TBR_Channel_Number(Index-1)) Then Exit Function
				pass = False
			End If
		End If
	Next
	If pass = True Then
		TBR_ValidateChannelNoAndName = True
	Else
		TBR_ValidateChannelNoAndName = False
	End If
	
	Set Res = IEX.LogComment("Exiting Userlib: TBR_ValidateChannelNoAndName " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : TBR_ValidateChannelName
' Author : Madhu Thomas
' Description : Validates all Channel Names for TBR
' Arguments :
'		Input -
'			Nil
'		Output -
'			Nil
' Return value :
'		(bool) True: If Channel Name Validation Succeeded
'		(bool) False: If Channel Name Validation Failed
'********************************************************************************************
Function TBR_ValidateChannelName()
	Set Res = IEX.LogComment("Entering Userlib: TBR_ValidateChannelName " ,True,False,False,"12","ORANGE")
	TBR_ValidateChannelName = False
	pass = True

	Set Res = EA.DEBUG.Values("TOTAL_NUM_CHANNELS_TBR",NumberOfServicesInBouquet)
	ReDim TBR_Channel_Number(NumberOfServicesInBouquet)
	ReDim TBR_Channel_Name(NumberOfServicesInBouquet)
	Index =0
	For LoopStreamInfo = 1 To NumberOfServicesInBouquet
		Temp  =  EA.DEBUG.GetChannelNumber("posOnStrmInfo="&LoopStreamInfo&"C","Type=ITV, Type=Radio, Type=Unused")
		Set Res = IEX.LogComment("Channel Number"&Temp,True,False,False,"10","BLUE")
		If Temp <> Empty Then
			TBR_Channel_Number(Index) = Temp
			TBR_Channel_Name(Index) =  EA.DEBUG.GetChannelAttribute(TBR_Channel_Number(Index),"ChannelName")
			Index = Index+1

			Set Res = EA.DEBUG.SendIRCommand("SELECT_RIGHT",TBR_Channel_Name(Index-1),StartTimeInput,EndTimeInput,StoreString,0.00000)
			If Not Res.CommandSucceeded Then
				If FailStep("Could not find channel name"&TBR_Channel_Name(Index-1)) Then Exit Function
				pass = False
			End If
		End If
	Next
	If pass = True Then
		TBR_ValidateChannelName = True
	Else
		TBR_ValidateChannelName = False
	End If
	
	Set Res = IEX.LogComment("Exiting Userlib: TBR_ValidateChannelName " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : TBR_ValidateDaySlider
' Author : Madhu Thomas
' Description : Validates all possible Day options for TBR
' Arguments :
'		Input -
'			Nil
'		Output -
'			Nil
' Return value :
'		(bool) True: If Day Validation Succeeded
'		(bool) False: If Day Validation Failed
'********************************************************************************************
Function TBR_ValidateDaySlider()
	Set Res = IEX.LogComment("Entering Userlib: TBR_ValidateDaySlider " ,True,False,False,"12","ORANGE")
	TBR_ValidateDaySlider = False

	Set Res = EA.DEBUG.Values("TBR_NUMBER_OF_DAY_OPTIONS",NumberOfOptions)
	Set Res = EA.DEBUG.Values("TBR_DAY_HIGHLIGHT_GENERIC",HighlightLog)

	ReDim DefinedArray(NumberOfOptions)
	For i =0 To NumberOfOptions-1
		TBR_Day = "TBR_DAY_"&CStr(i)
		Set Res = EA.DEBUG.Values(TBR_Day,Dayno)
		DefinedArray(i) = Dayno
	Next

	'For Live Stream
	'DefaultIndex = Weekday(Date) -1

	'For Recorded Stream ( Friday )
	Set Res = EA.DEBUG.Values("TBR_DAY_DEFAULT_INDEX",DefaultIndex)
	DefaultIndex = DefaultIndex - 1
	Set Res = EA.DEBUG.Values("TBR_DAY_DEFAULT",Dayno)
	DefinedArray(DefaultIndex) = Dayno
	TBR_ValidateDaySlider = ValidateSliderData(DefinedArray,NumberOfOptions,DefaultIndex,HighlightLog)
	Set Res = IEX.LogComment("Exiting Userlib: TBR_ValidateDaySlider " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : TBR_ValidateFrequency
' Author : Madhu Thomas
' Description : Validates all possible frequency options for TBR
' Arguments :
'		Input -
'			Nil
'		Output -
'			Nil
' Return value :
'		(bool) True: If Frequency Validation Succeeded
'		(bool) False: If Frequency Validation Failed
'********************************************************************************************
Function TBR_ValidateFrequency()
	Set Res = IEX.LogComment("Entering Userlib: TBR_ValidateFrequency " ,True,False,False,"12","ORANGE")
	TBR_ValidateFrequency = False

	Set Res = EA.DEBUG.Values("TBR_NUMBER_OF_FREQUENCY_OPTIONS",NumberOfOptions)
	Set Res = EA.DEBUG.Values("TBR_FREQUENCY_HIGHLIGHT_GENERIC",HighlightLog)
	Set Res = EA.DEBUG.Values("TBR_FREQUENCY_DEFAULT_INDEX",DefaultIndex)

	ReDim DefinedArray(NumberOfOptions)
	For i =0 To NumberOfOptions-1
		Set Res = EA.DEBUG.Values("TBR_FREQUENCY_"&CStr(i),Frequency)
		DefinedArray(i) = Frequency
	Next
	TBR_ValidateFrequency = ValidateSliderData(DefinedArray,NumberOfOptions,DefaultIndex,HighlightLog)
	Set Res = IEX.LogComment("Exiting Userlib: TBR_ValidateFrequency " ,True,False,False,"12","ORANGE")
End Function

'********************************************************************************************
' Function : ValidateSliderData
' Author : Madhu Thomas
' Description : Validates data on the Slider with all possible values passed by array
' Arguments :
'		Input -
'			DefinedArray: Array that contains the different values to be validated
'			DefinedArraySize: Array size of the Passed Array
'			DefaultIndex: Index of array element that is highlighted by default
'			HighlightLog: Generic part of the log to which specific log is appended
'		Output -
'			Nil
' Return value :
'		(bool) True: If Slider Data Validation Succeeded
'		(bool) False: If Slider Data Validation Failed
'********************************************************************************************
Function ValidateSliderData(DefinedArray,DefinedArraySize,DefaultIndex,HighlightLog)

	Set Res = IEX.LogComment("Entering Userlib: ValidateSliderData : Args -  "&DefinedArraySize&" , "&DefaultIndex&" , " +HighlightLog ,True,False,False,"12","ORANGE")
	ValidateSliderData = False
	pass = True
	Index =0
	For Index = 1 To DefinedArraySize
	var = CInt(DefaultIndex +Index) Mod CInt(DefinedArraySize)
	'Arrayvar =CStr(DefinedArray(var))
	'Loghead =HighlightLog&Arrayvar
		Set Res = EA.DEBUG.SendIRCommand("SELECT_RIGHT",HighlightLog&CStr(DefinedArray(var)),StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Could not find "&CStr(HighlightLog)&CStr(DefinedArray(var))) Then Exit Function
			pass = False
		End If
	Next
	
	ValidateSliderData = pass
	Set Res = IEX.LogComment("Exiting Userlib: ValidateSliderData " ,True,False,False,"12","ORANGE")
End Function



'=======================================================================================================
'Functions added by Fahim on 27 May 2011
'=========================================================================================================

'********************************************************************************************
' Function                            : CheckBusicnessRulefor24hours
' Author                              : Fahim G
' Description                         : Validates for invalid entires in 24 hour time format
' Arguments                           :
'                                                Input                   :Popuphandlerkey-Key pressed to get the popup should be defined
'                                                Output                : No o/p params
' Return value                        :  CheckBusicnessRulefor24hours successful/failure (Boolean status)
' NOTE on usage                       :  This function will enter all invalid entries possible.Before calling this function highlight should be on
                                        'desired text box.  

'********************************************************************************************


Function CheckBusicnessRulefor24hours(Popuphandlerkey)

Set Res = IEX.LogComment("Entering Userlib Function CheckBusicnessRulefor24hours with key as :"&Popuphandlerkey,True,False,False,"10","ORANGE")

Set Res = EA.DEBUG.Values("BACK_KEY",backkey)

Status=False

'clear the text box

	Set Res = EA.Debug.NavigateTo("CLEAR_TIME_TEXT_BOX")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to clear text box") Then Exit Function
	End If


'Validating key 3-It should not be accepted

	Set Res = EA.Debug.SendIRCommand("KEY_3","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to enter value") Then Exit Function
		pass = False
	End If

	Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to enter value") Then Exit Function
		pass = False
	End If

	Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to enter value") Then Exit Function
		pass = False
	End If

	Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to enter value") Then Exit Function
		pass = False
	End If

'Press ok key to confirm

	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput=Res.ResponseString


	Set Res = EA.Debug.SendIRCommand(Popuphandlerkey)

	Set Res = EA.Debug.FindTrace("TBR_INVALID_START_TIME",StartTimeInput,10.00000,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to get invalid start time pop up") Then Exit Function
		pass = False
	Else
		Set Res = IEX.LogComment("validation for Key 3 Successful",True,False,False,"10","BLUE")
		Status=True
	End If

'Dismiss the pop up with back key

	Set Res = EA.Debug.SendIRCommand(backkey,"DISMISS_POPUP",StartTimeInput,EndTimeInput,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to dismiss popup") Then Exit Function
		pass = False
	End If

'clear the text box

	Set Res = EA.Debug.NavigateTo("CLEAR_TIME_TEXT_BOX")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to clear text box") Then Exit Function
	End If


	'Key in 2 in first digit and 4 to 9 in second digit

	For i=4 To 9

		Set Res = EA.Debug.SendIRCommand("KEY_2","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to enter value") Then Exit Function
			pass = False
		End If

		Set Res = EA.Debug.SendIRCommand("KEY_" &i,"KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to enter value") Then Exit Function
			pass = False
		End If

		Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to enter value") Then Exit Function
			pass = False
		End If

		Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to enter value") Then Exit Function
			pass = False
		End If

		'Press ok key to confirm

		Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
		StartTimeInput=Res.ResponseString


		Set Res = EA.Debug.SendIRCommand(Popuphandlerkey)

		Set Res = EA.Debug.FindTrace("TBR_INVALID_START_TIME",StartTimeInput,10.00000,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to get invalid start time pop up") Then Exit Function
			pass = False
		Else
			Set Res = IEX.LogComment("validation for Key_" &i & " for second digit in hour format",True,False,False,"10","BLUE")
			Status=True
		End If

	'Dismiss the pop up with back key

		Set Res = EA.Debug.SendIRCommand(backkey,"DISMISS_POPUP",StartTimeInput,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to dismiss popup") Then Exit Function
			pass = False
		End If

	'clear the text box

		Set Res = EA.Debug.NavigateTo("CLEAR_TIME_TEXT_BOX")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to clear text box") Then Exit Function
		End If

	Next


	'Key in 00 in first and second digit and 6 to 9 in third digit

	For i=6 To 9

		Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to enter value") Then Exit Function
			pass = False
		End If

		Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to enter value") Then Exit Function
			pass = False
		End If

		Set Res = EA.Debug.SendIRCommand("KEY_" &i,"KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to enter value") Then Exit Function
			pass = False
		End If

		Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to enter value") Then Exit Function
			pass = False
		End If

		'Press ok key to confirm

		Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
		StartTimeInput=Res.ResponseString


		Set Res = EA.Debug.SendIRCommand(Popuphandlerkey)

		Set Res = EA.Debug.FindTrace("TBR_INVALID_START_TIME",StartTimeInput,10.00000,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to get invalid start time pop up") Then Exit Function
			pass = False
		Else
			Set Res = IEX.LogComment("validation for Key_" &i & " for third digit in minute format",True,False,False,"10","BLUE")
			Status=True
		End If

	'Dismiss the pop up with back key

		Set Res = EA.Debug.SendIRCommand(backkey,"DISMISS_POPUP",StartTimeInput,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to dismiss popup") Then Exit Function
			pass = False
		End If

	'clear the text box

		Set Res = EA.Debug.NavigateTo("CLEAR_TIME_TEXT_BOX")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to clear text box") Then Exit Function
		End If

	Next
	
	CheckBusicnessRulefor24hours=Status
Set Res =IEX.LogComment("Exiting Userlib Function CheckBusicnessRulefor24hours with status as :"&Status,True,False,False,"10","ORANGE")

End Function

'********************************************************************************************
' Function                            : TBR_EventInfoFromPlanner
' Author                              : Fahim G
' Description                         : Fetches the event name from any planner
' Arguments                           :
' Input                    :LogString-Storestring having highlighted log from planner 
' ServiceID					:Service Num of that event
' PlannerType				:BOOKED or RECORDED or SERIES
' Output                   : RetArray(0)=EventName,RetArray(1)=ServiceNum,RetArray(2)=StartTimeofEvent
' Return value                        :  Boolean True/False
' NOTE on usage                       :  This function can be called from planner type selected with event highlighted

'********************************************************************************************



Function TBR_EventInfoFromPlanner(RetArray,BookedEnterTime,PlannerType)

Set Res = IEX.LogComment("Entering Userlib Function TBR_EventInfoFromPlanner Args: BookedEnterTime: "& BookedEnterTime &",PlannerType:"& PlannerType,True,False,False,"10","ORANGE")
	pass = True

Dim ArrayInfo(3)
	If((PlannerType = "BOOKED") Or (PlannerType = "RECORDED")) Then

		Set Res = EA.DEBUG.FindTrace("GENERIC_PLANNER_EVENTS",BookedEnterTime,0.00000,LogString)
		If Not Res.CommandSucceeded Then
			If FailStep("Could not Get Event Name From Highlight Log") Then Exit Function
			pass = False
		End If
		If LogString <> "" Then
			Part1=Trim(Split(LogString,"Event:")(1))
			EventName=Trim(Split(Part1,",")(0))
			'Service: will come from INI [TBD]
			Part1=Trim(Split(LogString,"Service:")(1))
			ServiceID = Split(Part1,",")(0)
		Else
			Set Res=IEX.LogComment("The LogString is empty",True,False,False,"10","Red")
			 pass = False
		End If
	Else
		If(PlannerType = "SERIES") Then

			Set Res = EA.DEBUG.FindTrace("GENERIC_SERIES_EVENTS_HIGHLIGHT",BookedEnterTime,0.00000,LogString)
			If Not Res.CommandSucceeded Then
				If FailStep("Could not Get Series Name From Highlight Log") Then Exit Function
				pass = False
			End If

			If LogString <> "" Then
				Part1=Trim(Split(LogString,"series :")(1))
				part2=Trim(Split(Part1,",")(0))
				EventName = Split(part2,"-")(0)
				ServiceID = -1
			Else
				Set Res=IEX.LogComment("The LogString is empty",True,False,False,"10","Red")
				 pass = False
			End If

		End If
	End If

	       If EventName <> "" Then
          	 Event_StartTime=Split(EventName,"_")(1)
           Else
           	Set Res=IEX.LogComment(" Event name is empty",True,False,False,"10","Red")
           End If

		  ArrayInfo(0)=EventName
		   ArrayInfo(1)=ServiceID
		   ArrayInfo(2)=Event_StartTime
           RetArray= ArrayInfo
	      TBR_EventInfoFromPlanner = pass

Set Res = IEX.LogComment("Exiting Userlib Function TBR_EventInfoFromPlanner with Status as :"&TBR_EventInfoFromPlanner,True,False,False,"10","ORANGE")

End Function

Function CalculateTime(TBR_Time_Offset,StartTime,EndTime)

Status = True


	If ((TBR_Time_Offset = "") Or (StartTime = "")) Then
		Status = False
	Else

		StartTimeHour = Split(StartTime,":")(0)
	   	StartTimeMinutes=CInt(Split(StartTime,":")(1))

	   	EndTimeHour = StartTimeHour
	 	EndTimeMinutes=CInt(StartTimeMinutes)+CInt(TBR_Time_Offset)

		If CInt(EndTimeMinutes) >= 60 Then
			EndTimeHour = CInt(StartTimeHour) +1
			EndTimeMinutes = CInt(EndTimeMinutes)-60

			If EndTimeHour = 24 Then
				EndTimeHour = "00"
			End If
		End If

		If CInt(EndTimeMinutes) <=9 Then
			EndTimeMinutes = "0"&EndTimeMinutes
		End If

		If CInt(EndTimeHour) <=9 Then
		EndTimeHour = "0"&EndTimeHour
		End If

	    	EndTime = EndTimeHour & ":" & EndTimeMinutes
    	End If

CalculateTime = Status

End Function


'********************************************************************************************
' Function                            : ComparePlannerData
' Author                              : Fahim G
' Description                         : Compares eventname and service ID with desired eventname and service ID in any planner
' Arguments                           :
'                                                Input                    :'PlannerType-BOOKED or RECORDED or SERIES
                                                                           'EventNameFromLog:Changing eventname as per highlighted log
																		   'SearchEventName:Event to be compared
																		   'ServiceIDFromLog:Changing service as per highlighted log
                                                                           'ServiceID-Service Num to be compared
                                                                         
																		  
'                                                Output                   : No O/P args
' Return value                        :  ComparePlannerData conatins True or False
' NOTE on usage                       :  This function can be called from planner type selected

'********************************************************************************************

Function ComparePlannerData(PlannerType,EventNameFromLog,SearchEventName,ServiceIDFromLog,ServiceID)

Set Res = IEX.LogComment("Entering Userlib Function EventNameFromPlannerItem_ Args:"& PlannerType &",EventNameFromLog:"& EventNameFromLog &",ServiceIDFromLog:"& ServiceIDFromLog &",ServiceID:"& ServiceID ,True,False,False,"10","ORANGE")



Status=False
 If ((PlannerType = "BOOKED") Or (PlannerType = "RECORDED") )Then
				
				 			If CInt(ServiceIDFromLog)=CInt(ServiceID) And Not CBool(StrComp(EventNameFromLog,SearchEventName,vbTextCompare)) Then
                             Status=True
							 ComparePlannerData=Status
                             Exit Function
                             End If

Else
If (PlannerType = "SERIES") Then
				             If Not CBool(StrComp(EventNameFromLog,SearchEventName,vbTextCompare)) Then
                             Status=True
							 ComparePlannerData=Status
                             Exit Function
                             End If

End If
End If

Set Res = IEX.LogComment("Exiting Userlib Function ComparePlannerData with Status as :"&Status,True,False,False,"10","ORANGE")

End Function


'********************************************************************************************
' Function                            : ValidateDuration
' Author                              : Fahim G
' Description                         : Validates the invalid duration in Duration text box in TBR
' Arguments                           :
'                                                Input                   :Popuphandlerkey-Key pressed to get the popup should be defined
'                                                Output                : No o/p params
' Return value                        :  ValidateDuration successful/failure (Boolean status)
' NOTE on usage                       :  This function will enter all invalid entries possible.Before calling this function highlight should be on
                                        'desired text box.  

'********************************************************************************************


Function ValidateDuration(Popuphandlerkey)
Status=False

Set Res = IEX.LogComment("Entering Userlib Function ValidateDuration with key as :"&Popuphandlerkey,True,False,False,"10","ORANGE")

Set Res = EA.DEBUG.Values("BACK_KEY",backkey)

'clear the text box

	Set Res = EA.Debug.NavigateTo("CLEAR_TIME_TEXT_BOX")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to clear text box") Then Exit Function
	End If


'Validating key 0-It should not be accepted

	Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to enter value") Then Exit Function
		pass = False
	End If

	Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to enter value") Then Exit Function
		pass = False
	End If

	Set Res = EA.Debug.SendIRCommand("KEY_0","KEY_ENTERED",StartTimeInput,EndTimeInput,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to enter value") Then Exit Function
		pass = False
	End If


'Press ok key to confirm

	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput=Res.ResponseString
	
	Set Res = EA.Debug.SendIRCommand(Popuphandlerkey)
	Set Res = EA.Debug.FindTrace("TBR_INVALID_DURATION",StartTimeInput,10.00000,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to get invalid duration") Then Exit Function
		pass = False
	Else
		Set Res = IEX.LogComment("validation for 0 duration successful",True,False,False,"10","BLUE")
		Status=True
	End If
	

'Dismiss the pop up with back key

	Set Res = EA.Debug.SendIRCommand(backkey,"DISMISS_POPUP",StartTimeInput,EndTimeInput,StoreString)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to dismiss popup") Then Exit Function
		pass = False
	End If

'clear the text box

	Set Res = EA.Debug.NavigateTo("CLEAR_TIME_TEXT_BOX")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to clear text box") Then Exit Function
	End If
    ValidateDuration=Status
Set Res = IEX.LogComment("Exiting Userlib Function ValidateDuration with status as :"&Status,True,False,False,"10","ORANGE")

End Function



'********************************************************************************************
' Function                            : ExtractCurrentDate
' Author                              : Fahim G
' Description                         : Fetches the current day of STB
' Arguments                           :
'                                                Input                   :StoreString-Log to be parsed-Should be any IEX log
'                                                Output                : No o/p params
' Return value                        :  ExtractCurrentDate returns the current date
' NOTE on usage                       :  This function can be called from anywhere.
                                         

'********************************************************************************************

Function ExtractCurrentDate(StoreString)
	Set Res = IEX.LogComment("StoreString:"&StoreString,True,False,False,"10","BLUE")
	String2 = Split(StoreString,"-[")
	Set Res = IEX.LogComment("String2:"&String2(1),True,False,False,"10","BLUE")
	String3 = Split(String2(1), ",")
	String4 = Split(String3(1),"]")
	ExtractCurrentDate = Trim(String4(0))
	Set Res = IEX.LogComment("ExtractCurrentDate:"&ExtractCurrentDate,True,False,False,"10","BLUE")
End Function

'********************************************************************************************
' Function                            : ValidateActionOnBooking
' Author                              : Fahim G
' Description                         : Fetches the current day of STB
' Arguments                           :
'                                                Input                   :BookedEnterTime-Timestamp before entering planner screen
                                                                         'PlannerType-BOOKED or RECORDED or SERIES
'                                                Output                : No o/p params
' Return value                        :  ValidateActionOnBooking returns the current date
' NOTE on usage                       :  This function after entering any planner
                                         

'********************************************************************************************




Function ValidateActionOnBooking(BookedEnterTime,PlannerType)

Status=False

Set Res = IEX.LogComment("Entering Userlib Function ValidateActionOnBooking with BookedEnterTime as :"&BookedEnterTime&",PlannerType:"&PlannerType,True,False,False,"10","ORANGE")


	Set Res = EA.Debug.FindTrace("BOOKED_EVENTS",BookedEnterTime,5.00000,StoreString)
	If Res.CommandSucceeded Then
		PlannerType="BOOKED"
		Status = True
		ValidateActionOnBooking = Status
		Exit Function		
	End If
	
	Set Res = EA.Debug.FindTrace("SERIES_PLANNER",BookedEnterTime,5.00000,StoreString)
	If Res.CommandSucceeded Then
		PlannerType="SERIES"
		Status = True
		ValidateActionOnBooking = Status
		Exit Function	
	End If
	
	ValidateActionOnBooking = Status
	
Set Res = IEX.LogComment("Exiting Userlib Function ValidateActionOnBooking with status as :"&Status,True,False,False,"10","ORANGE")
	
End Function

'********************************************************************************************

'********************************************************************************************
' Function                            : GetEventLockStatus
' Author                              : Fahim G
' Description                         : Fetches the current day of STB
' Arguments                           :
'                                                Input                   :StoreString-Log to be parsed-Should be IEX log for lock status
'                                                Output                : No o/p params
' Return value                        :  GetEventLockStatus returns the lock status
' NOTE on usage                       :  This function can be called from planner.
                                         

'********************************************************************************************





Function GetEventLockStatus(LogString)


'"[IEX]-CAFE-[IEX]-CAFE- Planner - Highlighted event Lock status : Unlocked"
Set Res = IEX.LogComment("StoreString:"&LogString,True,False,False,"10","BLUE")
    Part1=Trim(Split(LogString,"Lock status :")(1))
	GetEventLockStatus=Trim(Split(Part1,"-")(0))
Set Res = IEX.LogComment("GetEventLockStatus:"&GetEventLockStatus,True,False,False,"10","BLUE")
End Function



'********************************************************************************************
' Function                            : HandleConflict
' Author                              : Fahim G
' Description                         : Takes action on pop up and validates the action taken
' Arguments                           :
'                                                Input           :Parameters
                                                                 '"A,102,STOP,RTC_RESOLUTION_BY_SNATCH "
																 'A or M for manual or auto resolve
																 '102-channel num
																 'STOP-Action key
																 'RTC_RESOLUTION_BY_SNATCH-log to be verified
'                                                                ConflictType -Type of conflict-TBR,TRC
'                                                                TimeStamp-Time stamp
                                           'Output               : No o/p params
' Return value                        :  HandleConflict successful/failure (Boolean status)
' NOTE on usage                       :  This function has to be called when popup comes
                                        
'********************************************************************************************


Function HandleConflict(ActionType,ActionTypeChNum,ActionTypeAction,ActionTypeLog,ConflictType,StartTimeInput)

Set Res = IEX.LogComment("Entering Userlib Function HandleConflict with Conflict Type as:"  &ConflictType &",TimeStamp:" &TimeStamp,True,False,False,"10","ORANGE")

Status=True

Set Res = EA.DEBUG.Values("SCROLL_ON_LISTS", ScrollDownOnOpPopUp)
Set Res = EA.DEBUG.Values("MAX_SCROLL_ON_CONFLICT_POP_UP", MaxScrollsOnConflict)

	If ConflictType="TBR_RTC" Then

		highlightedlog="TBR_RTC_HIGHLIGHT"
		splitstringservnum="Service number :"
		splitstringevent="event name :"

	Else

		highlightedlog="BOOKING_CONFLICT_ON_HIGHLIGHT"
		splitstringservnum="ServiceNumber :"
		splitstringevent="EventName :"

	End If


     Set Res = EA.Debug.FindTrace(highlightedlog,StartTimeInput,5.00000,StoreString1)
     If Not Res.CommandSucceeded Then
		Set Res = IEX.LogComment("Failed to get highlighted event on Pop up",False,False,False,"12","RED")
		pass=False
		Status=False
     End If


	If ActionType="M" Then


        For i =1 To CInt(MaxScrollsOnConflict)
		
             If StoreString1 <> "" Then
				'ServiceNumFromHighlight =Fetch ChannelNum From Log
				ServiceNumFromHighlight1=Split(StoreString1,splitstringservnum)(1)
				ServiceNumFromHighlight=Trim(Split(ServiceNumFromHighlight1,",")(0))
				EventNameFromHighlight1=Split(StoreString1,splitstringevent)(1)
				EventNameFromHighlight=Trim(Split(EventNameFromHighlight1,",")(0))
			Else
			
				Set Res = IEX.LogComment("Function failed to handle pop up",False,False,False,"12","RED")

            End If
			
				If ServiceNumFromHighlight=ActionTypeChNum Then

					Set Res = EA.Debug.SendIRCommand(ActionTypeAction,ActionTypeLog,StartTimeInput,EndTimeInput,StoreString)
					If Not Res.CommandSucceeded Then
						Set Res = IEX.LogComment("Failed to take press" & ActionTypeAction & "action on pop up",False,False,False,"12","ORANGE")
						pass = False
						Status=False

						Exit For
					Else
						Exit For
					End If

				Else

					'Navigate to specified channel Num
					Set Res = EA.Debug.SendIRCommand(ScrollDownOnOpPopUp,HighlightedLog,StartTimeInput,EndTimeInput,StoreString1)
					If Not Res.CommandSucceeded Then
									If FailStep("Failed to scroll down on popup") Then Exit Function
									pass = False
									Status=False
					End If

				End If

        Next

	Else

        If ActionType="A" Then

			IEX.Wait(60)

			Set Res = EA.Debug.FindTrace(ActionTypeLog,StartTimeInput,5.00000,StoreString)
			If Not Res.CommandSucceeded Then
							Set Res = IEX.LogComment("Failed to validate proper action on pop up",False,False,False,"12","RED")
							pass=False
							Status=False
			End If

        End If

	End If

	
	If Status=False Then

		HandleConflict=Status
		Set Res = IEX.LogComment("Function failed to handle pop up",False,False,False,"12","RED")
	Else
		HandleConflict=Status
	End If

	Set Res = IEX.LogComment("Exiting Userlib Function HandleConflict with status as :"&Status,True,False,False,"10","ORANGE")


End Function


'*********************************************************************
' VOD ONLY SECTION
'*********************************************************************


'***************************************************************************
'VOD ONLY SECTION ENDS
'***************************************************************************

'*****************************************************************************************************************************
' Function: IEXTimeStampFromLog
' Author: Gopalakrishna Bhat A
' Description: Gives the IEX server timestamp of the passed IEX log
' Arguments: Input: LogString, the IEX logs viz. the StoreString returned by FindTrace,SendIRCommands of the Debug EA
' Returns: Returns the timestamp in a format suitable to be passed to another FindTrace or similar commands
'*****************************************************************************************************************************
Function IEXTimeStampFromLog(LogString)
	Set Res = IEX.LogComment("Entering Userlib: IEXTimeStampFromLog-Args : LogString " & LogString ,True,False,False,"12","ORANGE")
	
	IEXTimeStampFromLog="0 "& Trim(Split(LogString,"<<DEBUG>>")(0))
	
	Set Res = IEX.LogComment("Exiting Userlib: IEXTimeStampFromLog- Return Value= " & IEXTimeStampFromLog,True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: PVR_SeriesNameOnBooking
' Author: Gopalakrishna Bhat A
' Description: Gives the series name for the series that was booked
' Arguments: Input: LogString, of the format [IEX]-CAFE-[IEX]-CAFE-Series booked-Series name :<event>
' Returns: Returns the <event> for the log passed
'*****************************************************************************************************************************
Function PVR_SeriesNameOnBooking(LogString)
	Set Res = IEX.LogComment("Entering Userlib: PVR_SeriesNameOnBooking-Args : LogString " & LogString ,True,False,False,"12","ORANGE")

	SeriesInfo=Trim(Split(LogString,"Series name :")(1))
	PVR_SeriesNameOnBooking=Trim(Split(SeriesInfo,"-")(0))

	Set Res = IEX.LogComment("Exiting Userlib: PVR_SeriesNameOnBooking- Return Value= " & PVR_SeriesNameOnBooking,True,False,False,"12","ORANGE")
End Function



'***************************************************************************
'PDL ONLY SECTION STARTS
'***************************************************************************
'*****************************************************************************************************************************
' Function: SetPINForPDL
' Author: Gopalakrishna Bhat A
' Description: This function handles the setting of explicit pin on box boot up for PDL
' Arguments: None
' Returns: True/False depending on whether the setting of explicit pin was successful or not
' Pre-requisite: That the screen be in the explict pin entry screen
'*****************************************************************************************************************************
Function SetPINForPDL()
	Set Res = IEX.LogComment("Entering Userlib: SetPINForPDL",True,False,False,"12","ORANGE")
    SetPINForPDL=False
	Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES",applyChangeKey)

    IEX.Wait(2)

    Set Res = EA.DEBUG.NavigateTo("CHANGE_X_PIN")
	Set Res = EA.DEBUG.SendIRCommand("BLUE","X_PIN_SUCCESS_POP_UP",StartTimeInput,EndTimeInput,StoreString,20.00000)
	If Not Res.CommandSucceeded Then
		If FailStep("Explicit pin was not set in the Set explicit pin screen") Then Exit Function
	Else
	    SetPINForPDL=True
	End If		
	Set Res = IEX.LogComment("Exiting Userlib: SetPINForPDL",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: NavToPDLHomeScreen
' Author: Gopalakrishna Bhat A
' Description: This function handles the navigation to PDL Home screen
' Arguments: None
' Returns: True/False depending on whether the navigation to PDL home screen was sucessful or not
' Pre-requisite: Being in the Full screen video
'*****************************************************************************************************************************
Function NavToPDLHomeScreen()
    Set Res = IEX.LogComment("Entering Userlib: NavToPDLHomeScreen",True,False,False,"12","ORANGE")
    NavToPDLHomeScreen=False
	
	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	PDLEntryTimeStamp=Res.ResponseString

	IEX.Wait(2)
	
	Set Res = EA.DEBUG.NavigateTo("PDL_HOME_INIT")
	If Res.CommandSucceeded Then
		Set Res = IEX.LogComment("Navigation to PDL home succeeded",True,False,False,"10","ORANGE")
	Else
		If SetPINForPDL()=False Then
			If FailStep("Failed to set explicit PIN") Then Exit Function
		End If
	End If

'change the timestamp
	Set Res = EA.DEBUG.FindTrace("PDL_HOME",PDLEntryTimeStamp,0.00000,StoreString1)
	If Res.CommandSucceeded Then
		Set Res = EA.DEBUG.FindTrace("PDL_CATALOG_LOADED",PDLEntryTimeStamp,0.00000,StoreString1)
	End If
	If Not Res.CommandSucceeded Then
		FailStep("Catalogue loading not successful")
		CheckPDLErrors(PDLEntryTimeStamp)
	Else
		NavToPDLHomeScreen=True
	End If	
	Set Res = IEX.LogComment("Exiting Userlib: NavToPDLHomeScreen",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: CheckPDLErrors
' Author: Gopalakrishna Bhat A
' Description: This function logs any PDL specific error that might have crept after the specified time
' Arguments: Input: PDLTimeStamp: The point in the IEX log from which to start searching for error(This is the IEX server time stamp)
'			 Output: PDLTimeStamp: If any error is found the time stamp is reset to the current time stamp and returned
' Returns: "NO_ERROR": If no error was found after PDLTimeStamp
'		   "FATAL_ERROR": If any error was encountered after the PDLTimeStamp
' Note: The error log searched is of the form [IEX]-CAFE-[IEX Logger] Message Popup : Set Text SERVER NOT AVALIABLE(0)
'*****************************************************************************************************************************
Function CheckPDLErrors(PDLTimeStamp)
	'Return values
	'	FATAL_ERROR,NO_ERROR,NON_FATAL_ERROR
	
	'As of now all the errors are treated as fatal. Error classification check will be added once the logs are finalized
	
	Set Res = IEX.LogComment("Entering Userlib: CheckPDLErrors : Args - "&assetName,True,False,False,"12","ORANGE")

	Set Res = EA.DEBUG.FindTrace("PDL_ERROR_DELIMITER",PDLTimeStamp,1,StoreString1)
	If Res.CommandSucceeded Then
		Set Res = IEX.LogComment(StoreString1,True,False,False,"12","RED")
		CheckPDLErrors="FATAL_ERROR"
	Else
		Set Res = IEX.LogComment("NO PDL Errors found",True,False,False,"12","ORANGE")
		CheckPDLErrors="NO_ERROR"
	End If
	
	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	PDLTimeStamp=Res.ResponseString
	
	Set Res = IEX.LogComment("Exiting Userlib: CheckPDLErrors",True,False,False,"12","ORANGE")
	
End Function

'*****************************************************************************************************************************
' Function: NavToPDLAsset
' Author: Gopalakrishna Bhat A
' Description: This function handles the navigation to the specified assetName from the PDL home screen
' Arguments: Input: assetName: The name of the asset to navigate to
' Returns: True/False depending on whether the navigation to asset 'assetName' was sucessful or not
' Pre-requisite: Being in the PDL home screen i.e the screen with the main PDL screen
'*****************************************************************************************************************************
Function NavToPDLAsset(assetName)
    Set Res = IEX.LogComment("Entering Userlib: NavToPDLAsset : Args - "&assetName,True,False,False,"12","ORANGE")
	pass = True
	expectPopUp = False
    NavToPDLAsset= False
    
    assetID = EA.Debug.GetChannelNumber("Asset_Name=" & assetName ,"")
	assetNavigCode = EA.DEBUG.GetChannelAttribute(assetID,"Navig_Code")

	If assetNavigCode = Empty Then
		Set Res = IEX.LogComment("Skipping the test case, because PDL Asset navigation code could not be found in Stream Info !!!!",True,False,False,"12","Red")
		Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAsset",True,False,False,"12","ORANGE")
		Exit Function
	Else
		assetHighlightLog = EA.DEBUG.GetChannelAttribute(assetID,"PDL_Asset_Highlight_Log")
		If assetHighlightLog = Empty Then
			Set Res = IEX.LogComment("Skipping the test case, because PDL Asset Highlight Log not found in Stream Info !!!!",True,False,False,"12","Red")
			Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAsset",True,False,False,"12","ORANGE")
			Exit Function
		End If

		explicitAsset = EA.DEBUG.GetChannelAttribute(assetID,"Explicit_Asset")
		If CBool(explicitAsset) Then
			expectPopUp = True
		End If
	End If

	Level =Split(assetNavigCode,"_")
	assetdepth = CInt((UBound(Level)))

	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	PDLEntryTime=Res.ResponseString

	For j = 0 To (assetdepth-1)
		For i = 1 To CInt(Level(j))-1
			Set Res = EA.DEBUG.NavigateTo("PDL_CATEGORY_NAVIGATION")
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to Navigate in Category") Then Exit Function
				pass = False
			End If
		Next

		Set res=IEX.SendToIex("GET_DATE_AND_TIME")
		PDLCategoryEntryTime=res.ResponseString
		
		Set res=IEX.SendToIex("GET_DATE_AND_TIME")
		PDLAssetListEntry=res.ResponseString

		IEX.Wait(2)

		Set Res = EA.DEBUG.NavigateTo("PDL_CATEGORY_SELECT")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to enter Category") Then Exit Function
			pass = False
		End If

		IEX.Wait(2)

		If expectPopUp = True Then
			Set Res = EA.DEBUG.FindTrace("EXPLICIT_PIN_POPUP",PDLCategoryEntryTime,3.00000,StoreString)
			If Res.CommandSucceeded Then
				Set Res = EA.DEBUG.NavigateTo("EXPLICIT_PIN_ENTER")
				If Not Res.CommandSucceeded Then
					If FailStep("Could not enter explicit category") Then Exit Function
					pass = False
				End If
				Set Res = IEX.Wait(1)
				expectPopUp = False
			End If
		End If
		Set Res = IEX.Wait(3)
	Next
	
	IEX.Wait(2)

	'Set Res = EA.DEBUG.NavigateTo("PDL_CATEGORY_TO_ASSET")
	'If Not Res.CommandSucceeded Then
	'	If FailStep("Failed to navigate from category to asset listing") Then Exit Function
	'	pass = False
	'End If

	IEX.Wait(2)

	For i = 1 To CInt(Level(assetdepth))-1
		Set res=IEX.SendToIex("GET_DATE_AND_TIME")
		PDLAssetListEntry=res.ResponseString
		
		Set Res = EA.DEBUG.NavigateTo("PDL_ASSET_NAVIGATION")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to Navigate in Asset Listing") Then Exit Function
			pass = False
		End If
	Next

	Set Res = EA.DEBUG.FindTrace(assetHighlightLog,PDLAssetListEntry,0.00000,StoreString)
	If Not Res.CommandSucceeded Then
		pass = False
	End If

	If pass = False Then
	    CheckPDLErrors(PDLEntryTime)
    Else
		NavToPDLAsset = True
	End If
	
	Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAsset",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: DownloadPDLAsset
' Author: Gopalakrishna Bhat A
' Description: This function handles the navigation to the specified assetName and download from the PDL home screen
' Arguments: Input: assetName: The name of the asset to download
' Returns: True/False depending on whether the download initiation was sucessful or not
' Pre-requisite: Being in the PDL home screen i.e the screen with the main PDL screen
' Note: This function does not gurantee that you end up in the VOD planner(this behaviour is project specific)
'*****************************************************************************************************************************
Function DownloadPDLAsset(assetName)
    Set Res = IEX.LogComment("Entering Userlib: DownloadPDLAsset : Args - "&assetName,True,False,False,"12","ORANGE")
	
	DownloadPDLAsset=False
	
    If NavToPDLAsset(assetName) =False Then
	    If FailStep("Failed to navigate to the particular asset") Then Exit Function
		Set Res = IEX.LogComment("Exiting Userlib: DownloadPDLAsset",True,False,False,"12","ORANGE")
		Exit Function
	End If

	IEX.Wait(2)

	Set Res = EA.DEBUG.NavigateTo("PDL_ASSET_LISTING_TO_ASSET_INFO")
	If Not Res.CommandSucceeded Then
	    If FailStep("Failed to goto asset info screen of the asset") Then Exit Function
		Set Res = IEX.LogComment("Exiting Userlib: DownloadPDLAsset",True,False,False,"12","ORANGE")
		Exit Function
	End If

	IEX.Wait(2)

	Set Res = EA.DEBUG.NavigateTo("PDL_ASSET_INFO_DOWNLOAD")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to download a PDL asset") Then Exit Function
		Set Res = IEX.LogComment("Exiting Userlib: DownloadPDLAsset",True,False,False,"12","ORANGE")
		Exit Function
	Else
	    DownloadPDLAsset=True
	End If
	
	Set Res = IEX.LogComment("Exiting Userlib: DownloadPDLAsset",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: WatchPDLAsset
' Author: Gopalakrishna Bhat A
' Description: This function handles the navigation to the specified assetName and playback from the PDL home screen
' Arguments: Input: assetName: The name of the asset to playback
' Returns: True/False depending on whether the navigation to planner was sucessful or not
' Pre-requisite: Being in the PDL home screen i.e the screen with the main PDL screen
'*****************************************************************************************************************************
Function WatchPDLAsset(assetName)
    Set Res = IEX.LogComment("Entering Userlib: WatchPDLAsset : Args - " & assetName,True,False,False,"12","ORANGE")
	
	WatchPDLAsset=False
	
    If NavToPDLAsset(assetName) =False Then
	    If FailStep("Failed to navigate to the particular asset") Then Exit Function
		Set Res = IEX.LogComment("Exiting Userlib: WatchPDLAsset",True,False,False,"12","ORANGE")
		Exit Function
	End If

	IEX.Wait(2)

	Set Res = EA.DEBUG.NavigateTo("PDL_ASSET_LISTING_TO_ASSET_INFO")
	If Not Res.CommandSucceeded Then
	    If FailStep("Failed to goto asset info screen of the asset") Then Exit Function
		Set Res = IEX.LogComment("Exiting Userlib: WatchPDLAsset",True,False,False,"12","ORANGE")
		Exit Function
	End If

	IEX.Wait(2)

	Set Res = EA.DEBUG.NavigateTo("PDL_ASSET_INFO_PLAYBACK")
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to playback a PDL asset") Then Exit Function
		Set Res = IEX.LogComment("Exiting Userlib: WatchPDLAsset",True,False,False,"12","ORANGE")
		Exit Function
	Else
	    WatchPDLAsset=True
	End If
	Set Res = IEX.LogComment("Exiting Userlib: WatchPDLAsset",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: NavToPDLAssetAndGettDetails
' Author: Gopalakrishna Bhat A
' Description: This function gets the various details of the asset in the PDL planner
' Arguments: Input: assetName:The name of the asset that we need the details of
' 			 Output: An array of strings 'assetDetails' containing asset details
' 					assetDetails(0)---> Asset Name
'					assetDetails(1)---> Duration
'					assetDetails(2)---> Expiry date
'					assetDetails(3)---> Download Status: <downloading/downloaded/Queued/Paused>
' 					assetDetails(4)---> Percentage:<% of download>
' 					assetDetails(5)---> Locked Status: <locked/unlocked>
' 					assetDetails(6)---> View Status: <Viewed/not Viewed>
' Returns: True/False depending if the asset 'assetName' was found in the planner or not
' Pre-requisite: We need to be in the VOD/PDL planner
'*****************************************************************************************************************************
Function NavToPDLAssetAndGetDetails(assetName, assetDetails)
	'Move to top of planner because of the nature of how the logs for event come
	Dim maxPlannerItemCount
	'The count is set to 10 so as to prevent an infinite loop
	maxPlannerItemCount=10
	previousAssetName=Empty
	currentAssetName=Empty
	NavToPDLAssetAndGetDetails=False
	Dim tempArray(6)
	
	Set Res = IEX.LogComment("Entering Userlib: NavToPDLAssetAndGetDetails: Args: assetName:" & assetName,True,False,False,"12","ORANGE")
	
	For i=0 To UBound(tempArray)
	    tempArray(i)=Empty
	Next
	
	assetDetails=tempArray	
	 
	Set Res = EA.DEBUG.Values("SCROLL_DOWN_ON_PLANNER",scrollDownPlanner)
	Set Res = EA.DEBUG.Values("SCROLL_UP_ON_PLANNER",scrollUpPlanner)
	Set Res = EA.Debug.Values("BACK_UP_KEY",backKey) 
	
	'This piece of code is used so as to get the asset information(because of how the logs come)
	Set Res = EA.Debug.SendIRCommand("SELECT","PDL_EVENT_INFO_PLANNER",ScrollTime,EndTimeInput,StoreString,5.0000)
	If Not Res.CommandSucceeded Then
		'Failure due to planner being empty
		Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetAndGetDetails, Return Value: " & NavToPDLAssetAndGetDetails,True,False,False,"12","ORANGE")
		Exit Function
	Else
		Set Res = EA.Debug.SendIRCommand(backKey,"PDL_GENERIC_PLANNER_EVENTS",ScrollTime,EndTimeInput,StoreString,5.0000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to move to planner from Event info screen") Then Exit Function
			Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetAndGetDetails, Return Value: " & NavToPDLAssetAndGetDetails,True,False,False,"12","ORANGE")
		Else
			previousAssetName=Trim(Split(Trim(Split(StoreString,"Asset Name :")(1)),",")(0))
		End If
	End If
	 
	For i=0 To maxPlannerItemCount 
		Set Res = EA.Debug.SendIRCommand(scrollUpPlanner,"PDL_GENERIC_PLANNER_EVENTS",ScrollTime,EndTimeInput,StoreString,5.0000)
		If Not Res.CommandSucceeded Then
			'There are two reasons for scroll failure; already at top of planner/the scrolling actually failed due to a genuine bug
			
			Set Res = EA.Debug.SendIRCommand("SELECT","PDL_EVENT_INFO_PLANNER",ScrollTime,EndTimeInput,StoreString,5.0000)
			If Not Res.CommandSucceeded Then
				'Failure due to planner being empty
				Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetAndGetDetails, Return Value: " & NavToPDLAssetAndGetDetails,True,False,False,"12","ORANGE")
				Exit Function
			Else
				Set Res = EA.Debug.SendIRCommand(backKey,"PDL_GENERIC_PLANNER_EVENTS",ScrollTime,EndTimeInput,StoreString,5.0000)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to move to planner from Event info screen") Then Exit Function
					Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetAndGetDetails, Return Value: " & NavToPDLAssetAndGetDetails,True,False,False,"12","ORANGE")
					Exit Function
				End If
			End If
		End If
		
		currentAssetName=Trim(Split(Trim(Split(StoreString,"Asset Name :")(1)),",")(0))
		
		If previousAssetName=currentAssetName Then
		    Exit For
		End If
		previousAssetName=currentAssetName
	Next
 
	For i=0 To maxPlannerItemCount 
		If assetName=currentAssetName Then
			Call PDLAssetDetailsFromHighlight(StoreString,assetDetails)
		    Exit For
		End If
		
		Set Res = EA.Debug.SendIRCommand(scrollDownPlanner,"PDL_GENERIC_PLANNER_EVENTS",ScrollTime,EndTimeInput,StoreString,5.0000)
		If Not Res.CommandSucceeded Then
			'There are two reasons for scroll failure; already at bottom of planner/the scrolling actually failed due to a genuine bug
			
			Set Res = EA.Debug.SendIRCommand("SELECT","PDL_EVENT_INFO_PLANNER",ScrollTime,EndTimeInput,StoreString,5.0000)
			If Not Res.CommandSucceeded Then
				'Failure due to planner being empty
				Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetAndGetDetails, Return Value: " & NavToPDLAssetAndGetDetails,True,False,False,"12","ORANGE")
				Exit Function
			Else
				Set Res = EA.Debug.SendIRCommand(backKey,"PDL_GENERIC_PLANNER_EVENTS",ScrollTime,EndTimeInput,StoreString,5.0000)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to move to planner from Event info screen") Then Exit Function
					Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetAndGetDetails, Return Value: " & NavToPDLAssetAndGetDetails,True,False,False,"12","ORANGE")
				End If
			End If
		End If
		currentAssetName=Trim(Split(Trim(Split(StoreString,"Asset Name :")(1)),",")(0))
		
		If previousAssetName=currentAssetName Then
			Set Res = IEX.LogComment("Failed to find the item in planner",True,False,False,"12","RED")
			Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetAndGetDetails, Return Value: " & NavToPDLAssetAndGetDetails,True,False,False,"12","ORANGE")
		    Exit Function
		End If
		previousAssetName=currentAssetName
	Next 
	
	NavToPDLAssetAndGetDetails=True
	Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetAndGetDetails, Return Value: " & NavToPDLAssetAndGetDetails,True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: PauseResumeDownloadingOfPDLAsset
' Author: Gopalakrishna Bhat A
' Description: This function pauses or resumes downloading of the asset
' Arguments: Input: assetDetails: The details of the asset to be highlighted
'					enablePauseToggle: True, if you want to pause the asset download. False, otherwise.
' Returns: True/False depending on whether the navigation to planner was sucessful or not
' Pre-requisite: The asset to be paused is highlighted and the assetDetails are obtained 
'*****************************************************************************************************************************
Function  PauseResumeDownloadingOfPDLAsset(assetDetails,enablePauseToggle)
	Set Res = IEX.LogComment("Entering Userlib: PauseResumeDownloadingOfPDLAsset",True,False,False,"12","ORANGE")
	PauseResumeDownloadingOfPDLAsset=False
    If enablePauseToggle And assetDetails(3)<> "Paused" Then
		Set Res = EA.Debug.NavigateTo("PDL_PAUSE_DOWNLOAD")
		If Not Res.CommandSucceeded Then
			Set Res=IEX.LogComment("Failed to pause download",True,False,False,"12","RED")
		Else
			PauseResumeDownloadingOfPDLAsset=True
		End If
	End If
	
	If enablePauseToggle=False And (assetDetails(3) = "Paused" Or assetDetails(3) = "Queued") Then
		Set Res = EA.Debug.NavigateTo("PDL_PAUSE_DOWNLOAD")
		If Not Res.CommandSucceeded Then
			Set Res=IEX.LogComment("Failed to resume download",True,False,False,"12","RED")
		Else
			PauseResumeDownloadingOfPDLAsset=True
		End If
	End If
	Set Res = IEX.LogComment("Exiting Userlib: PauseResumeDownloadingOfPDLAsset",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: NavToPlannerPDLScreen
' Author: Gopalakrishna Bhat A
' Description: Navigates to the planner for PDL screen
' Arguments: Input: useSoftKey: True, if you want to use the hot key for navigation
' Returns: True/False depending on whether the navigation to planner was sucessful or not
'*****************************************************************************************************************************
Function NavToPlannerPDLScreen(useSoftKey)
	NavToPlannerPDLScreen=False

	Set Res = IEX.LogComment("Entering Userlib: NavToPlannerPDLScreen",True,False,False,"12","ORANGE")

	If useSoftKey Then
		Set Res = EA.DEBUG.Values("PDL_PLANNER_HOT_KEY",softKey)
		If softKey="NONE" Or softKey=Empty Then
			If FailStep("No soft key specified for this project.") Then Exit Function
			Set Res = IEX.LogComment("Exiting Userlib: NavToPlannerPDLScreen",True,False,False,"12","ORANGE")
			Exit Function
		End If
		
		Set Res = EA.Debug.SendIRCommand(softKey,"PDL_PLANNER",ScrollTime,EndTimeInput,StoreString)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to move to the planner") Then Exit Function
		Else
			NavToPlannerPDLScreen=True
		End If
	Else
		Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to navigate to full screen") Then Exit Function
		End If
		
		Set Res = EA.Debug.NavigateTo("PDL_PLANNER")
		If Not Res.CommandSucceeded Then
			Set Res = IEX.LogComment("Navigation to PDL planner failed",True,False,False,"12","Red")
		Else
			NavToPlannerPDLScreen=True
		End If
	End If
	Set Res = IEX.LogComment("Exiting Userlib: NavToPlannerPDLScreen",True,False,False,"12","ORANGE")
End Function


'*****************************************************************************************************************************
' Function: GetPDLAssetNameFromHighlightLog
' Author: Ajay P.V.
' Description: Gets the asset Name of asset from Asset Highlight log in PDL Setup
' Arguments: Input: Asset Highlight log
' Returns: The asset Name of the asset specified in the log
'*****************************************************************************************************************************
Function GetPDLAssetNameFromHighlightLog(logstring)
	Set Res = IEX.LogComment("Entering Userlib: GetPDLAssetNameFromHighlightLog",True,False,False,"12","ORANGE")
	GetPDLAssetNameFromHighlightLog=Trim(Split(Split(logstring,":")(1),"-")(0))
	Set Res = IEX.LogComment("Exiting Userlib: GetPDLAssetNameFromHighlightLog.Value Returned: " &GetPDLAssetNameFromHighlightLog,True,False,False,"12","ORANGE")
End Function


'*****************************************************************************************************************************
' Function: GetPDLAssetNameFromAssetDetails
' Author: Gopalakrishna Bhat A
' Description: Gets the asset Name of asset 'assetDeatils'
' Arguments: Input: assetDeatils: The information regarding the asset whose name needs to be got
' Returns: The asset Name of the asset specified by 'assetDeatils'
'*****************************************************************************************************************************
Function GetPDLAssetNameFromAssetDetails(assetDetails)
	Set Res = IEX.LogComment("Entering Userlib: GetPDLAssetNameFromAssetDetails",True,False,False,"12","ORANGE")
	GetPDLAssetNameFromAssetDetails=assetDetails(0)
	Set Res = IEX.LogComment("Exiting Userlib: GetPDLAssetNameFromAssetDetails",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: GetPDLAssetDurationFromAssetDetails
' Author: Gopalakrishna Bhat A
' Description: Gets the asset duration of asset 'assetDeatils'
' Arguments: Input: assetDeatils: The information regarding the asset whose duration needs to be got
' Returns: The asset duration of the asset specified by 'assetDeatils'
'*****************************************************************************************************************************
Function GetPDLAssetDurationFromAssetDetails(assetDetails)
	Set Res = IEX.LogComment("Entering Userlib: GetPDLAssetDurationFromAssetDetails",True,False,False,"12","ORANGE")
	GetPDLAssetDurationFromAssetDetails=assetDetails(1)
	Set Res = IEX.LogComment("Exiting Userlib: GetPDLAssetDurationFromAssetDetails",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: GetPDLAssetDownloadStatusFromAssetDetails
' Author: Gopalakrishna Bhat A
' Description: Gets the asset download status of asset 'assetDeatils'
' Arguments: Input: assetDeatils: The information regarding the asset whose download status needs to be got
' Returns: Values either "Queued"/"Downloading"/"Paused"/"Downloaded"
'*****************************************************************************************************************************
Function GetPDLAssetDownloadStatusFromAssetDetails(assetDetails)
	Set Res = IEX.LogComment("Entering Userlib: GetPDLAssetDownloadStatusFromAssetDetails",True,False,False,"12","ORANGE")
	Set Res = EA.DEBUG.Values("PDL_ASSET_DOWNLOAD_STATUS",status)
	dowmloadStatus=Split(Trim(Replace(Replace(status,"{"," "),"}"," ")),",")

	If assetDetails(3)="Queued" Then
		GetPDLAssetDownloadStatusFromAssetDetails=dowmloadStatus(0)
	End If
	If assetDetails(3)="Downloading" Then
		GetPDLAssetDownloadStatusFromAssetDetails=dowmloadStatus(1)
	End If
	If assetDetails(3)="Paused" Then
		GetPDLAssetDownloadStatusFromAssetDetails=dowmloadStatus(2)
	End If
	If assetDetails(3)="Downloaded" Then
		GetPDLAssetDownloadStatusFromAssetDetails=dowmloadStatus(3)
	End If

	Set Res = IEX.LogComment("Exiting Userlib: GetPDLAssetDownloadStatusFromAssetDetails",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: GetPDLAssetViewStatusFromAssetDetails
' Author: Gopalakrishna Bhat A
' Description: Gets the asset viewed status of asset 'assetDeatils'
' Arguments: Input: assetDeatils: The information regarding the asset whose viewed status needs to be got
' Returns: Values either "NotViewed"/"Viewed"
'*****************************************************************************************************************************
Function GetPDLAssetViewStatusFromAssetDetails(assetDetails)
	Set Res = IEX.LogComment("Entering Userlib: GetPDLAssetViewStatusFromAssetDetails",True,False,False,"12","ORANGE")
	Set Res = EA.DEBUG.Values("PDL_ASSET_VIEW_STATUS",status)
	viewStatus=Split(Trim(Replace(Replace(status,"{"," "),"}"," ")),",")

	If assetDetails(6)="Not Viewed" Then
		GetPDLAssetViewStatusFromAssetDetails=viewStatus(0)
	End If
	If assetDetails(6)="Viewed" Then
		GetPDLAssetViewStatusFromAssetDetails=viewStatus(1)
	End If
	Set Res = IEX.LogComment("Exiting Userlib: GetPDLAssetViewStatusFromAssetDetails",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: GetPDLAssetLockStatusFromAssetDetails
' Author: Gopalakrishna Bhat A
' Description: Gets the asset locked status of asset 'assetDeatils'
' Arguments: Input: assetDeatils: The information regarding the asset whose locked status is needed
' Returns: Values either "Locked"/"Unlocked"
'*****************************************************************************************************************************
Function GetPDLAssetLockStatusFromAssetDetails(assetDetails)
	Set Res = IEX.LogComment("Entering Userlib: GetPDLAssetLockStatusFromAssetDetails",True,False,False,"12","ORANGE")
	Set Res = EA.DEBUG.Values("PDL_ASSET_LOCKED_STATUS",status)
	lockStatus=Split(Trim(Replace(Replace(status,"{"," "),"}"," ")),",")

	If assetDetails(5)="Unlocked" Then
		GetPDLAssetLockStatusFromAssetDetails=lockStatus(1)
	End If
	If assetDetails(5)="Locked" Then
		GetPDLAssetLockStatusFromAssetDetails=lockStatus(0)
	End If
	Set Res = IEX.LogComment("Exiting Userlib: GetPDLAssetLockStatusFromAssetDetails",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: GetPDLAssetDownloadPercentFromAssetDetails
' Author: Gopalakrishna Bhat A
' Description: Gets the asset download percentage of asset 'assetDeatils'
' Arguments: Input: assetDeatils: The information regarding the asset whose downloaded percentage needs to be got
' Returns: The asset downloaded percent of the asset specified by 'assetDeatils'
'*****************************************************************************************************************************
Function GetPDLAssetDownloadPercentFromAssetDetails(assetDetails)
	Set Res = IEX.LogComment("Entering Userlib: GetPDLAssetDownloadPercentFromAssetDetails",True,False,False,"12","ORANGE")
	GetPDLAssetDownloadPercentFromAssetDetails=Trim(Replace(assetDetails(4),"%"," "))
	Set Res = IEX.LogComment("Exiting Userlib: GetPDLAssetDownloadPercentFromAssetDetails",True,False,False,"12","ORANGE")
End Function


'*****************************************************************************************************************************
' Function: EmptyPDLPlanner
' Author: Gopalakrishna Bhat A
' Description: Deletes all the assets listed in the PDL  planner
' Arguments: Input: Nome
' Returns: True if emptying the planner is successful
'*****************************************************************************************************************************
Function EmptyPDLPlanner()
	Set Res = IEX.LogComment("Entering Userlib: EmptyPDLPlanner",True,False,False,"12","ORANGE")
	
	maxItemsCount=20
	itemsInPlanner=20
	itemPresentFlag=False
	EmptyPDLPlanner=False
	Set Res = EA.DEBUG.Values("DELETE_PVR_EVENTS",deleteAssets)
	
	For i=0 To maxItemsCount
		itemPresentFlag=False
		
		If itemsInPlanner=0 Then 
			Exit For
		End If
		
		Set Res = EA.Debug.SendIRCommand(deleteAssets,"",StartTimeInput,EndTimeInput,StoreString,10.00000)
		'For unlocked assets you get the delete confirmation popup
		Set Res = EA.Debug.FindTrace("PDL_ASSET_DELETE_POPUP",StartTimeInput,10.00000,StoreString) 
		If Res.CommandSucceeded Then
			itemPresentFlag=True
			Set Res = EA.Debug.NavigateTo("ACCEPT_DELETE_POPUP") 
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to delete the event") Then Exit Function
				pass = False
			End If
		Else
			'Locked assets gives a popup asking for pin			
			Set Res = EA.Debug.FindTrace("LOCKED_RECORDED_EVENT_DELETE_POPUP",StartTimeInput,5.00000,StoreString) 
			If Res.CommandSucceeded Then
				itemPresentFlag=True
				Set Res = EA.Debug.NavigateTo("PIN_ENTER") 
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to delete the event after entering pin") Then Exit Function
					pass = False
				End If
			End If
		End If
		
		'If there was an item when pressing the the delete key then you should get the updated items in the planner
		If itemPresentFlag=True Then
			Set Res = EA.Debug.FindTrace("PLANNER_SIZE",StartTimeInput,20.00000,StoreString) 
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to get number of items in planner") Then Exit Function
				itemsInPlanner=0
			Else
				itemsInPlanner=NumItemsInPlanner(StoreString)
				If itemsInPlanner=0 Then
					EmptyPDLPlanner=True
				End If
			End If
		Else
			'This iteration of pressing the delete key did not give any popup means that the planner is empty
			itemsInPlanner=0
			EmptyPDLPlanner=True
		End If		
	Next
	
	Set Res = IEX.LogComment("Exiting Userlib: EmptyPDLPlanner",True,False,False,"12","ORANGE")
End Function


Function fetchCharByChar(assetName)
		Dim a(20)
		For i = 1 To Len(assetName)
			'Get each character from the asset name by using the following function
			character = Mid(assetName,i,1)

			'Fetch the values for each character from the ini file. E.g., For C = 2_3
			Set Res = ea.Debug.Values(character,a(i))
			Set Res  = IEX.LogComment("Asset Character is "&character&"--->"&a(i),True,False,False,"12","ORANGE")

		Next
	fetchCharByChar = a
End Function

Function sendIRinLoopForAssetName(arrayOfChar)
		Dim b

		'split the value 2_3 as 2 and 3. Here 2 is key to send and 3 is number of times
		b = Split(arrayOfChar,"_",-1)
		IrKey = b(0)
		noOftimesIR = b(1)
		For j = 1 To CInt(b(1))
			setOfchar = b(0)
			charToSearch = charToSearch + setOfchar
		Next
		sendIRinLoopForAssetName = charToSearch
End Function

'*****************************************************************************************************************************
' Function: PlayBackPDLAssetFromPlanner
' Author: Gopalakrishna Bhat A
' Description: Plays a PDL asset from the PDL planner
' Arguments: Input: watchFromStart: True, if the asset has to be played from the start otherwise false
' Returns: True on successful start of playback else False
'Prerequisite: Hightlight the asset to be played
'*****************************************************************************************************************************
Function PlayBackPDLAssetFromPlanner(watchFromStart)

	PlayBackPDLAssetFromPlanner=False
	If watchFromStart Then
		Set Res = EA.Debug.NavigateTo("PDL_PLAYBACK_ASSET_FROM_START") 
		If Not Res.CommandSucceeded Then
			Set Res = IEX.LogComment("Failed to playback a PDL asset from the begining",True,False,False,"12","Red")
		Else
			PlayBackPDLAssetFromPlanner=True
		End If
	Else
		Set Res = EA.Debug.NavigateTo("PDL_RESUME_PLAYBACK") 
		If Not Res.CommandSucceeded Then
			Set Res = IEX.LogComment("Failed to resume playback of PDL asset from the begining",True,False,False,"12","Red")
		Else
			PlayBackPDLAssetFromPlanner=True
		End If
	End If
End Function

'*****************************************************************************************************************************
' Function: DeletePDLAssetFromPlanner
' Author: Gopalakrishna Bhat A
' Description: Delete a PDL asset from the PDL planner
' Arguments: Input: None
' Returns: True on successful deletion else False
'Prerequisite: Hightlight the asset to be deleted
'*****************************************************************************************************************************
Function DeletePDLAssetFromPlanner()
	Set Res = IEX.LogComment("Entering Userlib: EmptyPDLPlanner",True,False,False,"12","ORANGE")
	Set Res = EA.DEBUG.Values("DELETE_PVR_EVENTS",deleteAssets)
	DeletePDLAssetFromPlanner=False
	
	Set Res = EA.Debug.SendIRCommand(deleteAssets,"",StartTimeInput,EndTimeInput,StoreString,10.00000)
	'For unlocked assets you get the delete confirmation popup
	Set Res = EA.Debug.FindTrace("PDL_ASSET_DELETE_POPUP",StartTimeInput,10.00000,StoreString) 
	If Res.CommandSucceeded Then
		Set Res = EA.Debug.NavigateTo("ACCEPT_DELETE_POPUP") 
		If Not Res.CommandSucceeded Then
			Set Res = IEX.LogComment("Failed to delete the event",True,False,False,"12","Red")
		Else
			DeletePDLAssetFromPlanner=True
		End If
	Else
		'Locked assets gives a popup asking for pin			
		Set Res = EA.Debug.FindTrace("LOCKED_RECORDED_EVENT_DELETE_POPUP",StartTimeInput,5.00000,StoreString) 
		If Res.CommandSucceeded Then
			Set Res = EA.Debug.NavigateTo("PIN_ENTER") 
			If Not Res.CommandSucceeded Then
				Set Res = IEX.LogComment("Failed to delete the event",True,False,False,"12","Red")
			Else
				DeletePDLAssetFromPlanner=True
			End If
		End If
	End If
	
	Set Res = IEX.LogComment("Exiting Userlib: EmptyPDLPlanner",True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: PDLAssetDetailsFromHighlight
' Author: Gopalakrishna Bhat A
' Description: This function gets the various details of the asset in the PDL planner
' Arguments: Input: LogString : Asset highlighted log in PDL planner
' 			 Output: An array of strings 'assetDetails' containing asset details
' 					assetDetails(0)---> Asset Name
'					assetDetails(1)---> Duration
'					assetDetails(2)---> Expiry date
'					assetDetails(3)---> Download Status: <downloading/downloaded/Queued/Paused>
' 					assetDetails(4)---> Percentage:<% of download>
' 					assetDetails(5)---> Locked Status: <locked/unlocked>
' 					assetDetails(6)---> View Status: <Viewed/not Viewed>
' Returns: Empty
'*****************************************************************************************************************************
Function PDLAssetDetailsFromHighlight(LogString,assetDetails)
	
	PDLAssetDetailsFromHighlight = False
    Dim tempArray(6)
	For i=0 To UBound(tempArray)
	    tempArray(i)=Empty
	Next
	
	assetDetails=tempArray

	assetDetails(0)=Trim(Split(Trim(Split(LogString,"Asset Name :")(1)),",")(0))
	assetDetails(1)=Trim(Split(Trim(Split(LogString,"Duration :")(1)),",")(0))
	'assetDetails(2)=Trim(Split(Trim(Split(LogString,"Expiry date :")(1)),",")(0))
	assetDetails(3)=Trim(Split(Trim(Split(LogString,"Download Status :")(1)),",")(0))
	assetDetails(4)=Trim(Split(Trim(Split(LogString,"Percentage :")(1)),",")(0))
	assetDetails(5)=Trim(Split(Trim(Split(LogString,"Locked Status :")(1)),",")(0))
	assetDetails(6)=Trim(Split(Trim(Split(LogString,"View Status :")(1)),"-")(0))
	
	PDLAssetDetailsFromHighlight = True
End Function

'*****************************************************************************************************************************
' Function: DateDiffIEXTimeFormat
' Author: Gopalakrishna Bhat A
' Description: Gives the time difference between two IEX server timestamps
' Arguments: Input: fromDate, toDate: The two timestamps whose difference we need
' Returns: Difference between the two IEX server timestamps supplied
'*****************************************************************************************************************************
Function DateDiffIEXTimeFormat(fromDate,toDate)
	MyTime1=Split(Trim(Split(fromDate)(1)),".")(0)

	str1=Trim(Split(fromDate)(2))
	MyDate1=Left(str1,2) & "-" & Right(str1,3)

	MyTime2=Split(Trim(Split(toDate)(1)),".")(0)

	str2=Trim(Split(toDate)(2))
	MyDate2=Left(str2,2) & "-" & Right(str2,3)

	DateDiffIEXTimeFormat=DateDiff("s", MyTime1 & " " & MyDate1 , MyTime2 & " " & MyDate2)
End Function

'*****************************************************************************************************************************
' Function: NavToPDLAssetInPlanner
' Author: Gopalakrishna Bhat A
' Description: Highlights the asset in the PDL planner
' Arguments: Input: assetName:The name of the asset that we need the details of
' Returns: True/False depending if the asset 'assetName' was found in the planner or not
' Pre-requisite: We need to be in the VOD/PDL planner
'*****************************************************************************************************************************
Function NavToPDLAssetInPlanner(assetName)
	'Move to top of planner because of the nature of how the logs for event come
	Dim maxPlannerItemCount
	'The count is set to 10 so as to prevent an infinite loop
	maxPlannerItemCount=10
	previousAssetName=Empty
	currentAssetName=Empty
	NavToPDLAssetInPlanner=False
	
	Set Res = IEX.LogComment("Entering Userlib: NavToPDLAssetInPlanner: Args: assetName:" & assetName,True,False,False,"12","ORANGE")
	 
	Set Res = EA.DEBUG.Values("SCROLL_DOWN_ON_PLANNER",scrollDownPlanner)
	Set Res = EA.DEBUG.Values("SCROLL_UP_ON_PLANNER",scrollUpPlanner)
	Set Res = EA.Debug.Values("BACK_UP_KEY",backKey) 
	
	'This piece of code is used so as to get the asset information(because of how the logs come)
	Set Res = EA.Debug.SendIRCommand("SELECT","PDL_EVENT_INFO_PLANNER",ScrollTime,EndTimeInput,StoreString,5.0000)
	If Not Res.CommandSucceeded Then
		'Failure due to planner being empty
		Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetInPlanner, Return Value: " & NavToPDLAssetInPlanner,True,False,False,"12","ORANGE")
		Exit Function
	Else
		Set Res = EA.Debug.SendIRCommand(backKey,"PDL_GENERIC_PLANNER_EVENTS",ScrollTime,EndTimeInput,StoreString,5.0000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to move to planner from Event info screen") Then Exit Function
			Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetInPlanner, Return Value: " & NavToPDLAssetInPlanner,True,False,False,"12","ORANGE")
		Else
			previousAssetName=Trim(Split(Trim(Split(StoreString,"Asset Name :")(1)),",")(0))
		End If
	End If
	 
	For i=0 To maxPlannerItemCount 
		Set Res = EA.Debug.SendIRCommand(scrollUpPlanner,"PDL_GENERIC_PLANNER_EVENTS",ScrollTime,EndTimeInput,StoreString,5.0000)
		If Not Res.CommandSucceeded Then
			'There are two reasons for scroll failure; already at top of planner/the scrolling actually failed due to a genuine bug
			
			Set Res = EA.Debug.SendIRCommand("SELECT","PDL_EVENT_INFO_PLANNER",ScrollTime,EndTimeInput,StoreString,5.0000)
			If Not Res.CommandSucceeded Then
				'Failure due to planner being empty
				Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetInPlanner, Return Value: " & NavToPDLAssetInPlanner,True,False,False,"12","ORANGE")
				Exit Function
			Else
				Set Res = EA.Debug.SendIRCommand(backKey,"PDL_GENERIC_PLANNER_EVENTS",ScrollTime,EndTimeInput,StoreString,5.0000)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to move to planner from Event info screen") Then Exit Function
					Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetInPlanner, Return Value: " & NavToPDLAssetInPlanner,True,False,False,"12","ORANGE")
					Exit Function
				End If
			End If
		End If
		
		currentAssetName=Trim(Split(Trim(Split(StoreString,"Asset Name :")(1)),",")(0))
		
		If previousAssetName=currentAssetName Then
		    Exit For
		End If
		previousAssetName=currentAssetName
	Next
 
	For i=0 To maxPlannerItemCount 
		If assetName=currentAssetName Then
		    Exit For
		End If
		
		Set Res = EA.Debug.SendIRCommand(scrollDownPlanner,"PDL_GENERIC_PLANNER_EVENTS",ScrollTime,EndTimeInput,StoreString,5.0000)
		If Not Res.CommandSucceeded Then
			'There are two reasons for scroll failure; already at bottom of planner/the scrolling actually failed due to a genuine bug
			
			Set Res = EA.Debug.SendIRCommand("SELECT","PDL_EVENT_INFO_PLANNER",ScrollTime,EndTimeInput,StoreString,5.0000)
			If Not Res.CommandSucceeded Then
				'Failure due to planner being empty
				Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetInPlanner, Return Value: " & NavToPDLAssetInPlanner,True,False,False,"12","ORANGE")
				Exit Function
			Else
				Set Res = EA.Debug.SendIRCommand(backKey,"PDL_GENERIC_PLANNER_EVENTS",ScrollTime,EndTimeInput,StoreString,5.0000)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to move to planner from Event info screen") Then Exit Function
					Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetInPlanner, Return Value: " & NavToPDLAssetInPlanner,True,False,False,"12","ORANGE")
				End If
			End If
		End If
		currentAssetName=Trim(Split(Trim(Split(StoreString,"Asset Name :")(1)),",")(0))
		
		If previousAssetName=currentAssetName Then
			Set Res = IEX.LogComment("Failed to find the item in planner",True,False,False,"12","RED")
			Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetInPlanner, Return Value: " & NavToPDLAssetInPlanner,True,False,False,"12","ORANGE")
		    Exit Function
		End If
		previousAssetName=currentAssetName
	Next 
	
	NavToPDLAssetInPlanner=True
	Set Res = IEX.LogComment("Exiting Userlib: NavToPDLAssetInPlanner, Return Value: " & NavToPDLAssetInPlanner,True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: PDL_SetViewMode
' Author: Santosh Kumar D
' Description: Gives the series name for the series that was booked. Call this function from full screen or absolute screen
' Arguments: Input: PDLPlaybackMode, It can take the following three modes "AUTOMATIC","MANUAL","REMINDER","DEFAULT"
' Returns: Returns True/False depending on the success or failure of the setting
'*****************************************************************************************************************************
Function PDL_SetViewMode(PDLPlaybackMode)
	Set Res = IEX.LogComment("Entering Userlib: PDL_SetViewMode-Args : PDLPlaybackMode " & PDLPlaybackMode ,True,False,False,"12","ORANGE")
     PDL_SetViewMode=False
	Set res=IEX.SendToIex("GET_DATE_AND_TIME")
	PDLPlannerTimeStamp=res.ResponseString
	

Set Res = EA.DEBUG.Values("KEY_SAVE_CHANGES",saveKey)
Set Res = EA.DEBUG.Values("PDL_OPTIONS_SETUP",NumOfStepsInPDLSetup)

	Set Res = EA.Debug.NavigateTo("PDL_SETUP")
	If Not Res.CommandSucceeded Then
		PDL_SetViewMode=False
		If FailStep("Failed to move to PDL setup screen") Then Exit Function
	End If

If PDLPlaybackMode="AUTOMATIC" Then
	status=SetMenuOptions("PDL_OPTION_WATCH","PDL_SETUP_WATCH_ONENTRY",NumOfStepsInPDLSetup,PDLPlannerTimeStamp)

	If status=2 Then
		Set Res = EA.Debug.SendIRCommand(saveKey,"PDL_SETUP_WATCH_ONEXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			PDL_SetViewMode=False
			If FailStep("Failed to set PDL setup option to AUTOMATIC PLAY BACK") Then Exit Function
			pass=False
		Else
			PDL_SetViewMode=True
		End If
	Else
		PDL_SetViewMode=True
	End If
	Exit Function
End If

If PDLPlaybackMode="MANUAL" Or PDLPlaybackMode="DEFAULT" Then
	status=SetMenuOptions("PDL_OPTION_DOWNLOAD","PDL_SETUP_DOWNLOAD_ONENTRY",NumOfStepsInPDLSetup,PDLPlannerTimeStamp)

	If status=2 Then
		Set Res = EA.Debug.SendIRCommand(saveKey,"PDL_SETUP_DOWNLOAD_ONEXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			PDL_SetViewMode=False
			If FailStep("Failed to set PDL setup option to MANUAL/DEFAULT") Then Exit Function
			pass=False
		Else
			PDL_SetViewMode=True			
		End If
	Else
		PDL_SetViewMode=True
	End If
	Exit Function
End If

If PDLPlaybackMode="REMINDER" Then
	status=SetMenuOptions("PDL_OPTION_REMINDTOPLAY","PDL_SETUP_REMINDTOPLAY_ONENTRY",NumOfStepsInPDLSetup,PDLPlannerTimeStamp)

	If status=2 Then
		Set Res = EA.Debug.SendIRCommand(saveKey,"PDL_SETUP_REMINDTOPLAY_ONEXIT",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			PDL_SetViewMode=False
			If FailStep("Failed to set PDL setup option to REMINDER") Then Exit Function
			pass=False
		Else
			PDL_SetViewMode=True
		End If
	Else
		PDL_SetViewMode=True
	End If
	Exit Function
End If

	Set Res = IEX.LogComment("Exiting Userlib: PDL_SetViewMode- Return Value= " & PDL_SetViewMode,True,False,False,"12","ORANGE")
End Function

'[IEX]-CAFE-Search - Total results : 1
Function GetPDLSearchResultsNumber(LogString)
	Temp=Trim(Split(LogString,"results :")(1))
	GetPDLSearchResultsNumber=CInt(Trim(Split(Temp,"-")(0)))
End Function

'*****************************************************************************************************************************
' Function: PDL_HighlightEventInfoAction
' Author: Pooja N
' Description: Checks for the options available for a downloading/downloaded/queued asset
' Prerequisite: Should be in PDL Planner
' Arguments: Input: Action( It can take LOCK, DELETE, RESUME, WATCH, START actions)
' Returns: Returns True/False depending on whether the option is present or not
'*****************************************************************************************************************************
Function PDL_HighlightEventInfoAction ( Action )

	Set Res = IEX.LogComment("Entering Userlib: PDL_HighlightEventInfoAction : Action -  "& Action,True,False,False,"12","ORANGE")
 
	flag= True
	Set Res = EA.Debug.Values("OK_KEY",selectKey)
	Set Res = EA.Debug.Values("BACK_KEY",BackKey)
	Set Res = EA.Debug.Values("MAX_SYNOPSIS_ACTIONS",maxSynopsisActions)
	
	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	EventInfoEntryTime = Res.ResponseString
	
	Set Res = EA.DEBUG.SendIRCommand(selectKey)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to send select key") Then Exit Function
		flag = False
	Else
		Set Res = EA.Debug.FindTrace("PDL_PLANNER_EVENT_INFO_"+Action+"_HIGHLIGHT",EventInfoEntryTime,2.00000,CurrentHighlightLog)
		If Not Res.CommandSucceeded Then
			flag = False
			
			For i = 1 To maxSynopsisActions
				Set Res = EA.DEBUG.SendIRCommand("SELECT_DOWN","PDL_PLANNER_EVENT_INFO_"+Action+"_HIGHLIGHT",StartTimeInput,EndTimeInput,StoreString,5.00000) 
				If Res.CommandSucceeded Then
					flag = True
					Exit For
				End If
			Next
			
			If flag = False Then
				Set Res = IEX.LogComment("Navigation to " & Action & "failed ",True,False,False,"12","RED")
			End If	
			
		End If
	End If	
	
	PDL_HighlightEventInfoAction = flag
	Set Res = IEX.LogComment("Exiting Userlib: PDL_HighlightEventInfoAction : Return -  "& PDL_HighlightEventInfoAction,True,False,False,"12","ORANGE")
	
End Function

'***************************************************************************
'PDL ONLY SECTION ENDS
'***************************************************************************

'*****************************************************************************************************************************
' Function: CheckAndFixStandby
' Author: Bharath Pai
' Description: Checks whether the STB is in Standby;if yes,then tries to get it out of Standby.
' Arguments: Nil
' Returns: Returns True if the STB is already out of Standby or gets it succesfully out of Standby,
'          false otherwise.
' Prereq: The function must be called from fullscreen
'*****************************************************************************************************************************
Function CheckAndFixStandby()
	
	Set Res = IEX.LogComment("Entering Userlib: CheckAndFixStandby",True,False,False,"12","ORANGE")
	
	CheckAndFixStandby = True
	
'Navigate to guide
	Set Res = EA.DEBUG.NavigateTo("GUIDE_FROM_FULLSCREEN")
	If Not Res.CommandSucceeded Then
				
'Bring the STB out of Standby
		Set Res = EA.Debug.SendIRCommand("ON_OFF","STANDBY_OUT",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
		
'Failed to bring STB out of Standby
			If FailStep("Failed to bring STB out of Standby") Then Exit Function
			CheckAndFixStandby = False
			
		Else

'STB out of Standby,navigate to guide
			Set Res = EA.DEBUG.NavigateTo("GUIDE_FROM_FULLSCREEN")
			If Not Res.CommandSucceeded Then
			
'Failed to navigate to guide
				If FailStep("Failed to navigate to guide") Then Exit Function
				CheckAndFixStandby = False
				
			End If
			
		End If

	End If
	
'Navigate to fullscreen
	Set Res = EA.DEBUG.NavigateTo("FULLSCREEN_NAVIGATION")
	If Not Res.CommandSucceeded Then

		If FailStep("Navigation to Full Screen Failed") Then Exit Function

	End If
	
	Set Res = IEX.LogComment("Exiting Userlib: CheckAndFixStandby : Return -  " & CheckAndFixStandby,True,False,False,"12","ORANGE")
	
End Function

'*****************************************************************************************************************************
' Function: CheckFor2SRRecordStop
' Author: Bharath Pai
' Description: Checks for Record Stop of 2SR and returns the services in the order which stopped first
' Arguments: FirstRecordStartTime,waitTimeToCompleteRecording,FirstServiceLabel,SecondServiceLabel
' Returns: True if operation is successful,false otherwise.
' Prereq: The function must be called after 2SR recording is done
'*****************************************************************************************************************************
Function CheckFor2SRRecordStop(FirstRecordStartTime,waitTimeToCompleteRecording,FirstServiceLabel,SecondServiceLabel)

	Set Res = IEX.LogComment("Entering Userlib: CheckFor2SRRecordStop , Args :- FirstRecordStartTime - " & FirstRecordStartTime & " waitTimeToCompleteRecording - " & waitTimeToCompleteRecording & " FirstServiceLabel - " & FirstServiceLabel & " SecondServiceLabel - " & SecondServiceLabel,True,False,False,"12","ORANGE")
	
	CheckFor2SRRecordStop = True
	
'Wait until recording is complete
	Set Res = EA.Debug.FindTrace("RECORD_STOPPED_"+FirstServiceLabel,FirstRecordStartTime,waitTimeToCompleteRecording,Recording1)
	If Not Res.CommandSucceeded Then

		If FailStep("Failed to check stop of recording on service " & FirstServiceLabel) Then Exit Function
		CheckFor2SRRecordStop = False
		
	Else
	
		Set Res = IEX.LogComment("Recording stopped successfully for service " & FirstServiceLabel,True,False,False,"12","BLUE")
		
	End If
	
	Set Res = EA.Debug.FindTrace("RECORD_STOPPED_"+SecondServiceLabel,FirstRecordStartTime,waitTimeToCompleteRecording,Recording2)
	If Not Res.CommandSucceeded Then
	
		If FailStep("Failed to check stop of recording on service " & SecondServiceLabel) Then Exit Function
		CheckFor2SRRecordStop = False
		
	Else
	
		Set Res = IEX.LogComment("Recording stopped successfully for service " & SecondServiceLabel,True,False,False,"12","BLUE")
		
	End If
	
	Set Res = IEX.LogComment("Exiting Userlib: CheckFor2SRRecordStop : Return -  " & CheckFor2SRRecordStop,True,False,False,"12","ORANGE")
	
End Function

'*****************************************************************************************************************************
' Function: ScrollServicesOnProgBanner
' Author: Bharath Pai
' Description: Scrolls on to the required service on Program Banner,given the base service and target service to be scrolled to
' Arguments: TargetPos - posOnList of the Service currently tuned to
'			 BasePos - posOnList of the Service to be scrolled to on PF Banner
'			 ServiceID - Service ID of the Service to be scrolled to
' Returns: True if it has scrolled to the required service,false otherwise.
' Prereq: The function must be called after Program Banner is up.
'*****************************************************************************************************************************
Function  ScrollServicesOnProgBanner(TargetPos,BasePos,ServiceID)

	Set Res = IEX.LogComment("Entering Userlib: ScrollServicesOnProgBanner , Args :- TargetPos - " & TargetPos & " BasePos - " & BasePos & " ServiceID - " & ServiceID,True,False,False,"12","ORANGE")
	
	ScrollServicesOnProgBanner = False
	
'Key to scroll to the next service
	Set Res = EA.Debug.Values("SCROLL_ON_BANNER_NEXT_SERVICE",ScrollonPFNextKey)

'Key to scroll to the previous service
	Set Res = EA.Debug.Values("SCROLL_ON_BANNER_PREVIOUS_SERVICE",ScrollonPFPreviousKey)
	
	ForwardScrollRequired = CInt(TargetPos) - CInt(BasePos)

'Scroll to the required service on PF banner
	For Index = 1 To Abs(ForwardScrollRequired)

		Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
		ScrollStartTime = Res.ResponseString

		If ForwardScrollRequired > 0 Then
		
			Set Res = EA.DEBUG.SendIRCommand(ScrollonPFNextKey)
			
		Else
		
			Set Res = EA.DEBUG.SendIRCommand(ScrollonPFPreviousKey)
			
		End If
		
		If Res.CommandSucceeded Then

			Set Res = EA.DEBUG.FindTrace("PF_BANNER_CH_"+ServiceID,ScrollStartTime,0.00000)
			If Res.CommandSucceeded Then

				Set Res = IEX.LogComment("Scrolled to service " & ServiceID,True,False,False,"12","BLUE")
				ScrollServicesOnProgBanner = True
				Exit For

			End If

		End If

	Next
	
	Set Res = IEX.LogComment("Exiting Userlib: ScrollServicesOnProgBanner : Return -  " & ScrollServicesOnProgBanner,True,False,False,"12","ORANGE")
	
End Function
'**********************************************************************************************************************************************************************************
'**************************************************************************************
' Function to ethernetUp and down
'************************************************************************************
' Author: Usha S
' Function Name: EthernetUpDown
' Pre-Req : Need to put 2 config files <NetworkUPFile.txt> and <NetworkDownFile.txt> in the \ProgramFiles\IEX\IEX_<Server>\ directory
  ' These two files contains the commands for ethernet UP and Down
' Description: This function can be used to do ethernet up and down
' Arguments: Input: <NetworkOption> it may be UP/DOWN			  
' Returns: Returns True/False depending on the success or failure of the ethernet connection
'************************************************************************************
             
Function EthernetUpDown(NetworkOption)
		 Set Res = IEX.LogComment("Entering Userlib: EthernetUpDown",True,False,False,"12","ORANGE")

                NetworkOption = UCase(NetworkOption)
                Set Res = IEX.LogComment("Network option is - "&NetworkOption,True,False,False,"12","BLUE")
                If NetworkOption = "UP" Or NetworkOption = "DOWN" Then

                                networkFilePath =  IniFilePath+"Network"+NetworkOption+"File.txt"

                                Set Res = EA.Debug.epgFlash(networkFilePath)
                                If Not Res.CommandSucceeded Then
                                                If FailStep("Failed to enter the ethernet command!!") Then Exit Function
                                                EthernetUpDown = False
                                Else
                                                Set Res = IEX.Wait(5)
                                                EthernetUpDown = True
                                End If
                Else
                                Set Res = IEX.LogComment("Please Enter the valid network options UP/DOWN",True,False,False,"12","RED")
                End If
          Set Res = IEX.LogComment("Exiting Userlib:EthernetUpDown",True,False,False,"12","ORANGE")

End Function
'**********************************************************************************************************************************************************************************

Function returnSecondsFromSTBTime(STBTime)
	 Set Res = IEX.LogComment("Entering Userlib: returnSecondsFromSTBTime",True,False,False,"12","ORANGE")
	 Set Res = IEX.LogComment("Value of STB time is - "&STBTime,True,False,False,"12","ORANGE")

		Dim strHours
        Dim strMinutes
        Dim strSeconds
		Dim ReturnSeconds

        'Dim arrTime(3)

        arrTime = Split(STBTime,":")

        strHours = arrTime(0)
        strMinutes = arrTime(1)
        strSeconds = arrTime(2)

        ReturnSeconds = CLng(strHours) * 60 * 60
        ReturnSeconds = ReturnSeconds + CLng(strMinutes) * 60
        ReturnSeconds = ReturnSeconds + CLng(strSeconds)

        returnSecondsFromSTBTime = ReturnSeconds

   Set Res = IEX.LogComment("Exiting Userlib:returnSecondsFromSTBTime",True,False,False,"12","ORANGE")

End Function
'**********************************************************************************************************************************************************************************

'*****************************************************************************************************************************
' Function		: Mark_or_Unmark_Services_In_List
' Author		: Bharath Pai
' Description	: This UserLib function marks (or unmarks) based on the position of list of services in a list.
'				  Multiple services can be marked (or unmarked).
' Arguments		: 
'				  Pos_On_List_Array - Array which contains the positions of the services which will be marked as favourites
'				  To_be_Marked - Flag which decides whether the functions are to be marked or unmarked
'				  List_Name - Name of the list (whether Favourites,blocked list etc)
' Returns		: True if marking operation is successful,false otherwise
' Prereq		: The function must be called from the screen in which list is present
'*****************************************************************************************************************************
Function Mark_or_Unmark_Services_In_List(Pos_On_List_Array,To_be_Marked,List_Name)

	Set Res = IEX.LogComment("Entering Userlib Function : Mark_or_Unmark_Services_In_List , Args :- To_be_Marked - " & To_be_Marked & " ,List_Name - " & List_Name,True,False,False,"12","ORANGE")

	Mark_or_Unmark_Services_In_List = True
	
	Save_Required = False
	
	ReDim On_Highlight_Time(0)
	
	Max_Array_Index = UBound(Pos_On_List_Array)
	
'Get the key used to Mark or unmark favourites
	Set Res = EA.Debug.Values("MARK_UNMARK_KEY",Mark_Unmark_Fav_key)
	
'Check whether we are marking or unmarking
	If To_be_Marked = True Then
	
		Action_To_Be_taken = "mark"
		
	Else
	
		Action_To_Be_taken = "unmark"
		
	End If
	
'Check which log needs to be checked
	Select Case List_Name
	
	Case "FAVOURITE"
		
		Screen_Navigation = "EDIT_FAVOURITES"
		If To_be_Marked = True Then
		
			Mark_or_Unmark_Log = "MARK_ON_FAV"
			On_Highlight_Log = "UNFAVOURITE_ON_HIGHLIGHT"
			
		Else
		
			Mark_or_Unmark_Log = "UNMARK_ON_FAV"
			On_Highlight_Log = "FAVOURITE_ON_HIGHLIGHT"
			
		End If
		Save_Changes_Navigation = "SAVE_FAVOURITES"
		
	Case "BLOCKED"
		
		Screen_Navigation = "BLOCKED_CHANNELS"
		If To_be_Marked = True Then
		
			Mark_or_Unmark_Log = "MARK_BLOCKED"
			On_Highlight_Log = "ON_HIGHLIGHT_NOT_BLOCKED"
			
		Else
		
			Mark_or_Unmark_Log = "MARK_UNBLOCKED"
			On_Highlight_Log = "ON_HIGHLIGHT_BLOCKED"
			
		End If
		Save_Changes_Navigation = "UPDATE_BLOCKED_CHANNELS_LIST"
		
	Case Else
	
		If FailStep("Invalid list passed!") Then Exit Function
		Mark_or_Unmark_Services_In_List = False
		
	End Select
	
	If Mark_or_Unmark_Services_In_List = True Then
	
'Navigate to the required screen
		Set Res = EA.Debug.NavigateTo(Screen_Navigation)
		If Not Res.CommandSucceeded Then
			
			If FailStep("Failed to navigate to the service list screen of " & List_Name) Then Exit Function
			pass = False
			
		Else
		
'Scroll to the required first service
			If Scroll_On_List(Pos_On_List_Array(0),1,List_Name,On_Highlight_Time) = False Then
			
				If FailStep("Failed to scroll to the first service!") Then Exit Function
				Mark_or_Unmark_Services_In_List = False
				
			Else
			
'Mark (or unmark) service after checking whether it is marked or unmarked
				Set Res = EA.Debug.FindTrace(On_Highlight_Log,On_Highlight_Time(0),0.00000)
				If Res.CommandSucceeded Then

					Set Res = EA.Debug.SendIRCommand(Mark_Unmark_Fav_key,Mark_or_Unmark_Log)
					If Not Res.CommandSucceeded Then

						If FailStep("Failed to " & Action_To_Be_taken & " first service as favourite!!") Then Exit Function
						Mark_or_Unmark_Services_In_List = False
						
					Else
					
						Save_Required = True
						
					End If
					
				Else
				
					Set Res = IEX.LogComment("First service is already " & Action_To_Be_taken & "ed!",True,False,False,"12","BLUE")
					
				End If
				
				If Max_Array_Index > 0 Then
				
					For Index = 1 to Max_Array_Index
					
'Scroll to the required service
						If Scroll_On_List(Pos_On_List_Array(Index),Pos_On_List_Array(Index - 1),List_Name,On_Highlight_Time) = False Then
						
							If FailStep("Failed to scroll to the " & (Index + 1) & " service!") Then Exit Function
							Mark_or_Unmark_Services_In_List = False
							
						Else
						
'Mark (or unmark) service after checking whether it is marked or unmarked					
							Set Res = EA.Debug.FindTrace(On_Highlight_Log,On_Highlight_Time(0),0.00000)
							If Res.CommandSucceeded Then

								Set Res = EA.Debug.SendIRCommand(Mark_Unmark_Fav_key,Mark_or_Unmark_Log)
								If Not Res.CommandSucceeded Then

									If FailStep("Failed to " & Action_To_Be_taken & " service " & (Index + 1) & " as favourite!!") Then Exit Function
									Mark_or_Unmark_Services_In_List = False
									
								Else
					
									Save_Required = True
						
								End If
								
							Else
							
								Set Res = IEX.LogComment("Service " & (Index + 1) & " is already " & Action_To_Be_taken & "ed!",True,False,False,"12","BLUE")
								
							End If
							
						End If
						
					Next
					
				End If
				
			End If
		
			If Save_Required = True Then
			
'Save changes to the list
				Set Res = EA.Debug.NavigateTo(Save_Changes_Navigation)
				If Not Res.CommandSucceeded Then
					
					If FailStep("Failed to save the marked/unmarked services!") Then Exit Function
					Mark_or_Unmark_Services_In_List = False
					
				End If
				
			End If
			
		End If
		
'Navigate to fullscreen
		Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
		If Not Res.CommandSucceeded Then
		
			If FailStep("Full screen navigation failed!") Then Exit Function
			Mark_or_Unmark_Services_In_List = False
			
		End If

	End If
	
	Set Res = IEX.LogComment("Exiting Userlib: Mark_or_Unmark_Services_In_List , Return - " & Mark_or_Unmark_Services_In_List,True,False,False,"12","ORANGE")
	
End Function

'******************************************************************************************************************************
' Function		: Scroll_On_List
' Author		: Bharath Pai
' Description	: This UserLib function scrolls to a required position in a list.
' Arguments		: 
'				  Target_Pos - Position in the list to where we have to move
'				  Base_Pos - Position from which the movememt operation will begin
'				  List_Name - Name of the list (whether Favourites,blocked list etc)
'				  On_Highlight_Time - The timestamp at which the service got highlighted
' Returns		: True if scrolling operation is successful,false otherwise
' Prereq		: The function must be called from the screen where the scrolling is required.Also Base position must be known.
'******************************************************************************************************************************
Function Scroll_On_List(Target_Pos,Base_Pos,List_Name,On_Highlight_Time)

	Set Res = IEX.LogComment("Entering Userlib Function : Scroll_On_List , Args :- Target_Pos - " & Target_Pos & " ,Base_Pos - " & Base_Pos & " ,List_Name - " & List_Name,True,False,False,"12","ORANGE")
	
	Scroll_On_List = True
	
'Get the key used to scroll on lists
	Set Res = EA.Debug.Values("SCROLL_ON_LISTS",Scroll_On_List_Key)
	
'Get the key used to go one page up
	Set Res = EA.Debug.Values("PAGE_UP",Page_Up_Scroll_Key)
	
'Get the key used to go one page down
	Set Res = EA.Debug.Values("PAGE_DOWN",Page_Down_Scroll_Key)
	
'Get the Page size in a list
	Set Res = EA.Debug.Values("PAGE_SIZE_" + List_Name,Page_Size)
	
'Find out the opposite scroll direction
	Select Case Scroll_On_List_Key
	
		Case "SELECT_UP"
			Opp_Scroll_On_List_Key = "SELECT_DOWN"
			
		Case "SELECT_DOWN"
			Opp_Scroll_On_List_Key = "SELECT_UP"
			
		Case "SELECT_RIGHT"
			Opp_Scroll_On_List_Key = "SELECT_LEFT"
			
		Case "SELECT_LEFT"
			Opp_Scroll_On_List_Key = "SELECT_RIGHT"
			
		Case Else
			If FailStep("Invalid key fetched,ini entry maybe wrong!") Then Exit Function
			Scroll_On_List = False
			
	End Select
	
	Target_Pos = CInt(Target_Pos)
	Base_Pos = CInt(Base_Pos)
	
'Find the number of page scrolls required
	Page_Scrolls_For_Target_Pos = (Target_Pos - 1) \ Page_Size
	Page_Scrolls_For_Base_Pos = (Base_Pos - 1) \ Page_Size
	
	Page_Scrolls_Required = Abs(Page_Scrolls_For_Target_Pos - Page_Scrolls_For_Base_Pos)
	
	If Page_Scrolls_Required <> 0 Then
	
		Additional_Scrolls_Required = (Target_Pos - 1) Mod Page_Size
	
	Else
	
		Additional_Scrolls_Required = Abs(Target_Pos - Base_Pos)
		
	End If
	
	
'Check the direction of scroll
	If Target_Pos > Base_Pos Then
	
		Nav_Direction_Key = Scroll_On_List_Key
		Page_Scroll_Key = Page_Down_Scroll_Key

	Else

		Page_Scroll_Key = Page_Up_Scroll_Key
		
		If ((Base_Pos - 1) Mod Page_Size) <> 0 Then
		
			Nav_Direction_Key = Opp_Scroll_On_List_Key
			
			If Page_Scrolls_Required <> 0 Then
			
				Additional_Scrolls_Required = Page_Size - (Additional_Scrolls_Required + 1)
				
			End If
			
		Else
		
			Nav_Direction_Key = Scroll_On_List_Key
			
		End If
		
	End If
	
'Print the number of page scrolls and additional scrolls required
	Set Res = IEX.LogComment("Number of Page scrolls required - " & Page_Scrolls_Required,True,False,False,"12","BLUE")
	Set Res = IEX.LogComment("Number of additional scrolls required - " & Additional_Scrolls_Required,True,False,False,"12","BLUE")
	
'Scroll the required number of pages
	For Index = 1 To Page_Scrolls_Required
	
		Set Res = EA.Debug.SendIRCommand(Page_Scroll_Key)
		If Not Res.CommandSucceeded Then
		
			If FailStep("Failed to scroll on page!") Then Exit Function
			Scroll_On_List = False
			Exit For
			
		End If
		
		If Index = Page_Scrolls_Required Then
		
			Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
			On_Highlight_Time(0) = Res.ResponseString
			
		End If
				
		Set Res = EA.Debug.SendIRCommand(Page_Scroll_Key)
		If Not Res.CommandSucceeded Then
	
			If FailStep("Failed to scroll on page!") Then Exit Function
			Scroll_On_List = False
			Exit For
		
		End If
		
	Next	
	
'Scroll the required number of additional scrolls,if any
	For Index = 1 To Additional_Scrolls_Required 
	
		If Index = Additional_Scrolls_Required Then
		
			Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
			On_Highlight_Time(0) = Res.ResponseString
			
		End If
			
		Set Res = EA.Debug.SendIRCommand(Nav_Direction_Key)
		If Not Res.CommandSucceeded Then
		
			If FailStep("Failed to scroll on the list!!") Then Exit Function
			Scroll_On_List = False
			Exit For
			
		End If
				
	Next
	
	Set Res = IEX.LogComment("Exiting Userlib: Scroll_On_List , Return - " & Scroll_On_List,True,False,False,"12","ORANGE")

End Function
Function GetDynamicParam(ParamName, retParamVal)
    Set Res = IEX.LogComment("Entering Userlib: GetDynamicParam",True,False,False,"12","ORANGE")

    Status = False
    Set Res = EA.Debug.Values("DYNAMIC_PARAMS",ParamList)

    PairDelim = "::"
    PairSep = ")"
	PairStart = "("
	
	If Not (ParamList="" Or ParamList=Empty Or  ParamList="$dynamic_params$") Then
		ParamArr = Split(Trim(ParamList),PairSep)
		
		For i =0 to UBound(ParamArr) - 1
			ParamArr(i) = Split(ParamArr(i),PairStart)(1)
		Next
		
		For i = 0 to UBound(ParamArr) - 1
			If Instr(ParamArr(i),ParamName+PairDelim) > 0 Then
				param_val = Trim(Split(ParamArr(i), PairDelim)(1))
				retParamVal = param_val
				status = True
			End If
		Next	
    Else
	    Set Res = IEX.LogComment("Dynamic param not defined",True,False,False,"12","ORANGE")
        'If FailStep("Failed to read dynamic params from ini") Then Exit Function
    End If

    GetDynamicParam = Status
    Set Res = IEX.LogComment("Exit Userlib: GetDynamicParam",True,False,False,"12","ORANGE")
End Function



'*****************************************************************************************************************************
' Function: UserSettings

' Author: Shruthi H.M

' Description: Function to perform user Settings. Covers - PVR Settings, Notification Settings, Screensaver Settings, PDL Settings. To be called from Prerequisite/CleanupScript

' Input: Settings: User Setting Screen 

' Usage:
' DYNAMIC_PARAMS= (PREQ_TO_SET::PVR_SETUP,NOTIFICATION_SCREEN,SCREENSAVER_SETUP,PDL_SETUP)(PVR_SETUP::DM:WARNING,RB:,SGT:5,EGT:)(NOTIFICATION_SCREEN::BANNERDURATION:,AUTOTUNE:,REMINDERNOTIFICATION:MID)(SCREENSAVER_SETUP::SCREENSAVERWAITTIME:MAX)(CLEANUP_TO_DO::PVR_SETUP,NOTIFICATION_SCREEN,SCREENSAVER_SETUP)(PDL_SETUP::VIEWMODE:DOWNLOAD) 
' 				   Note: The setting values should be given in the same order as in the setting screen
' 1. From Pre-Req Script
'	Settings - PVR_SETUP/NOTIFICATION_SCREEN/SCREENSAVER_SETUP/PDL_SETUP 
'   Function will set the values specified under PVR_SETUP fetched from DYNAMIC_PARAMS
' 2. From Cleanup Script
'   Settings - PVR_SETUP_DEFAULT/NOTIFICATION_SCREEN_DEFAULT/SCREENSAVER_SETUP_DEFAULT/PDL_SETUP_DEFAULT
'	Function will set the default values to the fields set by pre-req
' Return : Returns Boolean
' 	TRUE - If set correctly
'	FALSE - Not set correctly

' Pre-condition: Absolute Screen
' 
'*****************************************************************************************************************************

Function UserSettings(Settings,SettingsValueList)

    UserSettings = True
	flagchanged=False
	
	Dim StartDelim(3)
	Dim EndDelim(3)
	Dim OnExitLog(3)
	Dim ValueSet(3)
	
	Set Res = EA.Debug.Values("STB_CURRENT_TIME_DELIMITER",STBTimeDelim)
	Set Res = EA.Debug.Values("TOGGLE_VALUES_ON_SETTINGS_NEXT",ScrollOnSettings)
	Set Res = EA.Debug.Values("NAVIGATE_VERTICAL",ScrollToNext)
	
	
	
	' Set appropriate value to setting screen if called from Cleanup
	If InStr(Settings,"DEFAULT") > 0 Then
		SettingsScreen = Split(Settings,"_DEFAULT")(0)
	Else
		SettingsScreen = Settings
	End If

	SettingArray=Split(SettingsValueList,",")

	Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
	SetupEntryTime=Res.ResponseString

	Set Res = EA.Debug.NavigateTo(SettingsScreen)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to navigate to:"&SettingsScreen) Then Exit Function
        UserSettings = False
	End If
	
	j = -1
	
	For i=0 To UBound(SettingArray)
	
		Setting=Split(SettingArray(i),":")(0)	
		value=Split(SettingArray(i),":")(1)

		If value <> "" Then
		
			' Set value to "DEFAULT" if called from Cleanup script
			If InStr(Settings,"DEFAULT") > 0 Then
				value = "DEFAULT"
			End If
		
			j = j + 1
			
			Select Case Setting
			
				' PVR Settings
				
				Case "DM"
					
					Set Res = EA.Debug.Values("NO_OF_STEPS_IN_DISKMODE",NumberOfOptions)
					If(value = "DEFAULT") Then
						Set Res = EA.Debug.Values(value+"_DISKMODE",value)
					End If
					'[IEX]-CAFE-PVR setup - on entry: Disk space mode Auto-[13:7:26, 14/2/2012]
					StartDelim(j) = "MODE"
					EndDelim(j) = STBTimeDelim
					OnEntryLog = "GENERIC_DISKMODE_ON_ENTRY"
					OnHighlightLog = "DISKMODE_HIGHLIGHT_"+value
					OnExitLog(j) = "DISKMODE_ONEXIT_GENERIC"
					ValueSet(j) = value	
					
				Case "RB"
					
					Set Res = EA.Debug.Values("NO_OF_STEPS_RB",NumberOfOptions)
					If(value = "DEFAULT") Then
						Set Res = EA.Debug.Values("RB_DEPTH_"+value,value)
					End If
					'[IEX]-CAFE-PVR setup - on entry: Review buffer depth 0 minutes-[13:7:26, 14/2/2012]
					StartDelim(j) = "DEPTH"
					EndDelim(j) = "MINUTE"
					OnEntryLog = "RB_ONENTRY_GENERIC"
					OnHighlightLog = "RB_HIGHLIGHT_"+value
					OnExitLog(j) = "RB_ONEXIT_GENERIC"
					ValueSet(j) = value	
					rbset=True	
					
				Case "SGT"
					
					Set Res = EA.Debug.Values("NUM_OF_STEPS_SGT",NumberOfOptions)
					If(value = "MINIMUM" Or value = "MAXIMUM" Or value = "DEFAULT") Then
						Set Res = EA.Debug.Values(value+"_SGT",value)
					End If
					'[IEX]-CAFE-PVR setup - on entry: Start recording extension 0 minutes-[13:7:26, 14/2/2012]
					StartDelim(j) = "EXTENSION"
					EndDelim(j) = "MINUTE"
					OnEntryLog = "GENERIC_SGT_ON_ENTRY"
					OnHighlightLog = value+"_SGT_HIGHLIGHTED"
					OnExitLog(j) = "GENERIC_SGT_ON_EXIT"
					ValueSet(j) = value

				Case "EGT"
					
					Set Res = EA.Debug.Values("NUM_OF_STEPS_EGT",NumberOfOptions)
					If(value = "MINIMUM" Or value = "MAXIMUM" Or value = "DEFAULT") Then
						Set Res = EA.Debug.Values(value+"_EGT",value)
					End If
					'[IEX]-CAFE-PVR setup - on entry: End recording extension 0 minutes-[13:7:26, 14/2/2012]
					StartDelim(j) = "EXTENSION"
					EndDelim(j) = "MINUTE"
					OnEntryLog = "GENERIC_EGT_ON_ENTRY"
					OnHighlightLog = value+"_EGT_HIGHLIGHTED"
					OnExitLog(j) = "GENERIC_EGT_ON_EXIT"
					ValueSet(j) = value
					
				' Banner Settings	
				Case "BANNERDURATION"
					
					Set Res = EA.Debug.Values("NUM_OF_STEPS_BANNER_DURATION",NumberOfOptions)
					If(value = "MIN" Or value = "MAX" Or value = "DEFAULT" Or value = "MID") Then
						Set Res = EA.Debug.Values(value+"_BANNER_DURATION",value)
					End If
					'[IEX]-CAFE-Notifications - on entry: Banner duration 0 s-[13:31:35, 14/2/2012]
					StartDelim(j) = "DURATION"
					EndDelim(j) = "S"+STBTimeDelim
					OnEntryLog = "ONENTRY_BANNER_DURATION_GENERIC"
					OnHighlightLog = "BANNER_HIGHLIGHT_"+value
					OnExitLog(j) = "ONEXIT_BANNER_DURATION_GENERIC"
					If value = "0" Then
						ValueSet(j) = "DISABLED"
					Else
						ValueSet(j) = value
					End If
					
				Case "AUTOTUNE"
					
					Set Res = EA.Debug.Values("NUM_OF_REMINDER_AUTOTUNE_OPTIONS",NumberOfOptions)
					If(value = "DEFAULT") Then
						Set Res = EA.Debug.Values("REMINDER_AUTOTUNE_"+value,value)
					End If
					'[IEX]-CAFE-PVR setup - on entry: Reminder auto tune No-[13:31:35, 14/2/2012]
					StartDelim(j) = "TUNE"
					EndDelim(j) = STBTimeDelim
					OnEntryLog = "ONENTRY_REMINDER_AUTOTUNE_GENERIC"
					OnHighlightLog = "HIGHLIGHTED_REMINDER_AUTOTUNE_"+value
					OnExitLog(j) = "ONEXIT_REMINDER_AUTOTUNE_GENERIC"
					ValueSet(j) = value
					
				Case "REMINDERNOTIFICATION"
					
					Set Res = EA.Debug.Values("NUM_OF_STEPS_REMINDER_DURATION",NumberOfOptions)
					If(value = "MIN" Or value = "MID" Or value = "MAX" Or value = "DEFAULT") Then
						Set Res = EA.Debug.Values(value+"_REMINDER_NOTIFICATION",value)
					End If
					'[IEX]-CAFE-Notifications - on entry: Reminder notification 5 minutes-[13:31:35, 14/2/2012]
					StartDelim(j) = "REMINDER NOTIFICATION"
					EndDelim(j) = "MINUTE"
					OnEntryLog = "REMINDER_NOTIFICATION_ON_ENTRY"
					OnHighlightLog = "REMINDER_NOTIFICATION_"+value+"_MIN"
					OnExitLog(j) = "REMINDER_NOTIFICATION_ON_EXIT"
					ValueSet(j) = value	
					
				' Screensaver Settings
				Case "SCREENSAVERWAITTIME"
					
					Set Res = EA.Debug.Values("NUMBER_OF_SCREENSAVER_TIMEOUT",NumberOfOptions)
					If(value = "MIN" Or value = "MAX" Or value = "DEFAULT") Then
						Set Res = EA.Debug.Values("SCREENSAVER_TIMEOUT_"+value,value)
					End If
					'[IEX]-CAFE-Screensaver setup - on entry Wait : 3 Minutes-[13:12:39, 14/2/2012]
					StartDelim(j) = "WAIT :"
					EndDelim(j) = "MINUTES"
					OnEntryLog = "SCREENSAVER_TIMEOUT_ONENTRY_GENERIC"
					OnHighlightLog = "SCREENSAVER_TIMEOUT_HIGHLIGHT_"+value
					OnExitLog(j) = "SCREENSAVER_TIMEOUT_GENERIC"
					ValueSet(j) = value	
					
				' PDL Setup
				Case "VIEWMODE"
				
					Set Res = EA.DEBUG.Values("PDL_OPTIONS_SETUP",NumberOfOptions)
					'[IEX]-CAFE- VOD Setup - On Entry - Highlighted Playback Option : Playback manually-[13:15:12, 14/2/2012]
					StartDelim(j) = "OPTION :"
					EndDelim(j) = STBTimeDelim
					OnEntryLog = "PDL_SETUP_ONENTRY"
					OnHighlightLog = "PDL_OPTION_"+value
					OnExitLog(j) = "PDL_SETUP_ONEXIT"
					Set Res = EA.Debug.Values("PDL_VIEWMODE_"+value,value)
					ValueSet(j) = value	
		
			End Select	
			
			Set Res = EA.Debug.FindTrace(OnEntryLog,SetupEntryTime,3.00000,StoreString)
			If Res.CommandSucceeded Then
				temp = Split(UCASE(StoreString),EndDelim(j))(0)
				valuefromlog = UCase(Trim(Split(temp,StartDelim(j))(1)))
			
				If Not StrComp(valuefromlog,value,1) = 0  Then
					If HighlightMenuOption(ScrollOnSettings,NumberOfOptions,OnHighlightLog,True) Then
						flagchanged=True
					End If
				End If
			End If
		End If

		Set Res = EA.Debug.SendIRCommand(ScrollToNext,"NO_VERIFICATION",StartTimeInput,EndTimeInput,StoreString,0.00000)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to navigate to next option") Then Exit Function
		End If
    Next

	If flagchanged Then
        Set Res = EA.DEBUG.NavigateTo("SAVE_SETUP_CHANGES")
        If Not Res.CommandSucceeded Then
            If FailStep("Failed to save changes") Then Exit Function
            UserSettings = False
        End If
        
        If rbset Then
            Set Res = EA.DEBUG.NavigateTo("CONFIRM_RB_CHANGE")
            If Not Res.CommandSucceeded Then
                If FailStep("Failed to save RB changes") Then Exit Function
                UserSettings = False
            End If
		End If
		
		For i = 0 to j 
			Set Res = EA.Debug.FindTrace(OnExitLog(i),StartTimeInput,5.00000,StoreString)
			If Not Res.CommandSucceeded Then
                If FailStep("Failed to get the on exit log") Then Exit Function
                 UserSettings = False
			Else
				' Temporary fix for Banner Duration On Exit log inconsistency
				If InStr(StoreString,"seconds s") > 0 Then
					EndDelim(i) = "SECONDS S-["
				End If
				temp = Split(UCase(StoreString),EndDelim(i))(0)
				valuefromlog = UCase(Trim(Split(temp,StartDelim(i))(1)))
				
				
				If Not StrComp(valuefromlog,ValueSet(i),1) = 0  Then
                    If FailStep("Failed to set value to:"&ValueSet(i)) Then Exit Function
					UserSettings = False
				End If
			End If
		Next
    End If
	
    Set Res = EA.DEBUG.NavigateTo("FULLSCREEN_NAVIGATION")
    If Not Res.CommandSucceeded Then
        If FailStep("Failed to go to FSV") Then Exit Function
        UserSettings = False
    End If
	

End Function


'Function to delete a particular Asset/Event in PDL/PVR - Only one argument containing the details of the event to be deleted is sent to this function
'Author:Yashaswini S
'Details- PDL- PDL:AssetName
'		  PVR- PVR:EventName:ChannelNumber
'Return -True or False

Function DeletionFromPlanner(Details)
	DetailsArray = Split(Details,":")
	DeletionFromPlanner = True
	
	Select Case DetailsArray(0)
		Case "PDL"
			Set Res = EA.Debug.NavigateTo("PDL_PLANNER")
			If Res.CommandSucceeded Then
				status = NavToPDLAssetInPlanner(DetailsArray(1))
				If status = True Then
					deleteStatus = DeletePDLAssetFromPlanner
					If deleteStatus = False Then
						If FailStep("Failed to delete the highlighted asset") Then Exit Function
						DeletionFromPlanner = False
					End If
				Else
					If FailStep("Failed to highlight the asset in the planner") Then Exit Function
					DeletionFromPlanner = False
				End If
			Else
				If FailStep("Failed to goto PDL planner") Then Exit Function
				DeletionFromPlanner = False
			End If
			
			
		Case "PVR"
			Set Res = EA.DEBUG.Values("DELETE_PVR_EVENTS",DeletePVREvents)
			Set Res = EA.DEBUG.Values("DISMISS_POPUP",DismissPopUp)
			
			Set res=IEX.SendToIex("GET_DATE_AND_TIME")
			StartTimeInput=res.ResponseString

			'Navigate to booked  planner
			Set Res = EA.DEBUG.NavigateTo("PLANNER_RECORDED")
			If Res.CommandSucceeded Then
				status = HighlightEventInPlanner(DetailsArray(1),DetailsArray(2),StartTimeInput)
				If status = True Then
					Set Res = EA.Debug.SendIRCommand(DeletePVREvents,"",StartTimeInput1,EndTimeInput,StoreString,10.00000)
			
					Set Res = EA.Debug.FindTrace("LOCKED_RECORDED_EVENT_DELETE_POPUP",StartTimeInput1,10.00000,StoreString)
					If Not Res.CommandSucceeded Then
						Set Res = EA.Debug.SendIRCommand(DismissPopUp,"",StartTimeInput,EndTimeInput,StoreString,0.0000)
						Set Res = IEX.Wait(2.00000)
					Else
						Set Res = EA.Debug.NavigateTo("PIN_ENTER")
						If Not Res.CommandSucceeded Then
							If FailStep("Failed to enter the PIN") Then Exit Function
							DeletionFromPlanner = False
						End If
						Set Res = IEX.Wait(2.00000)
					End If
				Else
					Set Res = IEX.LogComment("Failed to highlight the event in the planner",True,False,False,"12","BLUE")
					DeletionFromPlanner = False
				End If
			Else
				If FailStep("Navigation to recorded planner failed") Then Exit Function
				DeletionFromPlanner = False
			End If
	
	End Select
End Function

Function IncrementTimeStamp(ByRef NewTimeStamp,StoreString)
Set Res = IEX.LogComment("Entering Userlib: IncrementTimeStamp " ,True,False,False,"12","ORANGE")


	Time1 = Trim(Split(StoreString,".")(0))
	Time2 = Trim(Split(StoreString,".")(1))
	Time3 = CInt(Trim(Split(Time2," ")(0)))
	Date1 = Trim(Split(Time2," ")(1))
	Hournew=Trim(Split(Time1,":")(0))
	Minutenewnew=Trim(Split(Time1,":")(1))
	Secondnew=Trim(Split(Time1,":")(2))

	If Time3=999 Or Time3>999 Then
	    Time3="000"
		Secondnew=Secondnew+1
		If  (Secondnew < 9 Or Secondnew = 9) And Secondnew > 00 Then
			Secondnew="0" + CStr(Secondnew)
		End If
		If Secondnew =60 Then
			Secondnew="00"
			Minutenewnew=Minutenewnew+1
		End If
		If (Minutenewnew < 9 Or Minutenewnew = 9) And Minutenewnew > 00 Then
			Minutenewnew="0" + CStr(Minutenewnew)
			End If
	        If Minutenewnew =60 Then
	        Minutenewnew="00"
	        Hournew=Hournew+1
	        End If
	        If Hournew =24 Then
	        Hournew="00"
	        End If

	    	NewTimeStamp ="0 "+ Hournew + ":" + Minutenewnew+ ":" + Secondnew +"." + Time3 + " " +  Date1
	Else
			Time3=CStr(Time3+1)
			If Time3 <10 Then
	          Time3="00"+Time3
	        Else
		        If Time3 <100  Then
		        Time3="0"+Time3
	       	    End If
	        End If

			NewTimeStamp ="0 "+Time1 +"."+ Time3 + " " + Date1
	End If
	Set Res = IEX.LogComment("Exiting Userlib: IncrementTimeStamp Return Time : " &NewTimeStamp ,True,False,False,"12","ORANGE")
End Function

'*****************************************************************************************************************************
' Function: ServiceNumFromAutoTunedLog
' Author: Fahim G
' Description: Fetches channel number from auto tuned log
' Arguments:
' Input:
'	ParamName - log string
'	retParamVal - Channel number tuned
'Sample log-[IEX]-CAFE-[IEX]-CAFE-Reminder Notification - Auto Tuned - Tuned Service:103-[13:15:0, 14/2/2012] 

'*****************************************************************************************************************************

Function ServiceNumFromAutoTunedLog(LogString)
	If LogString=Empty Or LogString="" Then
		Exit Function
	End If

    Temp=Trim(Split(LogString,"Tuned Service:")(1))
	ServiceNumFromAutoTunedLog=Trim(Split(Temp,"-[")(0))
	
End Function

'################################################
'#			Copyright 2012-2017, China System QC, NDS Limited. (NDS is part of Cisco)
'#			All rights reserved.
'#			Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:
'#				1. Redistributions of source code must retain the above copyright notice, this list of conditions, and the following disclaimer.
'#				2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions, and the following disclaimer in the documentation
'#				and/or other materials provided with the distribution.
'#				3. The name of the author may not be used to endorse or promote products derived from this software without specific prior written permission.
'#
'#			Function Name: Fun_QCNavigateTo
'#		Author: China System QC Brian Mo
'#		Version: 0.1
'#		Date: Nov. 20th, 2012
'#		Parameters:
'#			strIniFilePath: String, global parameter, the complete ini file path
'#			strStep: String, Input parameter, the navigation step string in ini file
'#			strScreenLog: String, Input parameter, the log after finishing the navigation steps
'#			arrNavStepArray: Array, store the navigation label, and the cmd steps
'#			strNavSteps: String, store the command steps, like "(SELECT,,1)+DEFAULT_PIN+(SELECT_DOWN,,1):(SELECT,,1)"
'#			blnLabelExist: Boolean, true is the navigation label exist in ini file
'#			blnLabelAlreadyFound: Boolean, true is the navigation label already found
'#			strLine: String, store each line of ini file
'#			nxtIndex1,2,3: Integer, the index of "(", ":", ")", "+" etc. run through all character in strLine
'#		Return: Boolean,
'#			True: The navigation action is finished and all log can be found
'#			False:
'#				1) Navigation label/RCU key/debug label is not found in ini file.
'#				2) Can't send IR command (HW issue).
'#				3) Send IR command can't find key response after trying for one more time.
'#				4) Can't find the strScreenLog after Navigation finishes.
'#		Synopsis:
'#			Use as alernative of EA.Debug.Navigation function because it is too slow and not flexible.
'#			1. This function will search the whole content in ini file, and find the navigation label between label [NAVIGATION] and [GLOBAL]
'#			2. Split the navigation steps, execute one by one, and find the debug log.
'#						Case1: Character = "("
'#							1) Find the following ",", cmd is between "(" and ","
'#							2) Find the following ",", debug is between "," and ","
'#						 	3) Find the following ")", wait is between "'" and ")"
'#							4) Find the next "(" and "+", if no index, find the strScreenLog
'#						Case2: 1st Character = "a~z Or A~Z"
'#							1) Label is at the beginning
'#						Case3: Character = "+"
'#						 	1) Find the following "+", label is between "+" and "+"
'#							2) No following "+" and it is at end of line, label is at the end
'#							3) Find the following "(", refer to Case1
'#		Assumptions: The Key pressing log is enabled and in format: "OverlayKeyHandlerPlugin.eventReceived() Trick mode is"
'################################################
Function Fun_QCNavigateTo(strStep)

    Dim arrNavStepArray	'Store the navigation label, and the cmd steps
    Dim strNavSteps	'Store the cmd steps
    Dim blnLabelExist 'True if navigation label exist
    Dim blnLabelAlreadyFound

    blnLabelExist = False
    blnLabelAlreadyFound = False

    Set Res = EA.Debug.Values("KEY_PRESS_LOG_ENABLE", keyPressLogEnabled)

    Set fso = CreateObject("Scripting.FileSystemObject")
    Set f = fso.OpenTextFile(strIniFilePath,1,False)

    strLine = Trim(f.ReadLine())
	strLine = Replace(strLine,"\t","",1,-1)
    strLine = Replace(strLine," ","",1,-1)

    Do While f.AtEndOfStream <> True And strLine <> "[GLOBAL]"
        'Read each line of ini file
        strLine = Trim(f.ReadLine())

        'When the line string is equal to [NAVIGATION], begin to analyse the labels
        '1st If begin
        If strLine = "[NAVIGATION]" Then
            'When the line string is equal to [GLOBAL], exit the loop
            While (Not f.AtEndOfStream And strLine <> "[GLOBAL]")
                'Read each line of ini file
                strLine = Trim(f.ReadLine())

                'Please ensure that the format of label is correct with format "label1=(cmd,debug,wait):(cmd,debug,wait)+labe2+(cmd,debug,wait)"
                '2nd If begin
                If InStr(strLine, "=") > 0 Then

                    arrNavStepArray = Split(strLine,"=")
                    '3rd If begin
                    If Trim(arrNavStepArray(0)) = CStr(strStep) And Not blnLabelAlreadyFound Then

                        blnLabelExist = True
                        blnLabelAlreadyFound = True

                        strNavSteps = Trim(arrNavStepArray(1))

                        'Analyse the cmd step one character by one character for execution
                        'Case1: Character = "("
                        '	1) Find the following ",", cmd is between "(" and ","
                        '	2) Find the following ",", debug is between "," and ","
                        ' 3) Find the following ")", wait is between "'" and ")"
                        '	4) Find the next "(" and "+", if no index, find the strScreenLog
                        'Case2: 1st Character = "a~z Or A~Z"
                        '	1) Label is at the beginning
                        'Case3: Character = "+"
                        ' 1) Find the following "+", label is between "+" and "+"
                        '	2) No following "+" and it is at end of line, label is at the end
                        '	3) Find the following "(", refer to Case1

                        For i = 1 To Len(strNavSteps)

                            'Case1: Character is equal to "("
                            If Mid(strNavSteps,i,1) = "(" Then
                                'Find the following ",", cmd is between "(" and ","
                                nxtIndex1 = InStr(i,strNavSteps,",")
                                strCmd = Trim(Mid(strNavSteps,i+1,nxtIndex1-i-1))

                                'Find the following ",", debug is between "," and ","
                                nxtIndex2 = InStr(nxtIndex1+1,strNavSteps,",")
                                If nxtIndex2 - nxtIndex1 > 1 Then
                                    strDebug = Trim(Mid(strNavSteps,nxtIndex1+1,nxtIndex2-nxtIndex1-1))
                                Else
                  strDebug = "KEY_PRESS"
                                End If

                                'Find the following ")", wait is between "'" and ")"
                                nxtIndex3 = InStr(nxtIndex2+1,strNavSteps,")")
                                strWaitTime = Trim(Mid(strNavSteps,nxtIndex2+1,nxtIndex3-nxtIndex2-1))
                                i = nxtIndex3

                                'Begin to sending IR commands, find logs
                                strStartTimeInput = Fun_GetIEXServerTime()
                                Set Res = IEX.SendIRCommand(strCmd,-1.00000)
                                If Res.CommandExecutionFailed Then
                                    Call Fun_LogPrint("Send IR command failed.", False, 1)
                                    Fun_QCNavigateTo = False
                                    f.Close
                                    Exit Function
                                End If

                                Set Res = IEX.Wait(Int(strWaitTime))

                                If keyPressLogEnabled Then
                                    Set Res = EA.Debug.FindTrace(strDebug,strStartTimeInput,2.000000,StoreString)
                                    If Res.CommandExecutionFailed Then
                                        Call Fun_LogPrint("Find Debug Log Failed.", False, 1)
                                        Fun_QCNavigateTo = False
                                        f.Close
                                        Exit Function
                                    ElseIf Res.FailureReason = "Error: Unable to Find the LABEL in the CI.ini File" Then
                                        Call Fun_LogPrint("Error: Unable to Find the LABEL: " & CStr(strDebug) & " in the CI.ini File", False, 1)
                                        Fun_QCNavigateTo = False
                                        f.Close
                                        Exit Function
                                    ElseIf Res.FailureReason = "Error: Unable to Find the searchstring in the log" Then
                                        Call Fun_LogPrint("Key press not repsonse, resend again.", True, 2)
                                        Set Res = IEX.SendIRCommand(strCmd,-1.00000)
                                        Set Res = IEX.Wait(Int(strWaitTime))
                                        Set Res = EA.Debug.FindTrace(strDebug,strStartTimeInput,2.000000,StoreString)
                                        If Not Res.CommandSucceeded Then
                                            Call Fun_LogPrint("No Key Response, abort testing!", False, 1)
                                            Fun_QCNavigateTo = False
                                            f.Close
                                            Exit Function
                                        End If
                                    End If
                                Else
                                    'Call Fun_LogPrint("Get screenshot after sending IR command " & CStr(strCmd), True, 2)
                                    'Call Fun_ScreenCapture()
                                End If

                                'If the current one is the last "(", and no "+", then find the strScreenLog
                                If InStr(nxtIndex3+1,strNavSteps,"(") = 0 And InStr(nxtIndex3+1,strNavSteps,"+") = 0 Then

                                    If strScreenLog <> Empty Then
                                        Set Res = EA.Debug.FindTrace(strScreenLog,strStartTimeInput,0.000000,StoreString)
                                        If Res.CommandExecutionFailed Then
                                            Call Fun_LogPrint("Find Debug Log Failed.", False, 1)
                                            Fun_QCNavigateTo = False
                                            f.Close
                                            Exit Function
                                        ElseIf Res.FailureReason = "Error: Unable to Find the LABEL in the CI.ini File" Then
                                            Call Fun_LogPrint("Error: Unable to Find the LABEL: " & CStr(strScreenLog) & " in the CI.ini File", False, 1)
                                            Fun_QCNavigateTo = False
                                            f.Close
                                            Exit Function
                                        ElseIf Res.FailureReason = "Error: Unable to Find the searchstring in the log" Then
                                            'Add workaround here because STB doesn't go to FSV if tune to Radio services.
                                            If strScreenLog = "FSV" Then
                                                Set Res = EA.Debug.FindTrace("PF",strStartTimeInput,0.000000,StoreString)
                                                If Res.CommandExecutionFailed Then
                                                    Call Fun_LogPrint("Find Debug Log Failed.", False, 1)
                                                    Fun_QCNavigateTo = False
                                                    f.Close
                                                    Exit Function
                                                ElseIf Res.FailureReason = "Error: Unable to Find the LABEL in the CI.ini File" Then
                                                    Call Fun_LogPrint("Error: Unable to Find the LABEL: " & CStr(strScreenLog) & " in the CI.ini File", False, 1)
                                                    Fun_QCNavigateTo = False
                                                    f.Close
                                                    Exit Function
                                                ElseIf Res.FailureReason = "Error: Unable to Find the searchstring in the log" Then
                                                    Call Fun_LogPrint(CStr(strScreenLog), False, 1)
                                                    Fun_QCNavigateTo = False
                                                    f.Close
                                                    Exit Function
                                                Else
                                                    'Call Fun_LogPrint(CStr(strScreenLog), True, 1)
                                                End If
                                            Else
                                                'Call Fun_LogPrint(CStr(strScreenLog), False, 1)
                                                Fun_QCNavigateTo = False
                                                f.Close
                                                Exit Function
                                            End If
                                        Else
                                            'Call Fun_LogPrint(CStr(strScreenLog), True, 1)
                                        End If
                                    Else
                                        'Call Fun_LogPrint("Get screenshot after sending IR command " & CStr(strCmd), True, 2)
                                        'Call Fun_ScreenCapture()
                                    End If

                                End If

                            End If

                            'Case2: 1st Character = "a~z Or A~Z"
                            If i = 1 And (( Mid(strNavSteps,1,1) >= "a" And Mid(strNavSteps,1,1) <= "z" ) Or ( Mid(strNavSteps,1,1) >= "A" And Mid(strNavSteps,1,1) <= "Z" )) Then
                                nxtIndex1 = InStr(2,strNavSteps,"+")
                                If nxtIndex1 <> 0 Then
                                    strCmd = Trim(Mid(strNavSteps,1,nxtIndex1-1))
                                    i = nxtIndex1-1
                                    Call Fun_QCNavigateTo(strCmd)
                                Else
                                    strCmd = Trim(strNavSteps)
                                    i = Len(strNavSteps)
                                    Call Fun_QCNavigateTo(strCmd)
                                End If

'								Call Fun_QCNavigateTo(strCmd, Empty)
                            End If

                            'Case3: Character is equal to "+"
                            If Mid(strNavSteps,i,1) = "+" or Mid(strNavSteps,i,1) = " + " Then

                                nxtIndex1 = InStr(i+1,strNavSteps,"+")
                                nxtIndex2 = InStr(i+1,strNavSteps,"(")

                                '+Label1+(cmd,debug,wait)+Label2+
                                '+Label1+(cmd,debug,wait):(cmd,debug,wait)
                                If nxtIndex2 = 0 And nxtIndex1 = 0 Then
                                    strCmd = Trim(Right(strNavSteps,Len(strNavSteps)-i))
                                    i = Len(strNavSteps)
                                    Call Fun_QCNavigateTo(strCmd)
                                End If

                                If nxtIndex2 > nxtIndex1 And nxtIndex1 <> 0 Then
                                        strCmd = Trim(Mid(strNavSteps,i+1,nxtIndex1-i-1))
                                        i = nxtIndex1-1
                                        Call Fun_QCNavigateTo(strCmd)
                                End If

                                If nxtIndex2 < nxtIndex1 And nxtIndex2 <> 0 Then
                                    i = nxtIndex2-1
                                End If

                            End If

                        Next

                    '3rd If End
                    End If
                '2nd If End
                End If
            Wend
        '1st If End
        End If
    Loop

    If Not blnLabelExist Then
        Call Fun_LogPrint("No Such label " & CStr(strStep) & " in [NAVIGATION] section!", False, 1)
        Fun_QCNavigateTo = False
        f.Close
        Exit Function
    End If

    Fun_QCNavigateTo = True
    f.Close

End Function
'################################################
'#			Copyright 2012-2017, China System QC, NDS Limited. (NDS is part of Cisco)
'#			All rights reserved.
'#			Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:
'#				1. Redistributions of source code must retain the above copyright notice, this list of conditions, and the following disclaimer.
'#				2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions, and the following disclaimer in the documentation
'#				and/or other materials provided with the distribution.
'#				3. The name of the author may not be used to endorse or promote products derived from this software without specific prior written permission.
'#
'#			Function Name: Fun_GetIEXServerTime()
'#			Author: China System QC Brian Mo
'#          Version: v0.1
'#          Date: August 8th, 2012
'#          Synopsis:
'################################################
Function Fun_GetIEXServerTime()
    Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
    Fun_GetIEXServerTime = Res.ResponseString
End Function
'################################################
'#			Copyright 2012-2017, China System QC, NDS Limited. (NDS is part of Cisco)
'#			All rights reserved.
'#			Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:
'#				1. Redistributions of source code must retain the above copyright notice, this list of conditions, and the following disclaimer.
'#				2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions, and the following disclaimer in the documentation
'#				and/or other materials provided with the distribution.
'#				3. The name of the author may not be used to endorse or promote products derived from this software without specific prior written permission.
'#
'#			Function Name:Fun_LogPrint(strString, blnFlag,intlevel)
'#      Author: China System QC Jerry Li
'#      Version: v0.1
'#      Date: Oct 18th, 2012
'#      Synopsis:Print Log
'#      parameter??
'#      strString: print log string
'#      blnflag??True: pass print green string, False: faild, print red string
'#      intlevel:print level
'#       intlevel = 0: no matter the blnFlag true or false, use StartStep
'#       intlevel = 2:no matter the blnFlag true or false, use IEX.LogComment and print color is BLUE
'#       intlevel = 1: blnFlag = True: use IEX.LogComment and print color is GREEN
'#       intlevel = 1,blnFlag = False: use FailStep(strString)
'#      Return Arguments:True:Passed, False:Faild
'#      Change History:
'#
'################################################
Function Fun_LogPrint(strString, blnFlag,intlevel)
    Dim blnReturn

    blnReturn=True

    Select Case intlevel
    Case 0
        StartStep(strString)

    Case 1
        If blnFlag Then

            Set Res = IEX.LogComment("Fun_Log_Print:" + CStr(strString) +" ",True,False,False,"10","GREEN")
            If  Not Res.CommandSucceeded Then
                FailStep("Print log faild")
                blnReturn = False
            End If

        Else
            FailStep(strString)
           
        End If

    Case 2
             Set Res = IEX.LogComment("Fun_Log_Print:" + CStr(strString) +" ",True,False,False,"10","BLUE")
             If  Not Res.CommandSucceeded Then
                 FailStep("Print log faild")
                 blnReturn = False
             End If

    End Select

    Fun_LogPrint = blnReturn
End Function
'################################################
'#			Copyright 2012-2017, China System QC, NDS Limited. (NDS is part of Cisco)
'#			All rights reserved.
'#			Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:
'#				1. Redistributions of source code must retain the above copyright notice, this list of conditions, and the following disclaimer.
'#				2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions, and the following disclaimer in the documentation
'#				and/or other materials provided with the distribution.
'#				3. The name of the author may not be used to endorse or promote products derived from this software without specific prior written permission.
'#
'#			Function Name: Fun_ScreenCapture()
'#			Author: China System QC Brian Mo
'#          Version: v0.1
'#          Date: August 6th, 2012
'#          Synopsis: Capture screen bitmap for observation.
'################################################
Function Fun_ScreenCapture()
      Set Res = EA.Debug.Values("SCREEN_CAPTURE", blnScrCapNeeded)
    If Not CBool(blnScrCapNeeded) Then
        Fun_ScreenCapture = True
        Exit Function
    End If

    'Because there is no specific log, so use bitmap capture to verify.
    'Call Fun_LogPrint("Because there is no specific log, so use bitmap capture to verify.",True,2)
    Set Res = IEX.GetSnapshot("Get snapshot for observation record.")
    If Not Res.CommandSucceeded Then
        Fun_ScreenCapture = False
        Exit Function
      End If

        Fun_ScreenCapture = True

End Function
'################################################
'#			Copyright 2012-2017, China System QC, NDS Limited. (NDS is part of Cisco)
'#			All rights reserved.
'#			Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:
'#				1. Redistributions of source code must retain the above copyright notice, this list of conditions, and the following disclaimer.
'#				2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions, and the following disclaimer in the documentation
'#				and/or other materials provided with the distribution.
'#				3. The name of the author may not be used to endorse or promote products derived from this software without specific prior written permission.
'#
'#			Function Name: Fun_NavigateTo(strStep, strScreenLog)
'#			Author: China System QC Brian Mo
'#          Version: v0.1
'#          Date: August 8th, 2012
'#          Synopsis:
'#			Returen Arguments:
'################################################
'Function Fun_NavigateTo(strStep, strScreenLog)

'If Not Fun_QCNavigateTo(strStep, strScreenLog) Then
 '   Fun_NavigateTo = False
  '  Exit Function
'End If

Function Fun_NavigateTo(strStep)

	If Not Fun_QCNavigateTo(strStep) Then
		Fun_NavigateTo = False
		Exit Function
	End If

	Fun_NavigateTo = True

End Function
'################################################
'#			Copyright 2012-2017, China System QC, NDS Limited. (NDS is part of Cisco)
'#			All rights reserved.
'#			Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:
'#				1. Redistributions of source code must retain the above copyright notice, this list of conditions, and the following disclaimer.
'#				2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions, and the following disclaimer in the documentation
'#				and/or other materials provided with the distribution.
'#				3. The name of the author may not be used to endorse or promote products derived from this software without specific prior written permission.
'#
'#			Function Name: Fun_QCSendIRCmd
'#		Author: China System QC Brian Mo
'#		Version: 0.1
'#		Date: Nov. 27th, 2012
'#		Parameters:
'#			strCmd: String, Input parameter, the IR command need to send
'#			strLog: String, Input parameter, the debug log need to check. If No log need to check, Empty.
'#			strStartTimeInput: String, Output parameter, the start time when IR command is sent.
'#			strStoreString: String, Output parameter, store the complete line where find the debug log.
'#		Return: Boolean,
'#			True: The send IR command action is finished and all log can be found
'#			False:
'#				1) Navigation label/RCU key/debug label is not found in ini file.
'#				2) Can't send IR command (HW issue).
'#				3) Send IR command can't find key response after trying for one more time.
'#				4) Can't find the strScreenLog after Navigation finishes.
'#		Synopsis:
'#			To be the alternative of EA.SendIRCommand function to avoid the IR not response issue.
'#		Assumptions: The Key pressing log is enabled and in format: "OverlayKeyHandlerPlugin.eventReceived() Trick mode is"
'################################################
Function Fun_QCSendIRCmd(strCmd,strLog,StartTimeInput,EndTimeInput,strStoreString,waitTime)
    Set Res = EA.Debug.Values("KEY_PRESS_LOG_ENABLE", keyPressLogEnabled)

    'Dim waitTime As Double
	Fun_QCSendIRCmd = True
    If keyPressLogEnabled Then
        Set Res = EA.Debug.SendIRCommand(CStr(strCmd),"",StartTimeInput,EndTimeInput,StoreString,0.00000)
        Set Res = EA.Debug.FindTrace("KEY_PRESS",StartTimeInput,2.00000,StoreString)
        If Res.CommandSucceeded Then
            If strLog <> Empty Then
                Set Res = EA.Debug.FindTrace(CStr(strLog),StartTimeInput,0.00000,StoreString)
                If Res.CommandSucceeded Then
					set Res = IEX.LogComment("Got the String :"&cstr(strLog), True,False,False,"12","BLUE")
					Exit Function
                Else
					if (IsNumeric(strCmd)) then
						Set Res = EA.Debug.SendIRCommand(CStr(strCmd),"",StartTimeInput,EndTimeInput,StoreString,0.00000)
					
						Set Res = EA.Debug.FindTrace("KEY_PRESS",StartTimeInput,2.00000,StoreString)
						If Res.CommandSucceeded Then
							If strLog <> Empty Then
								Set Res = EA.Debug.FindTrace(CStr(strLog),StartTimeInput,0.00000,StoreString)
								If Res.CommandSucceeded Then
									set Res = IEX.LogComment("Got the String :"&cstr(strLog), True,False,False,"12","BLUE")
									Exit Function
								Else
									Fun_QCSendIRCmd = False
								Exit Function
							  End If
							Else
								Call Fun_LogPrint("Get screenshot after re-sending IR command " & CStr(strCmd), True, 2)
							End If
						End if
					Else
						Fun_QCSendIRCmd = False
					End if
					
				Exit Function
              End If
            Else
                Call Fun_LogPrint("Get screenshot after sending IR command " & CStr(strCmd), True, 2)
            End If
        ElseIf Res.FailureReason = "Error: Unable to Find the LABEL in the CI.ini File" Then
            Call Fun_LogPrint("Error: Unable to Find the LABEL: " & CStr(strLog) & " in the CI.ini File", False, 1)
            Fun_QCSendIRCmd = False
            Exit Function
        ElseIf Res.FailureReason = "Error: Unable to Find the searchstring in the log" Then
            Call Fun_LogPrint("No key response. Resend again.", True, 2)
            Set Res = EA.Debug.SendIRCommand(CStr(strCmd),"",StartTimeInput,EndTimeInput,StoreString,0.00000)
            Set Res = EA.Debug.FindTrace("KEY_PRESS",StartTimeInput,2.00000,StoreString)
            If Res.CommandSucceeded Then
                If strLog <> Empty Then
                    Set Res = EA.Debug.FindTrace(CStr(strLog),StartTimeInput,0.00000,StoreString)
                    If Res.CommandSucceeded Then
						set Res = IEX.LogComment("Got the String :"&cstr(strLog), True,False,False,"12","BLUE")
                    Else
                    	Fun_QCSendIRCmd = False
						Exit Function
					End If
                Else
                    Call Fun_LogPrint("Get screenshot after sending IR command " & CStr(strCmd), True, 2)
                   
                End If
            Else
                Call Fun_LogPrint("No key response. Abort testing.", False, 1)
				Fun_QCSendIRCmd = False
				Exit Function
          End If
        End If
    Else
        Set Res = EA.Debug.SendIRCommand(CStr(strCmd),"",StartTimeInput,EndTimeInput,StoreString,0.00000)
        If strLog <> Empty Then
            Set Res = EA.Debug.FindTrace(CStr(strLog),StartTimeInput,0.00000,StoreString)
            If Res.CommandSucceeded Then
                set Res = IEX.LogComment("Got the String :"&cstr(strLog), True,False,False,"12","BLUE")
            ElseIf Res.FailureReason = "Error: Unable to Find the LABEL in the CI.ini File" Then
                Call Fun_LogPrint("Error: Unable to Find the LABEL: " & CStr(strLog) & " in the CI.ini File", False, 1)
                Fun_QCSendIRCmd = False
                Exit Function
            ElseIf Res.FailureReason = "Error: Unable to Find the searchstring in the log" Then
           		Fun_QCSendIRCmd = False
				Exit Function
            End If
        Else
            Call Fun_LogPrint("Get screenshot after sending IR command " & CStr(strCmd), True, 2)
           
        End If
    End If
	
	 strStartTimeInput = StartTimeInput
    strStoreString = StoreString
    Fun_QCSendIRCmd = True
End Function

Function Fun_AbsoluteScreen()

	Fun_AbsoluteScreen=True
	NavFlag=True
	
	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
    TimeStamp = Res.ResponseString
	
	Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN")
	Set Res = EA.DEBUG.FindTrace("PF_BANNER_CH_101",TimeStamp,0.00000,StoreString)
	If Not Res.CommandSucceeded Then
		NavFlag = Fun_QCSendIRCmd("101","PF_BANNER_CH_101",TimeStamp,EndTimeInput,StoreString,0.00000)
		If NavFlag Then
			Set Res = EA.DEBUG.FindTrace("WATCH_TV",TimeStamp,0.00000,StoreString)
			If Not Res.CommandSucceeded Then
			'Call fullscreen navigation
				Set Res = EA.Debug.NavigateTo("FULLSCREEN_NAVIGATION")
				If Not Res.CommandSucceeded Then
					If FailStep("Navigation to Full Screen Failed") Then Exit Function
					Fun_AbsoluteScreen = False
                End If

            End If
         Else
            Fun_AbsoluteScreen = False
        End If

	End If

End Function