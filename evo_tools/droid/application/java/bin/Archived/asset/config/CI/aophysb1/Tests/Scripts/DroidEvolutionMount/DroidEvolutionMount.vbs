Sub Main()
    Initialize
    
    loginValidateFile = IniFilePath+"loginValidateFile.txt"
	dhcpNwFile = IniFilePath+"dhcpNwFile.txt"
	MountFile = IniFilePath+"CI_nfsMount.txt"
	'debugDumpFile = IniFilePath+"DEBUGDUMP_"+TEST_NAME+".txt"
	debugDumpFile = IniFilePath+"DEBUGDUMP.txt"
	targetFile = IniFilePath+"aophysb1.txt"
    FormatFile = IniFilePath+"Clearnv_Format.txt"
    'StreamSyncFile = IniFilePath+"CI_streamsync.txt"
    Flashmorepg =  IniFilePath+"CI_mor_epg.txt"
    Dim fso
	Dim PowerCycleFlag, PowerCycleCount

'************************************************************************************************************************************************************************
	StartStep("Step 1: Check the DebugDump File Created !!")
	pass = True
	'************************************************************************************************************************************************************************
    Set fso = CreateObject("Scripting.FileSystemObject")
    If (fso.FileExists(debugDumpFile)) Then
       Set Res = IEX.LogComment(debugDumpFile & " exists!!!",True,False,False,"12","BLUE")
    Else
       Set Res = IEX.LogComment(debugDumpFile & " File doesn't exists!!!",True,False,False,"12","RED")
	   If FailStep("DEBUGDUMP.txt creation failed") Then Exit Sub
       Pass = False
    End If

	If pass = True Then
		PassStep("Step 1 - Success")
		'************************************************************************************************************************************************************************
		StartStep("Step 2: Do Power Cycle !!")
		pass = True
		'************************************************************************************************************************************************************************
		PowerCycleCount = 1
		PowerCycleFlag = False
		While PowerCycleFlag = False And PowerCycleCount < 6
			Set res=IEX.SendToIex("GET_DATE_AND_TIME")
			StartTimeInput=res.ResponseString

		    Set Res = IEX.SendPowerCycle("POWER_CYCLE")
			If Res.CommandExecutionFailed Then
				Set Res = IEX.LogComment("Count:"&PowerCycleCount,True,False,False,"12","BLUE")
		        PowerCycleCount = PowerCycleCount + 1
		        PowerCycleFlag = False
                Set Res = IEX.Wait(2)
			Else
			   PowerCycleFlag = True
			   PowerCycleCount = 1
			End If
		Wend

        If PowerCycleCount > 5 Then
        	If FailStep("PowerCycle Failed") Then Exit Sub
       	 	pass = False
		Else
	        Set Res = IEX.LogComment("Validate for the Login prompt!!!!!",True,False,False,"12","BLUE")

			Set Res = EA.Debug.FindTrace("LOGIN_PROMPT",StartTimeInput,120.0000,StoreString)
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to Boot up Box after powercycle....!!") Then Exit Sub
				pass =False
			Else
				Set Res = EA.Debug.epgFlash(loginValidateFile)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to send login prompt validation file....!!") Then Exit Sub
				    pass = False
				Else
					Set Res = EA.Debug.FindTrace("LOGIN_PROMPT_VALIDATION",StartTimeInput,50.0000,StoreString)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to validate the Login prompt....!!") Then Exit Sub
				        pass = False
					End If
				End If
			End If
		End If

		If pass = True Then
			PassStep("Step 2 - Success")
			'************************************************************************************************************************************************************************
			StartStep("Step 3 : Acquire IP Dynamically(DHCPCD)!!")
			pass = True
			'************************************************************************************************************************************************************************
			Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	    	StartTimeInput1 = Res.ResponseString

			Set Res = EA.Debug.epgFlash(dhcpNwFile)
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to send DHCPCD command....!!") Then Exit Sub
			    pass = False
			Else
				Set Res = EA.Debug.FindTrace("IP_SERIES",StartTimeInput1,50.0000,StoreString)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to Acquire IP Dynamically....!!") Then Exit Sub
			        pass = False
				End If
			End If

			If pass = True Then
				PassStep("Step 3 - Success")
				'************************************************************************************************************************************************************************
				StartStep("Step 4 : Mounting image on to box!!")
				pass = True
				'************************************************************************************************************************************************************************
				Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
				StartTimeInput1 = Res.ResponseString

				Set Res = EA.Debug.epgFlash(MountFile)
				If Res.CommandSucceeded Then
					Set Res = EA.Debug.FindTrace("MOUNT_SUCCESS",StartTimeInput1,50.0000,StoreString)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to Mount Image onto Box....!!") Then Exit Sub
						pass = False
					End If
				Else
				If FailStep("Failed to send mount command file!!") Then Exit Sub
					pass = False
				End If

				If pass = True Then
					PassStep("Step 4 - Success")
                    '************************************************************************************************************************************************************************
                    StartStep("Step 5: Run the drivers on the box.")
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
				                        PassStep("Step 5")
				        '************************************************************************************************************************************************************************
				                        StartStep("Step 6: Run Stream synch utility ")
				        pass = True
				        '************************************************************************************************************************************************************************
				        'Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
				        'StartTimeInput = Res.ResponseString

				        'Set Res =  EA.Debug.epgFlash(StreamSyncFile)
				        'If Not Res.CommandSucceeded Then
				            'If FailStep("Failed to send stream sync command!!") Then Exit Sub
				            'Pass = False
				        'Else
				        '   Verifying for Stream Syncronisation
				            'Set Res = EA.Debug.FindTrace("STREAM_SYNC",StartTimeInput,7260.0000,StoreString)
				            'If Not Res.CommandSucceeded Then
				                'If FailStep("Failed To Verify Exiting from Stream Sync,  IEX - Stream Sync - Failed") Then Exit Sub
				                'pass = False
				            'Else
				                'Set Res = IEX.LogComment("Runing the Stream synch utility completes !!!",True,False,False,"12","BLUE")
				            'End If
				        'End If

				        If pass = True Then
				                            PassStep("Step 6")
				            '************************************************************************************************************************************************************************
				                            StartStep("Step 7: Run format utility ")
				            pass = True
				            '************************************************************************************************************************************************************************
				            Set Res =   EA.Debug.epgFlash(FormatFile)
				            If Not Res.CommandSucceeded Then
				                If FailStep("Failed to send format command!!") Then Exit Sub
				                Pass = False
				            'Else
				                'Verifying for format completion
				                'Set Res = EA.Debug.FindTrace("FORMAT_END",StartTimeInput,120.0000,StoreString)
				                'If Not Res.CommandSucceeded Then
				                    'If FailStep("Failed To Verify format disk!!!") Then Exit Sub
				                    'pass = False
				                'Else
				                    'Set Res = IEX.LogComment("Runing the format utility completes !!!",True,False,False,"12","BLUE")
				                'End If
				            End If

				            If pass = True Then
				                                PassStep("Step 7")
				                '************************************************************************************************************************************************************************
				                                StartStep("Step 8 : Flash image on the box ")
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
    Set res = IEX.LogComment ("Droid Test Completed",True ,False ,True,"20","blue")
    TearDown
