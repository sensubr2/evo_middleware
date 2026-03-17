/* ***************************************************************************
 * Created on Jan 20, 2009
 *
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
 *  Task/Module Name    :  com.nds.droid.framework.testapp.TestCaseController
 *  File Name           :  TestCaseController.java
 *  Author              :  prashanthnh
 *
 *****************************************************************************
 */
package com.nds.droid.framework.testapp;

import java.util.Enumeration;
import java.util.Vector;

import com.nds.droid.framework.util.ResultScreen;

import com.nds.droid.framework.parser.SequenceInfo;
import com.nds.droid.framework.parser.TestCaseInfo;
import com.nds.droid.framework.util.ExtendedReport;
import com.nds.droid.framework.util.ResultAggregator;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.util.TestResult;
import com.nds.droid.framework.parser.TestIDInfo;
import com.nds.epg.droid.RunTimeConfig;
import com.nds.epg.system.SystemManager;


/**
 * The Class TestCaseController. It controls and monitors the execution
 * of test case.
 * 
 * @author prashanthnh
 */
public class TestCaseController extends AsyncController {

    /** The Constant instance. */
    private static final TestCaseController instance = new TestCaseController();

    /** The timer. */
    //private Timer timer = null;

    /** The l t task. */
    //private LocalTimerTask lTTask;

    /** The testCase. */
    private TestCase testCase = null;

    /** The test id. */
    private String testID = null;

    /** The sequence name. */
    private String sequenceName = null;

    /** The testResult. */
    private TestResult testResult = null;

    /** The test case vo. */
    private TestCaseInfo testCaseInfo = null;

    /** The resultAggregator. */
    private ResultAggregator resultAggregator = ResultAggregator.getInstance();

    /** The main screen. */
    
    /** The test case param. */
    TestCaseParam testCaseParam = null;

    /** The no of sequences executed. */
    private int noOfSequencesExecuted = 0;

    /** The STAT e_ start. */
    private final int STATE_START = 0;
    
    /** The STAT e_ init. */
    private final int STATE_INIT = 1;
    
    /** The STAT e_ ini t_ wait. */
    private final int STATE_INIT_WAIT = 2;
    
    /** The STAT e_ execute. */
    private final int STATE_EXECUTE = 3;
    
    /** The STAT e_ execut e_ wait. */
    private final int STATE_EXECUTE_WAIT = 4;
    
    /** The STAT e_ uninit. */
    private final int STATE_UNINIT  = 5;
    
    /** The STAT e_ complete. */
    private final int STATE_COMPLETE = 6;
    
    /** The STAT e_ resume. for Reboot Handling */
    private final int STATE_RESUME = 7;

    /** The STAT e_ resume e_ wait. for Reboot Handling */
    private final int STATE_RESUME_WAIT = 8;
    
    /** The STAT e_ reboot for Reboot Handling */
    private final int STATE_REBOOT = 9;
    
    /** The state. */
    private int state = STATE_START;
    
    /** The previous state. */
    private int previousState = STATE_START;

    private ResultScreen screen;

    private MemAnalyser memoryAnalyser  = null;

    private TestIDInfo idInfo = null;
    
    //changes for reboot handling
    private RunTimeConfig runTimeConfig;
    private int sequenceCnt = 0;
    private int tcCnt = 0;
    private int suiteCnt = 0;
    private boolean isReboot = false;
    private int sResult = 0;

    //Changes for retaining complete report before reboot
    private int finalPassCount = 0;
    private int finalFailCount = 0;
    private int finalErrorCount = 0;
    private int passCount = 0;
    private int failCount = 0;
    private int errorCount = 0;
    
    private static boolean isBoolean = true;
    /**
     * Instantiates a new test case controller.
     */
    private TestCaseController() {

    }

    /**
     * Gets the single instance of TestCaseController.
     * 
     * @return single instance of TestCaseController
     */
    public static TestCaseController getInstance() {
        return instance;
    }

