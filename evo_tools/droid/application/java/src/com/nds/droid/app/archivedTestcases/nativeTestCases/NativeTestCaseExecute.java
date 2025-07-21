package com.nds.droid.app.testcases.nativeTestCases;

import java.util.Vector;
import com.nds.droid.framework.parser.ParameterInfo;
import com.nds.droid.framework.testapp.NativeTestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.NativeTestCaseExecutor;
import com.nds.epg.droid.NativeTestCaseStatusListener;
import com.nds.epg.droid.NativeParam;
import com.nds.droid.framework.parser.ParameterInfo;


public class NativeTestCaseExecute extends NativeTestCase {

	private TestCaseParam tcp;
	private NativeTestCaseExecutor droidTestExecutor = new NativeTestCaseExecutor();

    NativeTestCaseListener testcaselistener = null;

    private Vector vector = null;

	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside NativeTestcase :init ");

		droidTestExecutor.registerNativeTestCaseStatusListener(testcaselistener = new NativeTestCaseListener());

		tcp = param;

		if(tcp != null) {
		
			Vector paramVector = tcp.getParamVector();

			if(paramVector != null){

				int size = paramVector.size();

				vector = new Vector();

				for (int i = 0; i < size; i++) {
				    ParameterInfo paramInfo = (ParameterInfo) paramVector.elementAt(i);
					NativeParam nativeParam = new NativeParam();
				    nativeParam .setName(paramInfo.getName());
				    nativeParam.setType(paramInfo.getType());
					if(nativeParam.getType() == 1)
				   			 nativeParam.setIntValue(paramInfo.getValue());
					else if(nativeParam.getType() == 2)
							nativeParam.setStringValue(paramInfo.getValue());
				    
				    vector.addElement(nativeParam);
				}		
		      }		
	   	}

   		return true;
				
	}

	
	public void execute() {
		TestLog.debug("Inside NativeTestcase : execute");

		int retValue;

		retValue = droidTestExecutor.executeNativeTestCase(testCaseID, vector);

		TestLog.debug("Result is : " + retValue);

		if(retValue == PASS)
		{
			setResult(PASS);
			TestLog.debug("TestCase Passed");
		}
		else if (retValue == FAIL)
		{
			setResult(FAIL);
			TestLog.debug("TestCase Failed");
		}
		else if(retValue > 1) 
		{
			stall(retValue);
			TestLog.debug("Wait for : " + retValue + " s");
		}
		else
		{
			TestLog.debug("TestCase Error");
		}	

	}

	
	public class NativeTestCaseListener implements NativeTestCaseStatusListener {

		public void nativeTestCaseStatus(int testcaseID, int testcaseStatus) {

			TestLog.debug("Got Test Case Status call back for the Test Case ID: " + testcaseID);

			if (testcaseStatus == PASS)
			{
				TestLog.debug("Test Case is passed");
				setResult(PASS);
			}
			else if (testcaseStatus == FAIL)
			{
				TestLog.logResult("Test Case is failed");
				setResult(FAIL);
			}
			else
			{
				TestLog.debug("Test Case execution error");
			}
			try{
				stall(0);
			}
			catch(Exception e){
				TestLog.debug("Exception caught in stall " + e.getMessage());
			}	
		}
	}

    public void unInit() {

	TestLog.debug("Inside unInit");

	droidTestExecutor.stopNativeTestCase(testCaseID);

	droidTestExecutor.deRegisterNativeTestCaseStatusListener(testcaselistener);

	droidTestExecutor = null;

	testcaselistener  = null;
    }

	
}




