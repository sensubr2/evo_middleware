Sub Main()
	Initialize
'************************************************************************************************************************************************************************
'Variables
'************************************************************************************************************************************************************************
'Create unique path to this client-server
	targetFile = IniFilePath+"enphub1.txt"
	FormatFile = IniFilePath+"Clearnv_Format.txt"
	Flashmorepg =  IniFilePath+"CI_mor_epg.txt"

	Set Res = EA.Debug.Values("NUMBER_OF_SCREENSAVER_TIMEOUT",NumberOfOptionsForWait)
   	Set Res = EA.Debug.Values("KEY_SAVE_CHANGES",saveKey)
	Set Res = EA.Debug.Values("PARENTAL_RATING_MAX",PRmax)

	

	StartStep("Step 1: Run clearnvram utility ")
	pass = True
	'************************************************************************************************************************************************************************
	
	Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
	StartTimeInput = Res.ResponseString
	
			
					
	Set Res = EA.Debug.epgFlash(targetFile)
	If Not Res.CommandSucceeded Then
		If FailStep("Failed to flash the target file !!") Then Exit Sub
		Pass = False
	Else
		Set Res = IEX.Wait(10)
		Set Res = 	EA.Debug.epgFlash(FormatFile)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to send clearnvram command!!") Then Exit Sub
			Pass = False
		Else
				Set Res = IEX.LogComment("Runing the clearnvram utility completes !!!",True,False,False,"12","BLUE")

		End If
		
	End If

	If pass = True Then
		PassStep("Step 1")
		'************************************************************************************************************************************************************************
		StartStep("Step 2 : Flash image on the box ")
		pass = True
		'************************************************************************************************************************************************************************
		'Launching Application
		Set Res = EA.Debug.epgFlash(Flashmorepg)
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to flash the image file !!") Then Exit Sub
			Pass = False
		Else
				
				Set Res = EA.Debug.FindTrace("FIRST_TIME_INSTALLATION_SCREEN",StartTimeInput,100.00000,StoreString)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to get first time installation screen!! ") Then Exit Sub
					pass = False
				Else
					Set Res = IEX.LogComment("Got the First time installation screen!!",True,False,False,"12","BLUE")
				End If
		End If

		If pass = True Then
			PassStep("Step 2")
			'************************************************************************************************************************************************************************
			StartStep("Step 3 : Call First time installation ")
			pass = True
			'************************************************************************************************************************************************************************
			Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
			StartTimeInput = Res.ResponseString
			NavFlag = True
			FTIFlag = FirstTimeInstallation()
			If FTIFlag Then
				Set Res = IEX.LogComment("VERIFYING THE CAFE STREAM",False,False,False,"12","BLUE")

				Set Res = EA.Debug.FindTrace("CAFESTREAM",StartTimeInput,0.00000,StoreString)
				If Res.CommandSucceeded Then
					Set Res = IEX.LogComment("First time installation is successfully !!",True,False,False,"12","BLUE")
				Else
					Set Res = EA.Debug.FindTrace("SIGNAL_LOCK_OK_BUTTON",StartTimeInput,10.00000,StoreString)
					If Not Res.CommandSucceeded Then
						If FailStep("Failed to get the signal lock") Then Exit Sub
						pass = False
					Else
						If FailStep("Failed to verify the cafe stream State ") Then Exit Sub
						pass = False
					End If
				End If

				Set Res = IEX.LogComment("VERIFYING THE DEFAULT SCREEN AFTER BOOT UP",False,False,False,"12","BLUE")

				Set res = EA.Debug.FindTrace("DEFAULT_SCREEN_AFTER_BOOT_UP",StartTimeInput,0.00000,StoreString)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to load default screen") Then Exit Sub
					pass = False
				End If

			Else
				If FailStep("Failed to navigate to First time installation !!") Then Exit Sub
				pass = False
			End If

			If pass = True Then
				PassStep("Step 3")
				'************************************************************************************************************************************************************************
				StartStep("Step 4 :  Set Screen saver time to Max and Set parantal rating to Max")
				pass = True
				'************************************************************************************************************************************************************************
				'Move to absolute screen
				NavFlag = Fun_NavigateTo("ABSOLUTE_SCREEN")
				If Not NavFlag Then
					If FailStep("Navigation to Absolute Screen Failed") Then Exit Sub
					pass = False
				End If
				
				Set Res=IEX.SendToIex("GET_DATE_AND_TIME")
				StartTimeInput1 = Res.ResponseString

				NavFlag = Fun_NavigateTo("SCREENSAVER_SETUP")
				If Not NavFlag  Then
					If FailStep("Failed to move to Screen Saver SetUp screen") Then Exit Sub
					pass = False
				End If

				Status = SetMenuOptions("SCREEN_SAVER_WAIT_HIGHLIGHT_7","ON_ENTRY_SCREEN_SAVER_WAIT_7",NumberOfOptionsForWait,StartTimeInput1)
				If Status=2 Then
					NavFlag = Fun_QCSendIRCmd(saveKey,"ON_EXIT_SCREEN_SAVER_WAIT_7",StartTimeInput,EndTimeInput,StoreString,0.00000)
					If Not NavFlag Then
						If FailStep("Failed to set maximum Screen Saver wait time") Then Exit Sub
						pass=False
					End If
				End If
				Set Res = IEX.LogComment("Screensaver wait duration is changed to MAX",False,False,False,"12","BLUE")

				'Move to absolute screen
				NavFlag = Fun_NavigateTo("FULLSCREEN_NAVIGATION")
				If Not NavFlag Then
					If FailStep("Navigation to full Screen Failed") Then Exit Sub
					pass = False
				End If

				Set res=IEX.SendToIex("GET_DATE_AND_TIME")
				StartTimeInput1=res.ResponseString

				NavFlag = Fun_NavigateTo("SET_RATING")
				If Not NavFlag Then
					If FailStep("Navigation to Set Rating failed") Then Exit Sub
					pass = False
				End If

				If setParentalRatingTo(StartTimeInput1,PRmax) = False Then
					If FailStep("Failed to set parental rating to :"&PRmax) Then Exit Sub
					pass = False
				End If

				NavFlag = Fun_NavigateTo("FULLSCREEN_NAVIGATION")
				If Not NavFlag Then
					If FailStep("Failed to goto full screen") Then Exit Sub
					pass = False
				End If

				If pass = True Then
					PassStep("Step 4")
				End If
			End If 'Step 3
		End If ' Step 2
	End If 'step 1