End Sub

'Initialize variables for use by the Test. This Sub MUST be called before any IEX statements in the TEST.
Dim TEST_NAME, BMP_Set, BMP_Path, TestOptions_UserBitmapPath, TestOptions_UserBitmapSet, TestOptions_TakeSnapshot, TestOptions_SetLogHeader

Sub Initialize()

   If TestOptions_TakeSnapshot = Empty Then TestOptions_TakeSnapshot = True
   If TestOptions_SetLogHeader = Empty Then TestOptions_SetLogHeader = True

   If TestOptions_UserBitmapPath = Empty Then
    BMP_Path = "C:\Users\vinaykuma\Desktop\aophysb1\Tests\Scripts\DroidEvolutionMount"
   Else
    BMP_Path = TestOptions_UserBitmapPath   
   End If
   
   TEST_NAME = "DroidEvolutionMount"

   If TestOptions_UserBitmapSet = Empty Then
    BMP_Set = "Generic"
   Else
    BMP_Set = TestOptions_UserBitmapSet
   End If

   IEX.BitmapSet = BMP_Set
   IEX.BitmapSetTable = BMP_Path  & "\DroidEvolutionMount.xml"
   If TestOptions_SetLogHeader = Empty Or TestOptions_SetLogHeader = True Then IEX.LogHeader "Test: " & "DroidEvolutionMount" & ".", false, false, false, 14, "Black"
   UserInit IEX.RemoteHost,IEX.IEXServerNumber

End Sub


'Called when the user inserts a 'StartStep' command
Sub StartStep(StepInfo)

   UserStartStep StepInfo   

End Sub


'Called when the IEX system fails (as opposed to unit under test failure)
Function FailStep(Reason)

   If TestOptions_TakeSnapshot = True Then IEX.GetSnapshot "Step failed. Reason: " + Reason
   FailStep = UserFailStep(Reason)
   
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

Sub ReportToQC(field ,Svalue )
    'is only relevant in IEXecuter
End Sub




'****************************************************************************************
'               The IEX Test User Library               '
'                                           '
'Warning: Do not change the signatures of UserInit() and UserFailStep()         '
'This will make your scripts invalid.                           '
'Use cases:                                     '
'   1. Add custom logic to the default Initialize() and FailStep().         '
'   2. Add subroutines necessary for the execution of the test (or group of tests). '
'****************************************************************************************

'======================================================================================================================
' Use the following variables to control header-footer default settings:
' TestOptions_UserBitmapPath    = Define a custom bitmap path
' TestOptions_UserBitmapSet = Define a custom bitmap set
' TestOptions_TakeSnapshot  = Set to 'False' to prevent IEX Gateway from taking a snapshot when FailStep is called
' TestOptions_SetLogHeader  = Set to 'False' to prevent the IEX Gateway from setting the log header in Initialize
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
    '   Call MountImage()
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
    '   CleanUp : Deleting the items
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

Sub StandAloneInit
    Set args = WScript.Arguments
    Set IEX = CreateObject("IEXGateWay_NET.IEX")
    
    FullTestpath = WScript.ScriptFullName
    TestFolder= Mid(FullTestpath,1,Len(FullTestpath)-(Len(FullTestpath)-InStrRev(FullTestpath,"\"))-1)
    TestName = Mid(FullTestpath,InStrRev(FullTestpath,"\")+1,Len(FullTestpath)-InStrRev(FullTestpath,"\")-4)
    IEX.LogFileName = TestFolder & "\" &  "Logs\" & TestName & ".iexlog"
 
    IEX.RemoteHost = "127.0.0.1"
    IEX.IEXServerNumber = 2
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


