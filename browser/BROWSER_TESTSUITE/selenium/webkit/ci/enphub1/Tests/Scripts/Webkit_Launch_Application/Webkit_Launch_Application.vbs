Sub Main()
	Initialize
'**************************************************************************************************************************************************************************************************************************************************************
'Test Name :Webkit_Launch_Application
	Set Res = IEX.LogComment("Test Name :Webkit_Launch_Application.vbs",True,False,False,"10","BLUE")

'Test Author : Merin Mercy Mathew
	Set Res = IEX.LogComment("Test Author : Shashank S",True,False,False,"10","BLUE")

'Created On : 31/04/2012
	Set Res = IEX.LogComment("Created On : 25/10/2013",True,False,False,"10","BLUE")

'Last Modified :
	Set Res = IEX.LogComment("Last Modified :",True,False,False,"10","BLUE")

'Reviewed by :
	Set Res = IEX.LogComment("Reviewed by : ",True,False,False,"10","BLUE")
'**************************************************************************************************************************************************************************************************************************************************************
'Variables
'**************************************************************************************************************************************************************************************************************************************************************
	Set Res = IEX.StartHideFailures("Initializing all the variables......",True,False,False,10,"BLACK")

	flag =True
	
	Set Res =EA.Debug.Values("BUILD_ROOT",buildroot)
	Set Res =EA.Debug.Values("WEBKIT_FILE_PATH",path)
	Call GetDynamicParam("XML_PATH", xmlpath)
	Call GetDynamicParam("WEBKIT_APPLICATION_TIMEOUT", webkitApplicationTimeout)
	Set res = EA.Debug.Values("OUTPUT_DIRECTORY", diroutput)
	path = buildroot + path
	xmlpath = buildroot + xmlpath
	Batchfilepath = path+"Webkit_Launch.bat"
	KillBatchfilepath = path+"Webkit_Kill.bat"

	webkitApplicationTimeout = Cint(webkitApplicationTimeout)*60
	
	Set Res =EA.Debug.Values("WEBKIT_BOX_IP",webkitBoxIP)

	IEX.ForceHideFailure()

	If flag = True Then
'**************************************************************************************************************************************************************************************************************************************************************
' Pre-req Step: Move to Absolute Screen
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
		StartStep("Pre-req Step: Move to Absolute Screen")
		pass = True
'**************************************************************************************************************************************************************************************************************************************************************
		Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN")
		If Not Res.CommandSucceeded Then
			If FailStep("Failed to move to absolute screen") Then Exit Sub
			pass = False
		End If
		
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
		If pass = True Then
			PassStep("End of pre-req Step")
'**************************************************************************************************************************************************************************************************************************************************************
'Step 1: Navigate to Webkit Application
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
			StartStep("Step 1:  Navigate to Webkit Application")
			pass = True
'**************************************************************************************************************************************************************************************************************************************************************
			
			Set Res = EA.Debug.NavigateTo("LAUNCH_WEBKIT_APPLICATION")
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to launch Webkit Application") Then Exit Sub
				pass = False
			End If

'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
			If pass = True Then
				PassStep("End of Step 1")

'*********************************************************************************************************************************************************************************************************************************
' Step 2:Exit Interactive Application Using Back key and Check whether it has tuned to previously tuned Channel
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
				StartStep("Step 2: Exit Interactive Application Using Back key and Check whether it has tuned to previously tuned Channel")
				pass = True
'**************************************************************************************************************************************************************************************************************************************************************
				Set Res = IEX.SendToIex("GET_DATE_AND_TIME")
				StartTimeInput = Res.ResponseString
				
				RunBatchFile = "EXECUTE_ON_IEX_HOST "&Batchfilepath&" "&path&" "&webkitBoxIP&" "&xmlpath&" "&diroutput&" !@#"&webkitApplicationTimeout&"!@#True"
				Set Res = IEX.SendToIex(RunBatchFile)

				Set Res = EA.Debug.FindTrace("WEBKIT_TEST_COMPLETE",StartTimeInput,5.00000,StoreString)
				If Not Res.CommandSucceeded Then
					If FailStep("Failed to exit from webkit application") Then Exit Sub
					pass = False
				End If

				RunBatchFile = "EXECUTE_ON_IEX_HOST "&KillBatchfilepath&"!@#10!@#True"
				Set Res = IEX.SendToIex(RunBatchFile)

'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
				If pass = True Then
					PassStep("End of Step 2")
				End If 'End of Step 2
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
			End If 'End of Step 1
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
		End If 'End of Prereq Step

