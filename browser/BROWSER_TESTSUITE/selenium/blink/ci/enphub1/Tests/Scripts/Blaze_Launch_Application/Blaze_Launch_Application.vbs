Sub Main()
	Initialize
'**************************************************************************************************************************************************************************************************************************************************************
'Test Name :Webkit_Launch_Application
	Set Res = IEX.LogComment("Test Name :Blaze_Launch_Application.vbs",True,False,False,"10","BLUE")

'Test Author : Merin Mercy Mathew
	Set Res = IEX.LogComment("Test Author : Suraj Naik",True,False,False,"10","BLUE")

'Created On : 31/04/2012
	Set Res = IEX.LogComment("Created On : 30/06/2014",True,False,False,"10","BLUE")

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
	Batchfilepath = path+"Blaze_Launch.bat"
	KillBatchfilepath = path+"Blaze_Kill.bat"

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
			StartStep("Step 1:  Navigate to Blaze Application")
			pass = True
'**************************************************************************************************************************************************************************************************************************************************************
			
			Set Res = EA.Debug.NavigateTo("LAUNCH_WEBKIT_APPLICATION")
			If Not Res.CommandSucceeded Then
				If FailStep("Failed to launch Blaze Application") Then Exit Sub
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
				
				If Res.CommandSucceeded Then
                    Set Res = IEX.SendIRCommand("CLEAR",timeStamp)
                End If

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
					
					baseResultUrl = "http://webscape/ci-automation/selenium-results"

					Set oXMLHTTP = CreateObject("MSXML2.XMLHTTP.3.0")

					oXMLHTTP.Open "GET", baseResultUrl + "/blaze_result_ref.xml", False
					oXMLHTTP.Send
					
					If oXMLHTTP.Status = 200 Then
						Set oStream = CreateObject("ADODB.Stream")
						oStream.Open
						oStream.Type = 1
						oStream.Write oXMLHTTP.responseBody
						oStream.SaveToFile diroutput+"\blaze_result_ref.xml"
						oStream.Close
					End If
					
					StartStep("Blaze Selenium Test Results")
					pass = True
					Set objXMLReferenceDoc = CreateObject("Msxml2.DOMDocument.3.0") 
					objXMLReferenceDoc.async = false
					objXMLReferenceDoc.load(diroutput+"\blaze_result_ref.xml")
					Set ReferenceDocRoot = objXMLReferenceDoc.documentElement
					Set ReferenceDocResultList = ReferenceDocRoot.getElementsByTagName("result")


					Set objXMLCurrentDoc = CreateObject("Msxml2.DOMDocument.3.0") 
					objXMLCurrentDoc.async = false
					objXMLCurrentDoc.load(diroutput+"\result.xml")
					Set CurrentDocRoot = objXMLCurrentDoc.documentElement  

					xml_result = "Test is Passed"
					For Each Elem In ReferenceDocResultList 
					   Set CurrentElement = objXMLCurrentDoc.selectSingleNode(".//result[@name = '" + Elem.getAttribute("name") + "']")
					   'Gettting the test name if test fails'
					   xml_test_name = Elem.getAttribute("name")
					   'Compare the current passed value with the stored value
					   if (Int(CurrentElement.getAttribute("total")) - Int(Elem.getAttribute("total")) Or Abs(Int(CurrentElement.getAttribute("passed")) - Int(Elem.getAttribute("passed"))) > 2) Then
						 FailStep("Test is Failed for PI Recom = " & xml_test_name)
						 pass = False
						'Braek the loop if one of the tests fail'
						 Exit For
					   End If
					Next
					PassStep("Test is Passed for PI Recom")
					pass = True

					StartStep("Saving latest results to webscape")
					pass = True

					If xml_result = "Test is Passed" Then
					  'Post the New result.xml to the server if the test is passed
					  Set objFSO = CreateObject("Scripting.FileSystemObject")
					  Set objFile = objFSO.OpenTextFile(diroutput+"\result.xml", 1)
					  strContents = objFile.ReadAll
					  Set xmlhttp = CreateObject("Microsoft.XMLHTTP")
					  xmlhttp.open "POST" , baseResultUrl + "/update-ref.php",False
					  xmlhttp.send strContents
					End If
						
																		
					'StartStep("Selenium Results: JSPA API Test  ")
					'pass = True
					'Set objNode = objDoc.selectSingleNode("/resulttest/result[@name='JSPA API Test Cases']")
						'myVariable1=objNode.getAttribute("passed") 
						
					'Set objRefNode = objDocRef.selectSingleNode("/resulttest/result[@name='JSPA API Test Cases']")
						'myVariable2=objRefNode.getAttribute("passed") 
						
					'If myVariable1 >= myVariable2 Then
						'PassStep("Test is Passed")
						'pass = True
					'Else 
						'FailStep("Actual Passed = " & myVariable1 & "; Pass Reference = " & myVariable2)
						'pass = False
					'End If
					
					'StartStep("Sending mail")
				
				    'StatusString="Failed"
					
					'pass = True
                    'Set objFSO = CreateObject("Scripting.FileSystemObject")
					'Set objFile = objFSO.OpenTextFile ("ci_report_mailer_template.html")
					'mailBody = objFile.ReadAll
					'Set objNode = objDoc.selectSingleNode("/resulttest/result[@name='Video Player Tests']")
					    'VideoTotal=objNode.getAttribute("total")
						'VideoPassed=objNode.getAttribute("passed")
						'VideoFailed=objNode.getAttribute("failed")
					
					'Set objNode = objDoc.selectSingleNode("/resulttest/result[@name='WebContent Test']")
						'WebContentTotal=objNode.getAttribute("total")
						'WebContentPassed=objNode.getAttribute("passed")
						'WebContentFailed=objNode.getAttribute("failed")	
						
					'If VideoPassed >=myVariable1 And WebContentPassed>=myVariable3 Then
							'StatusString = "Passed"
					'End If
                  																
					'mailBody = Replace(mailBody, "{{WEB_CONTENT_TOTAL}}", WebContentTotal)
					'mailBody =  Replace(mailBody, "{{WEB_CONTENT_PASSED}}", WebContentPassed)
					'mailBody =  Replace(mailBody, "{{WEB_CONTENT_FAILED}}", WebContentFailed)
					'mailBody =  Replace(mailBody, "{{VIDEO_CONTENT_TOTAL}}", VideoTotal)
					'mailBody =  Replace(mailBody, "{{VIDEO_CONTENT_PASSED}}", VideoPassed)
					'mailBody =  Replace(mailBody, "{{VIDEO_CONTENT_FAILED}}", VideoFailed)

					'Set objXMLDoc = CreateObject("Msxml2.DOMDocument.3.0") 
					'objXMLDoc.async = false
					'Set Root = objXMLDoc.documentElement 

					'Send email
					'Set objEmail          = CreateObject("CDO.Message")
					'objEmail.From       = "surnaik@cisco.com"
					'objEmail.To           = "cheetah_browser@cisco.com"
					'objEmail.To           = "surnaik@cisco.com"
					'objEmail.Subject    = "Blink Selenium test results " & StatusString
					'objEmail.HTMLBody = mailBody
					'objEmail.AddAttachment "D:\Working_Documents\BLINK\ci\enphub1\Tests\Scripts\Blaze_Launch_Application\cc_inst.log"    'NOTE: DO NOT USE AN "=" SIGN AFTER "AddAttachment"
					'objEmail.Configuration.Fields.Item ("http://schemas.microsoft.com/cdo/configuration/sendusing") = 2
					'objEmail.Configuration.Fields.Item ("http://schemas.microsoft.com/cdo/configuration/smtpserver") = "xchcasha.cisco.com" 
					'objEmail.Configuration.Fields.Item ("http://schemas.microsoft.com/cdo/configuration/smtpserverport") = 25
					'objEmail.Configuration.Fields.Update
					'objEmail.Send
					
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






