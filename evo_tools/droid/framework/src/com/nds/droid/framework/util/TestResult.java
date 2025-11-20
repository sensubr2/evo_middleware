/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.framework.util.TestResult
 *  File Name           :  TestResult.java
 *  Author              :  basavantak & prashanthnh
 *
 *****************************************************************************
 */
/*
 * Created on Jan 29, 2009
 *
 * TODO To change the template for this generated file go to
 * Window - Preferences - Java - Code Style - Code Templates
 */
package com.nds.droid.framework.util;

import java.util.Vector;
import com.nds.epg.droid.RunTimeConfig;


/**
 * @author Prashanthnh
 * 
 *         TODO To change the template for this generated type comment go to
 *         Window - Preferences - Java - Code Style - Code Templates
 */
public class TestResult {
    private SequenceResult SResult;
    public TestCaseSummary TCSummary;
    private boolean wasThereAFail = false;
    private boolean isBoolean = false;
    private RunTimeConfig runTimeConfig = new RunTimeConfig(); //For Droid2.0
    private String ErrorNames[] = { "Error", "Pass", "Fail" };
    public static final int TC_ERROR = -1;
    public static final int TC_FAIL = 1;
    public static final int TC_PASS = 0;
    public static final int TC_NO_WAIT = TC_ERROR;
    public static final int TC_WAIT = 2;

    public TestResult(String testCaseID, String discreption) {
	TestLog.fwLog("Entering TestResult: constructor");
	SResult = new SequenceResult();
	TCSummary = new TestCaseSummary();

	TCSummary.TTestCaseID = testCaseID;
	TCSummary.TScenarios = new Vector();
	TCSummary.startTime = System.currentTimeMillis();
    /* This is to control extra logging of same logs after reboot*/
    if(isBoolean == false) {
        runTimeConfig.getRebootRunTimeConfig();
        isBoolean = true;
    }
    if(!runTimeConfig.getRebootFlag()) {
	TestLog.logResult("<TestCase name=\"" + TCSummary.TTestCaseID
		+ "\" disc=\"" + discreption + "\">");
    } else {
        if(runTimeConfig.getSequenceCount() > 0) {
            int result = runTimeConfig.getSResult();
            int seqCount = runTimeConfig.getSequenceCount();
            if (result != TC_PASS) {
                wasThereAFail = true;
                TCSummary.TResult = (result == 1) ? TC_FAIL:((result == 2)? TC_WAIT: TC_ERROR);
            }
            TCSummary.TScenarios.setSize(seqCount);
        }
    }
    }

    public void logResult(String sequenceName, int result, int memoryLeak) {
	TestLog.fwLog("Entering TestResult: logResult");
	TestLog.fwLog("logResult TestCase :" + TCSummary.TTestCaseID
		+ " result : " + result);
	try {
	    // if(result > TestCase.TC_PASS)
	    // result = TestCase.TC_ERROR;

	    if (result != TestResult.TC_PASS) {
		wasThereAFail = true;
		TCSummary.TResult = result;
	    } else {
		if (!wasThereAFail) {
		    TCSummary.TResult = result;
		}
	    }
	    if(memoryLeak > 0){
			TCSummary.memoryLeak = true;
          }
	    SResult.SequenceID = sequenceName;
	    SResult.Result = result;
	    SResult.memoryLeak = memoryLeak;
	    TCSummary.TScenarios.addElement(SResult);

	    if (sequenceName != null) {
		// TestLog.logResult("TestCase: "+TCSummary.TTestCaseID);
		TestLog.logResult("<Sequence name=\" " + sequenceName
			+ "\" result=\" " + ErrorNames[result + 1] + "\">");
		if ((SResult.Result != TestResult.TC_PASS) || (memoryLeak > 0)) {
		    TestLog.flushDebug(true);
		} else {
		    TestLog.flushDebug(false);
		}
		TestLog.logResult("<MemLeakValue>" + memoryLeak );
		TestLog.logResult("</MemLeakValue>");
		TestLog.logResult("</Sequence>");
	    }

	    TestLog.fwLog("TestResult::logResult Number of Scenarios: "
		    + TCSummary.TScenarios.size());
	} catch (Exception e) {
	    e.printStackTrace();
	}
    }

	public void flushLogsBeforeReboot( String sequenceName ) {
	TestLog.fwLog("Entering TestResult: flushLogsBeforeReboot");
	TestLog.fwLog("flushLogsBeforeReboot TestCase :" + TCSummary.TTestCaseID);

    TestLog.flushDebug(true);
    TestLog.fwLog("TestResult::flushLogsBeforeReboot Number of Scenarios: "
		    + TCSummary.TScenarios.size());
    }

    public void cleanUp() {
	TestLog.fwLog("Entering TestResult: cleanUp");

	TCSummary.TScenarios = null;
	TCSummary = null;
	SResult = null;
    }
}