'**************************************************************************************************************************************************************************************************************************************************************
'	End of Test
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	Set Res = IEX.LogComment("End of Mount Script 2  !!!!",True,False,False,"12","BLUE")
	TearDown
End Sub

'Initialize variables for use by the Test. This Sub MUST be called before any IEX statements in the TEST.
Dim BMP_Set, BMP_Path, EA, TestOptions_UserBitmapPath, TestOptions_UserBitmapSet, TestOptions_TakeSnapshot, TestOptions_SetLogHeader

Sub Initialize()

   If TestOptions_TakeSnapshot = Empty Then TestOptions_TakeSnapshot = True
   If TestOptions_SetLogHeader = Empty Then TestOptions_SetLogHeader = True

   If TestOptions_UserBitmapPath = Empty Then
   	BMP_Path = "M:\smithar_DEV_MAIN_IEX_SCRIPTS_EVOLUTION_MAIN\IEX_AUTOMATION\IEX_SCRIPTS_EVOLUTION\enphub1\Tests\Configuration\CI\enphub1_mount"
   Else
	BMP_Path = TestOptions_UserBitmapPath   
   End If

   If TestOptions_UserBitmapSet = Empty Then
   	BMP_Set = "Generic"
   Else
	BMP_Set = TestOptions_UserBitmapSet
   End If

   IEX.BitmapSet = BMP_Set
   IEX.BitmapSetTable = BMP_Path  & "\enphub1_mount.xml"
   If TestOptions_SetLogHeader = Empty Or TestOptions_SetLogHeader = True Then IEX.LogHeader "Test: " & "enphub1_mount" & "."
   'EA Users -  Uncomment this line:
   'Call InitEA(IEX)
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

