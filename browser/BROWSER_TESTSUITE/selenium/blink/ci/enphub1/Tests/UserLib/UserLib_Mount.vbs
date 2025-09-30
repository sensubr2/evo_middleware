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
' 4. Insert initiailzation logic (e.g., If No=2 Then IEX.LogHeader = "{TEST_NAME}_2"...).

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
  'Call FirstTimeInstallation
  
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
   Set Res = IEX.LogComment("UserLib Version - 1.0",True,False,False,"12","BLUE") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""IEX.LogComment('End of Test !!!!',True,False,False,'12','&H0000FF')"".") Then Exit Sub
   On Error Resume Next
   Set prxy = CreateObject("DotNetProxy.Proxy")
   If prxy Is Nothing Then Exit Sub
   prxy.LoadFile(EAPath+"IEX.ElementaryActions.MHCore.dll")
   Set EA = prxy.GetClass("IEX.ElementaryActions.MHCore.Manager")
   If EA Is Nothing Then Exit Sub
   EA.Init gw.GetDotNetGateway,IniFilePath+"CI_enppb6.ini"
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

Sub FirstTimeInstallation

  Set Res = EA.Debug.NavigateTo("FIRST_TIME_INSTALLATION") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""EA.DEBUG.NavigateTo('ABSOLUTE_SCREEN')"".") Then Exit Sub
	If Not Res.CommandSucceeded Then
		'If FailStep("Navigation to Home screen is failed") Then Exit Sub
		 Set Res = IEX.LogComment("Navigation to Home screen is failed !!!!",True,False,False,"12","RED") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""IEX.LogComment('End of Test !!!!',True,False,False,'12','&H0000FF')"".") Then Exit Sub
  Else
     Set Res = IEX.LogComment("Navigation to Home screen !!!!",True,False,False,"12","BLUE") : If Res.CommandExecutionFailed Then If noTest("IEX server reported that the command failed. The command was: ""IEX.LogComment('End of Test !!!!',True,False,False,'12','&H0000FF')"".") Then Exit Sub
  End If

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