    /**
     * Called by TestHarnessController. It gets the MainScreen instance and
     * creates the new instance of TestResult logger.
     * 
     * @param testCaseInfo the test case object.
     * @param testCaseID the test case name.
     * @param testDescription the test case description.
     * 
     * @return true, if successful
     */
    public boolean initTestCase(TestCaseInfo testCaseInfo, String testCaseID,
            String testDescription) {
        testID = testCaseID;

        TestLog.fwLog("Entering initTestCase");
        
        if(testCaseInfo == null){//Temp has to be moved to Config file parser
            addEmptyTestVector();
        }
        else {
            this.testCaseInfo = testCaseInfo;
        }
        
        TestLog.fwLog("initTestCase: " + testID);
        testResult = new TestResult(testID, testDescription);
        setState(STATE_START);
        setPreviousState(STATE_START);
        testCaseParam = null;

        TestLog.fwLog("Exitng initTestCase");
        
        return true;
    }

    /**
     * Run test case.
     * 
     * @return appropriate error code
     */
    public int runTestCase() {
        boolean isReturnable = false;
        int memoryLeak  = 0;
        //to get and set test report status before and after reboot
        runTimeConfig = new RunTimeConfig();
        if(isBoolean) {
            TestLog.fwLog("get reboot run time config");
            runTimeConfig.getRebootRunTimeConfig();
            setPreviousState(runTimeConfig.getPreviousState());
            isBoolean = false;
        }

        TestLog.fwLog("Entering runTestCase");
        
        while(!isReturnable){
            TestLog.fwLog("runTestCase State: "+getState());
            //setPreviousState(getState());
            switch(getState()){
            case STATE_START:
                if((loadTestCase() == true)) {
                    runTimeConfig = new RunTimeConfig();
                    runTimeConfig.getRebootRunTimeConfig();
                    TestLog.fwLog("runTestCase: reboot flag - " + runTimeConfig.getRebootFlag());
                    //if rebootFlag is true then resume else init
                    if(runTimeConfig.getRebootFlag()) {
                        setState(STATE_RESUME);
                    } else {
                    setState(STATE_INIT);
                    }
                } else {
                    setState(STATE_COMPLETE);
                }
                break;
            case STATE_INIT:
                boolean status = false;
                try{
                    if(screen != null){
                        screen.showMessage("");
                        testCase.setScreen(screen);
                    }
                    if(idInfo.getNativeID() != -1){
                        ((NativeTestCase)testCase).setTestCaseID(idInfo.getNativeID());
                    }
                    if(memoryAnalyser !=null){
                        memoryAnalyser.start();
                    }
                    status = testCase.init(sequenceName, testCaseParam);
                }catch(Throwable th){
                    th.printStackTrace();
                    TestLog.debug("Un Handled Exception in "+testID+" init()");
                }
                if(status){
                    //Check if test case requires reboot
                    isReboot = testCase.getRebootStatus();
                    if(isReboot) {
                        TestLog.fwLog("STATE_INIT: reboot is required");
                        initializeForReboot(STATE_INIT);
                        testResult.flushLogsBeforeReboot(sequenceName);
                    }
                    if(testCase.getState() == TestResult.TC_WAIT) {
                        setState(STATE_INIT_WAIT);
                        //Starting the timer is in the context of 
                        //Testcase itself as test case should be allowed
                        //to call wait() as many number of times as it has to
                        //every time it does that, the existing tiemr has to
                        //be canceled and new one has to be started
                        isReturnable = true;
                    } else if (isReboot){
                        setState(STATE_REBOOT);
                        setPreviousState(STATE_INIT);
                    } else {
                        setState(STATE_EXECUTE);
                    }
                    //Add case for Init Wait aswell
                }else{
                    stopTimer();
                    //testCase.setState(TestResult.TC_ERROR); // OLD: Set ERROR state on init failure
                    // NEW: Convert all ERROR to FAIL - Set FAIL state instead of ERROR to align with TestCase default behavior
                    testCase.setState(TestResult.TC_FAIL);
                    setState(STATE_UNINIT);
                }
                setPreviousState(STATE_INIT);
                break;
            case STATE_INIT_WAIT:
                setPreviousState(STATE_INIT_WAIT);
                if(testCase.getResult() == TestResult.TC_FAIL && testCase.isTestResultSet()){
                    //Explicit FAIL during async init -> abort before execute
                    setState(STATE_UNINIT);
                } else if(isReboot){
                    setState(STATE_REBOOT);
                } else if(testCase.getRebootStatus()){
                    TestLog.fwLog("STATE_INIT_WAIT: reboot is required");
                    initializeForReboot(STATE_INIT);
					testResult.flushLogsBeforeReboot(sequenceName);
					setState(STATE_REBOOT);
					setPreviousState(STATE_INIT);
                }else{
                    setState(STATE_EXECUTE);
                }
                
                break;
            case STATE_RESUME:
                /*
                 * Once reboot scenario is handled, reinitialize runTimeConfig with
                 * default values
                 */
                initializeRunTimeConfigAndWrite(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
                try{
                    if(screen != null){
                        screen.showMessage("");
                        testCase.setScreen(screen);
                    }
                    if(idInfo.getNativeID() != -1){
                        ((NativeTestCase)testCase).setTestCaseID(idInfo.getNativeID());
                    }
                    if(memoryAnalyser !=null){
                        memoryAnalyser.start();
                    }
                    // check if test case is instanceof TestCaseEx
                    // if true then call, TestCase.resume
                    if(testCase instanceof TestCaseEx) {
                        testCase.setRebootStatus(false);
                        ((TestCaseEx)testCase).resume(sequenceName, testCaseParam);
                    }
                }catch(Throwable th){
                    th.printStackTrace();
                    TestLog.debug("Un Handled Exception in "+testID+" init()");
                }
                if(testCase.getState() == TestResult.TC_WAIT)
                {
                    setState(STATE_RESUME_WAIT);
                    //Starting the timer is in the context of 
                    //Testcase itself as test case should be allowed
                    //to call wait() as many number of times as it has to
                    //every time it does that, the existing tiemr has to
                    //be canceled and new one has to be started
                    isReturnable = true;
                } else if(testCase.getRebootStatus()) {
                	/*
            	  	 * Earlier Droid FrameWork was handling only maximum two reboots.
            	  	 * Now Adding this reboot logic in resume method to handle multiple reboots for FrameWork 
            	  	 * Asif k
            	  	 * */
                	TestLog.fwLog("STATE_RESUME: reboot is required");
                    initializeForReboot(STATE_RESUME);
					testResult.flushLogsBeforeReboot(sequenceName);
					setState(STATE_REBOOT);
					
					if((previousState == STATE_INIT) || (previousState == STATE_INIT_WAIT)) {
						setPreviousState(previousState);
	                } else {
	                	setPreviousState(STATE_RESUME);
	                }
                } else if((previousState == STATE_INIT) || (previousState == STATE_INIT_WAIT)) {
                    setState(STATE_EXECUTE);
                } else if((previousState == STATE_EXECUTE) || (previousState == STATE_EXECUTE_WAIT)) {
                    setState(STATE_UNINIT);
                } else if((previousState == STATE_RESUME) || (previousState == STATE_RESUME_WAIT)) {
                	setState(STATE_UNINIT);
                }
                break;
            case STATE_RESUME_WAIT:
            	if(testCase.getRebootStatus()) {
            	  	/*
            	  	 * Earlier Droid FrameWork was handling only maximum two reboots.
            	  	 * Now Adding this reboot logic in resume method to handle multiple reboots for FrameWork
            	  	 * Asif k
            	  	 * */
            		TestLog.fwLog("STATE_RESUME_WAIT: reboot is required");
                    initializeForReboot(STATE_RESUME);
					testResult.flushLogsBeforeReboot(sequenceName);
					setState(STATE_REBOOT);
					
                if((previousState == STATE_INIT) || (previousState == STATE_INIT_WAIT)) {
						setPreviousState(previousState);
	                } else {
	                	setPreviousState(STATE_RESUME_WAIT);
	                }
                } else if((previousState == STATE_INIT) || (previousState == STATE_INIT_WAIT)) {
                    setState(STATE_EXECUTE);
                    setPreviousState(STATE_RESUME_WAIT);
                } else if((previousState == STATE_EXECUTE) || (previousState == STATE_EXECUTE_WAIT)) {
                setState(STATE_UNINIT);
                } else if((previousState == STATE_RESUME) || (previousState == STATE_RESUME_WAIT)) {
                	setState(STATE_UNINIT);
                }
                break;
            case STATE_EXECUTE:
                try{
                    //Set the wait status to the default value
                    // if the Init function had gone on wait state 
                    //it is important to reset the state
                    testCase.setState(TestResult.TC_NO_WAIT);
                    testCase.execute();

                    //Check if test case requires reboot
                    isReboot = testCase.getRebootStatus();
                    if(isReboot) {
                        TestLog.fwLog("STATE_EXECUTE: reboot is required");
                        initializeForReboot(STATE_EXECUTE); 
						testResult.flushLogsBeforeReboot(sequenceName);
                    }
                }catch(Throwable th){
                    th.printStackTrace();
                    TestLog.debug("Un Handled Exception in "+testID+" execute()");
                }
                if(testCase.getState() == TestResult.TC_WAIT)
                {
                    setState(STATE_EXECUTE_WAIT);
                    //Starting the timer is in the context of 
                    //Testcase itself as test case should be allowed
                    //to call wait() as many number of times as it has to
                    //every time it does that, the existing tiemr has to
                    //be canceled and new one has to be started
                    isReturnable = true;
                } else if (isReboot) {
                    setState(STATE_REBOOT);
                    setPreviousState(STATE_EXECUTE);
                } else {
                    setState(STATE_UNINIT);
                }
                break;
            case STATE_EXECUTE_WAIT:
                if(isReboot) {
                    setState(STATE_REBOOT);
                    setPreviousState(STATE_EXECUTE_WAIT);
                } else if(testCase.getRebootStatus()) {
                    TestLog.fwLog("STATE_EXECUTE_WAIT: reboot is required");
                    initializeForReboot(STATE_EXECUTE);
					testResult.flushLogsBeforeReboot(sequenceName);
					setState(STATE_REBOOT);
                    setPreviousState(STATE_EXECUTE_WAIT);
                } else {
                setState(STATE_UNINIT);
                setPreviousState(STATE_EXECUTE_WAIT);
                }
                break;
            case STATE_REBOOT:
                TestLog.fwLog("STATE_REBOOT: reboot is required...");

                //actual rebooting is done here
                TestLog.fwLog("GK: rebooting....");
                SystemManager.getInstance().resetSTB();
            case STATE_UNINIT:
                try{
                    testCase.unInit();
                }catch(Throwable th){
                    th.printStackTrace();
                    TestLog.debug("Un Handled Exception in "+testID+" unInit()");
                }
                int result = testCase.getResult();
                TestLog.fwLog("STATE_UNINIT : " +getPreviousState()+ " & Result :"+result);
                //if(getPreviousState() == STATE_EXECUTE_WAIT || getPreviousState() == STATE_INIT_WAIT ){
                if(testCase.getState() == TestResult.TC_WAIT)
                {
                    //Test Case is still not complete
                    //Framework will terminate the execution by killing timer
                    TestLog.debug("wait timeout");
                    stopTimer();
                    //result = TestResult.TC_ERROR;
                }
                //}
                if(memoryAnalyser !=null){
                memoryLeak = memoryAnalyser.getMemoryLeak();
                }
                testResult.logResult(sequenceName, result, memoryLeak);
                setState(STATE_START);
                break;
            case STATE_COMPLETE:
                finishTestCase();
                isReturnable = true;
                break;
            }
        }
        TestLog.fwLog("Exit runTestCase");
        return 0;
    }


    /**
     * Load test case.
     * 
     * @return true, if successful
     */
    private boolean loadTestCase() {
        boolean isTestCaseLoaded = false;
        TestLog.fwLog("Entering: loadTestCase ");
        SequenceInfo sequenceVector = getSequence();
        if(sequenceVector != null){
            sequenceName = null;
            if(idInfo != null && idInfo.getNativeID() != -1){
                testCase = ObjectGenerator.getTestCase("nativeTestCases.NativeTestCaseExecute");
            }else{  
                testCase = ObjectGenerator.getTestCase(testID);
            }   
            if (testCase != null) {
                sequenceName = sequenceVector.getName();
                if (sequenceName != null) {
                    TestLog.debug("Sequence Name [" + sequenceName + "]");
					testCaseInfo.setCurrentSequenceName(sequenceName);
                }
                testCaseParam = new TestCaseParam(sequenceVector);
				testCaseInfo.setCurrentTestCaseParam(testCaseParam);
                isTestCaseLoaded = true;
            }else {
                TestLog.debug("Err: Class Not Found for TestCase : " +testID);
                //testResult.logResult(sequenceName, TestResult.TC_ERROR, 0); // OLD: Log ERROR for class not found
                // NEW: Convert all ERROR to FAIL - Log FAIL instead of ERROR for missing test case classes
                testResult.logResult(sequenceName, TestResult.TC_FAIL, 0);
            }
        }
        return isTestCaseLoaded;
    }


    /**
     * Gets the sequence .
     * 
     * @return the sequence. 
     */
    private SequenceInfo getSequence() {
        // TODO Auto-generated method stub
        TestLog.fwLog("Entering: getSequenceVector");
        SequenceInfo sequenceInfo = null;
        int localCount = 0;

        if (testCaseInfo != null) {
            TestLog.fwLog("Running SCENARIO : " + testCaseInfo.getName());
            
            Vector sequenceVector = testCaseInfo.getSequenceVector();
            Enumeration en = sequenceVector.elements();
            while (en.hasMoreElements()) {
                sequenceInfo = (SequenceInfo) en.nextElement();
                localCount++;
                if (localCount > noOfSequencesExecuted) {
                    TestLog.fwLog("Next Sequence    : " + sequenceInfo.getName()
                            + "Local Count" + localCount);
                    // If Wait status reported, Break
                    noOfSequencesExecuted = localCount;
                    break;
                    }
                    sequenceInfo = null; 
                }
        }
        return sequenceInfo;
    }

    // Runs all scenario in a given testcase
    /**
     * Called by TestHarnessController. It iterate through all test cases
     * sequences and
     * 
     * @return the int
     */
    /*
    public int runTestCase() {
        int result = TestResult.TC_ERROR;
        int localCount = 0;

        if (testCaseVO != null) {
            Vector sequenceVector = testCaseVO.getSequenceVector();
            Enumeration en = sequenceVector.elements();

            TestLog.fwLog("Running SCENARIO : " + testCaseVO.getName());

            while (en.hasMoreElements()) {
                SequenceVO sequenceVO = (SequenceVO) en.nextElement();
                localCount++;
                if (localCount > noOfSequencesExecuted) {
                    TestLog.fwLog("Next Sequence    : " + sequenceVO.getName()
                            + "Local Count" + localCount);
                    // If Wait status reported, Break
                    result = runTestScenario(testID, sequenceVO);
                    if (result == TestResult.TC_WAIT) {
                        // So as to remember the number of sequences already
                        // executed
                        noOfSequencesExecuted = localCount;
                        TestLog.fwLog("runTestCase: Breaking out");
                        break;
                    }
                    TestLog.fwLog("Next Sequence    : " + result);
                }
            }
        } else if (this.testID != null) {
            // This is the case where we run the testcase even if there is no
            // XML for that particular test case

            TestLog.fwLog("Running Testcase without XML");
            result = runTestScenario(testID, null);
        }

        // Indicate Test Harness Controller that the testcase Excecution is
        // complete
        if (result != TestResult.TC_WAIT) {
            finishTestCase();
        }

        return result;
    }
     */
    
    /**
     * Clean up.
     */
    public void cleanUp() {
        TestLog.fwLog("Entering: TestCaseController cleanUp");
        testResult = null;
        noOfSequencesExecuted = 0;
        testID = null;
        Vector sequenceVector = testCaseInfo.getSequenceVector();
        sequenceVector = null;
        testCaseInfo.cleanup();
        testCaseInfo= null;     

    }

    /**
     * Run test scenario.
     * 
     * @param name the name
     * @param vo the vo
     * 
     * @return the int
     */
    /*
    private int runTestScenario(String name, SequenceVO vo) {
        int result = TestResult.TC_ERROR;
        TestCaseParam tcpObject = null;
        sequenceName = null;

        // TestCase testCase =
        // TestCaseFactory.getInstance().createTestCase(tcpObject.getTestCaseID());
        testCase = ObjectGenerator.getTestCase(name);
        if (testCase != null) {
            if (vo != null) {
                tcpObject = new TestCaseParam(name, vo);
                sequenceName = vo.getName();
            }
            TestLog.fwLog("Run Next Sequence : " + sequenceName);
            // TestLog.debug("TestCase Name: "+name);
            if (sequenceName != null) {
                TestLog.debug("Sequence Name [" + sequenceName + "]");
            }
            try{
            testCase.init(sequenceName, tcpObject);
            testCase.execute();
            }catch(Throwable th){
                th.printStackTrace();
                TestLog.debug("Un Handled Exception - Please revisit the testcase");
            }
            result = testCase.getResult();
            if (result == TestResult.TC_WAIT) {
                TestLog.fwLog("Return value of Poll Call: "
                        + testCase.getTimeOutPeriod());
                // startTimer(testCase.timeOutForCallback);
                mainScreen.draw("Waiting", name);
            } else {
                TestLog.fwLog("No need to wait, Going to next scenario if any");
                testCase.unInit();
                testResult.logResult(sequenceName, result);
                // TestLog.logResult("TestCase: "+TestID);
                // if(sequenceName != null)
                // TestLog.logResult("Sequence Name: "+sequenceName+" Result:
                // "+ErrorNames[result+1]);
                testCase = null;
            }
        } else {
            TestLog.debug("Class Not found");
            result = TestResult.TC_ERROR;
            TestLog.fwLog("ERR: Class Not found for TestCase: " + name);
        }
        return result;
    }
    */
    /**
     * Resume test scenario.
     * 
     * @param name the name
     */
    /*
    private void resumeTestScenario(String name) {
        if (testCase != null) {
            TestLog.fwLog("Resuming TestCase: " + name);
            // MainScreen.draw("Resuming", name);
            int result = testCase.getResult();
            // If the test case hasn't updated the value of the result even till
            // the time out period
            // consider the test case as ERROR.
            if (result == TestResult.TC_WAIT) {
                TestLog.debug("Err: Callback TimeOut");
                //result = TestResult.TC_ERROR; // OLD: Set ERROR on callback timeout
                // NEW: Set FAIL instead of ERROR for consistency with TestCase default
                result = TestResult.TC_FAIL;
            }

            testCase.unInit();

            testResult.logResult(sequenceName, result);
            // TestLog.logResult("TestCase: "+TestID);
            // if(sequenceName != null)
            // TestLog.logResult("Sequence Name: "+sequenceName+" Result:
            // "+ErrorNames[result+1]);

            if (result != TestResult.TC_PASS) {
                TestLog.flushDebug(true);
            } else {
                TestLog.flushDebug(false);
            }

            // MainScreen.draw("Finished", name);
            testCase = null;
        } else {
            TestLog.fwLog("ERR: TestCase Object not found: " + name);
        }
    }
    */
    /**
     * The Class LocalTimerTask.
    private class LocalTimerTask extends TimerTask {
        
        /* (non-Javadoc)
         * @see java.util.TimerTask#run()
         *
        public void run() {
            // if(result == STATUS_SUCCESS || State == STATUS_FAILURE)
            {
                // Resume Test Case
                TestLog.fwLog("Time Out Happened");
                //resumeTestScenario(testID);
                runTestCase();
            }
        }
    }

     * Start timer.
     * 
     * @param TimeOutForCallBack the time out for call back
     * 
     * @return the int
     *
    private int startTimer(long TimeOutForCallBack) {
        TestLog.fwLog("Entering: TestCaseController startTimer");
        TestLog.fwLog("Asking for timer " + noOfSequencesExecuted
                + " Time Out:" + TimeOutForCallBack);
        try {
            if (timer != null) {
                timer.cancel();
                timer = null;
            }

            timer = new Timer();

            if (lTTask != null) {
                lTTask.cancel();
                lTTask = null;
            }

            lTTask = new LocalTimerTask();
            timer.schedule(lTTask, TimeOutForCallBack);
        } catch (IllegalStateException e) {
            e.printStackTrace();
            TestLog.fwLog("Exception Caught:" + e.getMessage());
        }
        return 0;
    }
    */

    /**
     * Finish test scenario.
     */
    private void finishTestScenario() {
    }

    /**
     * Finish test case.
     */
    private void finishTestCase() {
        TestLog.fwLog("Entering: TestCaseController finishTestCase");
        TestLog.fwLog("finishTestCase: " + testID);
 
        // Check if testResult is null
        if(testResult == null) {
            TestLog.fwLog("finishTestCase: testResult is null, cannot finish test case");
            return;
        }

        // Check if testResult.TCSummary is null
        if(testResult.TCSummary == null) {
            TestLog.fwLog("finishTestCase: testResult.TCSummary is null, cannot finish test case");
            return;
        }

        boolean result = true;
        if(testResult.TCSummary.TResult == TestResult.TC_PASS)  {
            result = true;
        }
        else    {
            result = false;
        }
        ExtendedReport testCaseReport = resultAggregator.getTestCaseReport((String) testID, result);
        if(testCaseReport != null)  {
            resultAggregator.addTestCaseSummary(testResult.TCSummary);
            TestHarnessController.getInstance().notifyStatus(
                    TestHarnessController.STATUS_TESTCASE_COMPLETE, (Object)testCaseReport);
        }
    }

    /**
     * Sets the state.
     * 
     * @param state the state to set
     */
    public void setState(int state) {
        this.state = state;
    }
    /**
     * Gets the state.
     * 
     * @return the state
     */
    public int getState() {
        return state;
    }

    /**
     * Sets the previous state.
     * 
     * @param state the state
     */
    public void setPreviousState(int state) {
        this.previousState = state;
    }

    /**
     * Gets the previous state.
     * 
     * @return the previousState
     */
    public int getPreviousState() {
        return previousState;
    }
    
    /**
     * Adds the empty test vector if the in param during init is null
     */
    void addEmptyTestVector (){
        testCaseInfo = new TestCaseInfo();
        testCaseInfo.setName(testID);
        testCaseInfo.setDesc("");
        SequenceInfo sequenceVO = new SequenceInfo();
        sequenceVO.setName("Default");
        sequenceVO.setDesc("Default");
        sequenceVO.setEnable(true);
        testCaseInfo.addSequence(sequenceVO);
    }

    /* (non-Javadoc)
     * @see com.nds.droid.testapp.TestAppListener#notifyStatus(int, java.lang.Object)
     */
    public void notifyStatus(int Status, Object O) {
        TestLog.fwLog("Entering: TestCaseController notifyStatus");
        switch (Status) {
        case STATUS_SUCCESS:
            break;
        case STATUS_RESUME:
        {
            // Resume Test Case
            TestLog.fwLog("Time Out Happened");
            //resumeTestScenario(testID);
            runTestCase();
        }
            break;
        case STATUS_FAILURE:
            break;
    default:
            break;
        }
    }

    /* (non-Javadoc)
     * @see src.com.nds.droid.framework.testapp.AsyncController#setScreen(src.com.nds.droid.framework.util.ResultScreen)
     */
    protected void setScreen(ResultScreen screen) {
        // TODO Auto-generated method stub
        TestLog.fwLog("Entering: setScreen ");
        this.screen = screen;
    }

    protected void setMemoryAnalyser(MemAnalyser memoryAnalyser){
        TestLog.fwLog("Entering: setMemoryAnalyser ");
        this.memoryAnalyser = memoryAnalyser;
    }

    public void setIDInfo(TestIDInfo idInfo){
        this.idInfo = idInfo;
    }

    /**
     * Method to get result aggregator data and to intialize for reboot
     * 
     */
    public void initializeForReboot(int curState) {
        TestLog.fwLog("Entering: initializeForReboot ");
        //Get complete test report data from resultAggregator
        //Get number of test cases already executed
        tcCnt = resultAggregator.getSuiteReport(0).getTotalTestCasesExecuted();
        
        //Get number of test suites already executed
        suiteCnt = resultAggregator.getcompleteReport().getTotalSuiteCount() - 1;

        //Get number of sequences already executed
        sequenceCnt = testResult.TCSummary.TScenarios.size();

        //Get test case result updated by already executed sequences
        sResult = testResult.TCSummary.TResult;

        //Vectors of complete test report
        finalPassCount = resultAggregator.getcompleteReport().getTotalPassCount();
        finalFailCount = resultAggregator.getcompleteReport().getTotalFailCount();
        finalErrorCount = resultAggregator.getcompleteReport().getTotalErrorCount();

        //Vectors of suite report
        passCount = resultAggregator.getSuiteReport(0).getTotalPassCount();
        failCount = resultAggregator.getSuiteReport(0).getTotalFailCount();
        errorCount = resultAggregator.getSuiteReport(0).getTotalErrorCount();

        //Before reboot is pressed, write number of test cases to be skipped in .ini
        initializeRunTimeConfigAndWrite(suiteCnt, tcCnt, sequenceCnt, sResult, finalPassCount, finalFailCount,
                                        finalErrorCount, passCount, failCount, errorCount, curState);

        TestLog.fwLog("Exiting: initializeForReboot ");
    }

    /**
     * method to initialize runTimeConfig object and to invoke write
     * to the .ini file
     *
     * @param suiteCnt
     * @param tcCnt
     * @param sequenceCnt
     * @param sResult
     * @param fPassCount
     * @param fFailCount
     * @param fErrorCount
     * @param passCount
     * @param failCount
     * @param errorCount
     * @param prevState
     */
     public void initializeRunTimeConfigAndWrite(int suiteCnt, int tcCnt, int sequenceCnt, int sResult, int fPassCount,  
                                                 int fFailCount, int fErrorCount, int passCount,
                                                 int failCount, int errorCount, int prevState) {
         TestLog.fwLog("Entering: initializeRunTimeConfigAndWrite ");
         runTimeConfig.setSuiteCount(suiteCnt);
         runTimeConfig.setTestCaseCount(tcCnt);
         runTimeConfig.setSequenceCount(sequenceCnt);
         runTimeConfig.setSResult(sResult);
         runTimeConfig.setFinalPassCount(fPassCount);
         runTimeConfig.setFinalFailCount(fFailCount);
         runTimeConfig.setFinalErrorCount(fErrorCount);
         runTimeConfig.setPassCount(passCount);
         runTimeConfig.setFailCount(failCount);
         runTimeConfig.setErrorCount(errorCount);
         runTimeConfig.setPreviousState(prevState);
         if(prevState != 0) {
             runTimeConfig.setRebootFlag(false);
         }

         TestLog.fwLog(" WriteRunTimeConfig...");
         runTimeConfig.writeRunTimeConfig();    
     }
     protected TestCaseInfo getTestCaseInfo() {
		return testCaseInfo;
	}
}

