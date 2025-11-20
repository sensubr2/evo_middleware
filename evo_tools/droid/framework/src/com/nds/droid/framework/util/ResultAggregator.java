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
 *  Task/Module Name    :  com.nds.droid.framework.util.ResultAggregator
 *  File Name           :  ResultAggregator.java
 *  Author              :  basavantak & prashanthnh
 *
 *****************************************************************************
 */
package com.nds.droid.framework.util;

import com.nds.epg.droid.RunTimeConfig;

/*
 * @(#)Logger.java
 */


public class ResultAggregator {
    private static ResultAggregator instance = null; 

    private String ErrorNames[] = { "Error", "Pass", "Fail" };

    private String suiteName;

    private String text;

    // private Vector SuiteSummary;
    private int passCount = 0;

    private int failCount = 0;

    private int errorCount = 0;

    private short finalPassCount = 0;

    private short finalFailCount = 0;

    private short finalErrorCount = 0;

    private short noOfSuites = 0;
    
    private boolean isInitiated;

	private boolean isRebootFlag = false;

    //to get reboot run time config after reboot
    private RunTimeConfig runTimeConfig = new RunTimeConfig();

    private long suiteStartTime = 0;

    private long suiteEndTime = 0;

    private long totalStartTime = 0;

    private long totalEndTime = 0;

    public static ResultAggregator getInstance() {
    TestLog.fwLog("Entering ResultAggregator: getInstance");
    if(instance == null)
        instance = new ResultAggregator();
    return instance;
    }

        /**
     * called from TestHarnessController with reboot flag
     * true if reboot scenario else with false
         * @param isReboot
     */
    public void init(boolean isReboot){
        isRebootFlag = isReboot;
        if(!isInitiated && !isReboot)
        {
            totalStartTime = System.currentTimeMillis();
            TestLog.logResult("<?xml version=\"1.0\" ?>");
            TestLog
            .logResult("<?xml-stylesheet type=\"text/xsl\" href=\"Result.xsl\" ?>");
            TestLog.logResult("<TestSummary>");
            isInitiated = true;
        }
        //if reboot scenario get private vector suite summary from
        //DroidRunTimeConfig.ini and initialize with retreived values
        if(isReboot) {
                        runTimeConfig.getVectorRunTimeConfig();
            finalPassCount = (short )runTimeConfig.getFinalPassCount();
                        TestLog.fwLog("finalPassCount: " + finalPassCount);
            finalFailCount = (short )runTimeConfig.getFinalFailCount();
                        TestLog.fwLog("finalFailCount: " + finalFailCount);
            finalErrorCount = (short )runTimeConfig.getFinalErrorCount();
                        TestLog.fwLog("finalErrorCount: " + finalErrorCount);
            passCount = runTimeConfig.getPassCount();
                        TestLog.fwLog("passCount: " + passCount);
            failCount = runTimeConfig.getFailCount();
                        TestLog.fwLog("failCount: " + failCount);
            errorCount = runTimeConfig.getErrorCount();
                        TestLog.fwLog("errorCount: " + errorCount);
            noOfSuites = (short )runTimeConfig.getSuiteCount();
        }
    }
    
    public void unInit(){
        if(isInitiated){
            isInitiated = false;
        }
    }
    private ResultAggregator() {
    TestLog.fwLog("Entering ResultAggregator: constructor");
    // SuiteSummary = new Vector();
    }

    public void startSuite(String suiteName, String suiteDiscreption) {
        TestLog.fwLog("Entering ResultAggregator: startSuite");
        suiteStartTime = System.currentTimeMillis();
		if(!isRebootFlag) {
        TestLog.logResult("<Suite name=\"" + suiteName + "\" disc=\""
                + suiteDiscreption + "\">");
		} else {
            isRebootFlag = false;
        }
        noOfSuites++;
        this.suiteName = suiteName;
    }

    public long getStatusCount() {
    long statusCount = 0;
    TestLog.fwLog("Entering ResultAggregator: getStatusCount");

    statusCount = noOfSuites;
    statusCount = (statusCount << 16) + finalErrorCount;
    statusCount = (statusCount << 16) + finalFailCount;
    statusCount = (statusCount << 16) + finalPassCount;

    return statusCount;
    }

    public void addTestCaseSummary(TestCaseSummary TCS) {

    TestLog.fwLog("Entering ResultAggregator: addTestCaseSummary");
    TCS.endTime = System.currentTimeMillis();
    long executionTimeMs = TCS.endTime - TCS.startTime;
    // private Vector SuiteSummary;
    if (TestResult.TC_PASS == TCS.TResult) {
        passCount++;
        finalPassCount++;
    } else if (TestResult.TC_ERROR == TCS.TResult) {
        finalErrorCount++;
        errorCount++;
    } else if (TestResult.TC_FAIL == TCS.TResult) {
        finalFailCount++;
        failCount++;
    } else {
        // If at all there is some erratic value
        TCS.TResult = TestResult.TC_ERROR;
        finalErrorCount++;
        errorCount++;
    }
    TestLog.logResult("<Result>" + ErrorNames[(TCS.TResult + 1)]);
    TestLog.logResult("</Result>");
    TestLog.logResult("<ExecutionTime>" + executionTimeMs + "</ExecutionTime>");
    if (TCS.TResult != TestResult.TC_PASS) {
        TestLog.flushDebug(true);
    } else {
        TestLog.flushDebug(false);
    }
    TestLog.logResult("<MemoryLeak>" + TCS.memoryLeak);
    TestLog.logResult("</MemoryLeak>");
    
    TestLog.logResult("</TestCase>");
    }