'**************************************************************************************************************************************************************************************************************************************************************
'	Selenium Results Comparison Step
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
					Set Res = IEX.LogComment("Verifying results for recommendation!!!")

					Dim oXMLHTTP
					Dim oStream
					Dim path

					Set oXMLHTTP = CreateObject("MSXML2.XMLHTTP.3.0")

					oXMLHTTP.Open "GET", "http://webscape.in.nds.com/webscape/Suraj/songs/images/resultref.xml", False
					oXMLHTTP.Send

					If oXMLHTTP.Status = 200 Then
						Set oStream = CreateObject("ADODB.Stream")
						oStream.Open
						oStream.Type = 1
						oStream.Write oXMLHTTP.responseBody
						oStream.SaveToFile diroutput+"\resultref.xml"						
						oStream.Close
					End If

					Set objDoc = CreateObject("MSXML.DOMDocument")
					objDoc.Load diroutput+"\result.xml"
					Set objDocRef = CreateObject("MSXML.DOMDocument")
					objDocRef.Load diroutput+"\resultref.xml"

					StartStep("Selenium Results: Video Player Tests  ")
					pass = True
					Set objNode = objDoc.selectSingleNode("/resulttest/result[@name='Video Player Tests']")
						myVariable1=objNode.getAttribute("passed") 
							
					Set objRefNode = objDocRef.selectSingleNode("/resulttest/result[@name='Video Player Tests']")
						myVariable2=objRefNode.getAttribute("passed") 

					If myVariable1 >= myVariable2 Then
						PassStep("Test is Passed")
						pass = True
					Else 
						FailStep("Actual Passed = " & myVariable1 & "; Pass Reference = " & myVariable2)
						pass = False
					End If
						
													
					StartStep("Selenium Results: WebContent Tests  ")
					pass = True
					Set objNode = objDoc.selectSingleNode("/resulttest/result[@name='WebContent Test']")
						myVariable1=objNode.getAttribute("passed") 
						
					Set objRefNode = objDocRef.selectSingleNode("/resulttest/result[@name='WebContent Test']")
						myVariable2=objRefNode.getAttribute("passed") 
						
					If myVariable1 >= myVariable2 Then
						PassStep("Test is Passed")
						pass = True
					Else 
						FailStep("Actual Passed = " & myVariable1 & "; Pass Reference = " & myVariable2)
						pass = False
					End If
						
																		
					StartStep("Selenium Results: JSPA API Test  ")
					pass = True
					Set objNode = objDoc.selectSingleNode("/resulttest/result[@name='JSPA API Test Cases']")
						myVariable1=objNode.getAttribute("passed") 
						
					Set objRefNode = objDocRef.selectSingleNode("/resulttest/result[@name='JSPA API Test Cases']")
						myVariable2=objRefNode.getAttribute("passed") 
						
					If myVariable1 >= myVariable2 Then
						PassStep("Test is Passed")
						pass = True
					Else 
						FailStep("Actual Passed = " & myVariable1 & "; Pass Reference = " & myVariable2)
						pass = False
					End If

					
'**************************************************************************************************************************************************************************************************************************************************************
'	Cleanup Step :	Going to Absolute Screen
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
					StartStep("Cleanup Step : Going to Absolute Screen  ")
					pass = True
'**************************************************************************************************************************************************************************************************************************************************************
					Set Res = EA.Debug.NavigateTo("ABSOLUTE_SCREEN")
					If Not Res.CommandSucceeded Then
						If FailStep("Navigation to Absolute Screen in Cleanup Step") Then Exit Sub
					End If

'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
					If pass = True Then
						PassStep("End of Cleanup Step")
					End If
					
	Else
		Set Res = IEX.LogComment("Skipping the test case, because stream info is not found !!!",True,False,False,"12","Red")
	End If
'**************************************************************************************************************************************************************************************************************************************************************
'End of Test
'-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Set Res = IEX.LogComment("End of Test !!!",True,False,False,"12","Blue")
'**************************************************************************************************************************************************************************************************************************************************************
	TearDown
End Sub

'Initialize variables for use by the Test. This Sub MUST be called before any IEX statements in the TEST.
Dim BMP_Set, BMP_Path, EA, TestOptions_UserBitmapPath, TestOptions_UserBitmapSet, TestOptions_TakeSnapshot, TestOptions_SetLogHeader

Sub Initialize()

   If TestOptions_TakeSnapshot = Empty Then TestOptions_TakeSnapshot = True
   If TestOptions_SetLogHeader = Empty Then TestOptions_SetLogHeader = True

   If TestOptions_UserBitmapPath = Empty Then
   	BMP_Path = "C:\Documents and Settings\merinm\Desktop\ZAP_Exit_ITV_Using_BackKey"
   Else
	BMP_Path = TestOptions_UserBitmapPath   
   End If

   If TestOptions_UserBitmapSet = Empty Then
   	BMP_Set = "Generic"
   Else
	BMP_Set = TestOptions_UserBitmapSet
   End If

   IEX.BitmapSet = BMP_Set
   IEX.BitmapSetTable = BMP_Path  & "\ZAP_Exit_ITV_Using_BackKey.xml"
   If TestOptions_SetLogHeader = Empty Or TestOptions_SetLogHeader = True Then IEX.LogHeader "Test: " & "ZAP_Exit_ITV_Using_BackKey" & "."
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


'Webkit'

Function TestResults(myVariable1, myVariable2)
									
	If myVariable1 >= myVariable2 Then
		pass=true
		PassStep("Passed")
	Else 
		pass=false
		FailStep("Pass Reference = " & myVariable1 & "; Actual Passed = " & myVariable2)
	End If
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