    // Will be used in futture, please do not delete
    /*
     * private void showResult(String Name) { TestLog.logResult("Test Summary
     * for Suite:" +suiteName); Enumeration en;
     * 
     * if(suiteName.equals(Name) && !SuiteSummary.isEmpty()) { en =
     * SuiteSummary.elements(); TestLog.fwLog("SuiteSummary.size :"
     * +SuiteSummary.size()); while(en.hasMoreElements()) { TestCaseSummary TCS
     * = (TestCaseSummary)en.nextElement(); if(TestCase.TC_PASS == TCS.TResult)
     * { passCount++; }else if (TestCase.TC_ERROR == TCS.TResult) {
     * errorCount++; }else if (TestCase.TC_FAIL == TCS.TResult) { failCount++; }
     * else { TCS.TResult = TestCase.TC_ERROR; errorCount++; }
     * TestLog.logResult(TCS.TTestCaseID+"\t\t"+ErrorNames[(TCS.TResult + 1)]);
     * } } //At the end of each suite update the error, fail and pass count to
     * final error, fail and pass count finalErrorCount += errorCount;
     * finalFailCount += failCount; finalPassCount += passCount; }
     */
    /*
     * To dispaly the total number of test cases executed and count of pass,
     * fail and error. This will be called at the end of execution of all test
     * suites
     */
    public void displayEndSummary() {
    TestLog.fwLog("Entering ResultAggregator: displayEndSummary");
    totalEndTime = System.currentTimeMillis();
    long totalExecutionTimeMs = totalEndTime - totalStartTime;
    int totalTestCasesExecuted = finalPassCount + finalFailCount
        + finalErrorCount;
    TestLog.logResult("<EndSummary ");
    // TestLog.logResult("+++Final Summary+++");
    TestLog.logResult("TotalSuiteCount=\"" + noOfSuites + "\"");
    TestLog.logResult("TotalTestCaseCount=\"" + totalTestCasesExecuted
        + "\"");
    TestLog.logResult("TotalPassCount=\"" + finalPassCount + "\"");
    TestLog.logResult("TotalFailCount=\"" + finalFailCount + "\"");
    TestLog.logResult("TotalErrorCount=\"" + finalErrorCount + "\"");
    TestLog.logResult("TotalExecutionTime=\"" + totalExecutionTimeMs + "\">");
    TestLog.logResult("</EndSummary>");

    TestLog.logResult("</TestSummary>");
    }

    /*
     * To dispaly the total number of test cases executed and count of pass,
     * fail and error. This will be called at the end of execution of each test
     * suites
     */
    private void displaySuiteSummary(String suiteName) {
    int totalTestCasesExecuted = passCount + failCount + errorCount;
    suiteEndTime = System.currentTimeMillis();
    long suiteExecutionTimeMs = suiteEndTime - suiteStartTime;

    TestLog.fwLog("Entering ResultAggregator: displaySuiteSummary");

    TestLog.logResult("<SuiteSummary ");
    TestLog.logResult("TestCaseCount=\"" + totalTestCasesExecuted + "\"");
    TestLog.logResult("PassCount=\"" + passCount + "\"");
    TestLog.logResult("FailCount=\"" + failCount + "\"");
    TestLog.logResult("ErrorCount=\"" + errorCount + "\"");
    TestLog.logResult("SuiteExecutionTime=\"" + suiteExecutionTimeMs + "\" >");
    TestLog.logResult("</SuiteSummary>");
    }

    private void clean() {
    TestLog.fwLog("Entering ResultAggregator: clean");
    suiteName = null;
    // SuiteSummary.removeAllElements();//Empty the hash table
    /* Reset pass,fail,error counters after complition each suite execution */
    passCount = failCount = errorCount = 0;
    }

    public void endSuite(String suiteName) {
    TestLog.fwLog("Entering ResultAggregator: endSuite");

    if (suiteName != null) {
        // showResult(suiteName);
        displaySuiteSummary(suiteName);
        clean();
        TestLog.logResult("</Suite>\n");
    }
    }

    public ExtendedReport getSuiteReport(int scenario) {
        int totCount = passCount+failCount+errorCount;
        boolean suiteResult = true;
        if((failCount > 0) || (errorCount > 0)) {
            suiteResult = false;
        }
        return new ExtendedReport(passCount, failCount, errorCount, totCount, 1, suiteName, scenario, suiteResult) ;
    }

    public ExtendedReport getcompleteReport() {
        // TODO Auto-generated method stub
        boolean completeResult = true;
        int finalTestCaseCount = finalPassCount + finalFailCount + finalErrorCount;
        if((finalFailCount > 0) || (finalErrorCount > 0))   {
            completeResult = false;
        }
        return new ExtendedReport(finalPassCount, finalFailCount, finalErrorCount, finalTestCaseCount, noOfSuites, "complete", ExtendedReport.COMPLETE_REPORT, completeResult );
    }

    public ExtendedReport getTestCaseReport(String testCaseName, boolean result) {
        // TODO Auto-generated method stub
        return new ExtendedReport(0, 0, 0, 0, 0, testCaseName, ExtendedReport.TESTCASE_REPORT, result);
    }
}
