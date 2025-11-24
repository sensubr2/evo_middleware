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
 *  Task/Module Name    :  com.nds.droid.framework.testapp.TestHarnessController
 *  File Name           :  TestHarnessController.java
 *  Author              :  prashanthnh
 *
 *  Note: Minor update to trigger L3 test detection in PR workflow
 *****************************************************************************
 */
package com.nds.droid.framework.testapp;

import java.io.IOException;
import java.util.Enumeration;
import java.util.Vector;

import com.nds.droid.framework.parser.ConfigFileParser;
import com.nds.droid.framework.parser.SimpleElement;
import com.nds.droid.framework.parser.SimpleElementIterator;
import com.nds.droid.framework.parser.SuiteInfo;
import com.nds.droid.framework.parser.TestCaseInfo;
import com.nds.droid.framework.util.ExtendedReport;
import com.nds.droid.framework.util.Logger;
import com.nds.droid.framework.util.Report;
import com.nds.droid.framework.util.ResultAggregator;
import com.nds.droid.framework.util.ResultScreen;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.util.TestResult;
import com.nds.droid.framework.parser.TestIDInfo;
import com.nds.epg.droid.RunTimeConfig;
import com.nds.droid.framework.parser.SequenceInfo;

/**
 * The Class TestHarnessController. It executes, controls and monitors suite.
 * 
 * @author prashanthnh
 * 
 */
public class TestHarnessController extends AsyncController {

    /** The Constant instance. */
    private static final TestHarnessController instance = new TestHarnessController();

    /** The resultAggregator. */
    private ResultAggregator resultAggregator = null; 

    /** The suite id tag. */
    private String suiteIDTag = "config/testcases/";

	/** The suite id tag 2 */
	private String suiteIDTag1 = "/NDS/config/testcases/";

    /** The stress suite id tag */
    private String stressSuiteIDTag = "config/testcases/StressTest/";

    /** The stress suite id tag 1 */
    private String stressSuiteIDTag1 = "/NDS/config/testcases/StressTest/";

    /** The stress suite test names. */
    private Vector stressSuiteTestNames = new Vector();

    /** The Constant to read environment variables for selective test execution. */
	private static final int MAX_DROID_STRESS_NAMES_EXPORT_VARIABLES = 10;


    /** The master config path. */
    private String masterConfigPath = null;

    /** The master config parser. */
    private ConfigFileParser masterConfigParser = null;

    /** The master config se. */
    private SimpleElement masterConfigElement = null;

    /** The client config parser. */
    private ConfigFileParser clientConfigParser = null;

    /** The client config se. */
    private SimpleElement clientConfigElement = null;

    /** The client file name. */
    private String clientFileName = null;

    /** The current suite name. */
    private String currentSuiteName = null;

    /** The se iterator. */
    private SimpleElementIterator seIterator = null;

    /** The test case controller. */
    private TestCaseController testCaseController = null;

    /** The current suite. */
    private Suite currentSuite = null;

    ResultScreen screen = null;

    private TestEndListener testProgressListener = null;    


    public TestIDInfo idInfo = null;

    private SimpleElement masterConfigList = null;

    private ConfigFileParser linkConfigParser;

	public RunTimeConfig runTimeConfig = new RunTimeConfig();

    /** flag to know if reboot has happened */
    private boolean rebootFlag = false;

    /** number of suites to be skipped from execution after reboot */
    private int suiteCount = 0;

    /** number of test cases to be skipped from execution after reboot */
    private int testCaseCount = 0;
    
    /** number of sequences of test cases to be skipped from execution after reboot */
    private int sequenceCount = 0;
    
    /**
     * Instantiates a new test harness controller.
     */
    private TestHarnessController() {
        TestLog.fwLog("Entering TestHarnessController constructor");
        testCaseController = TestCaseController.getInstance();
    }

    /**
     * Gets the single instance of TestHarnessController.
     * 
     * @return single instance of TestHarnessController
     */
    public static TestHarnessController getInstance() {
    return instance;
    }

    /**
     * This method is called by TestApp.
     * 
     * @param masterConfigPath
     *            the master config path
     */
    public void init(DroidConfiguration droidConfiguration) {

        masterConfigPath = droidConfiguration.getMasterConfigLinkPath();
        /** get reboot status to check if reboot has happened */
        this.rebootFlag = droidConfiguration.getRebootFlag();

        /** get number of suites to be skipped after reboot */
        this.suiteCount = droidConfiguration.getSuiteCount();

        /** get number of test cases to be skipped after reboot */
        this.testCaseCount = droidConfiguration.getTestCaseCount();
        
        /** get number of sequences of test cases to be skipped after reboot */
        this.sequenceCount = droidConfiguration.getSequenceCount();
        
        this.setScreen(droidConfiguration.getScreenObj());
        /** if reboot is true, show rebooted message on initial screen */
        if(rebootFlag) {
            screen.showMessage("Rebooted....");
        }
        testCaseController.setScreen(screen);
        testCaseController.setMemoryAnalyser(droidConfiguration
                .getMemoryAnalyser());

        if (droidConfiguration.getLogger() != null)
            TestLog.setLogger(droidConfiguration.getLogger());

		TestLog.setFWLogOn(droidConfiguration.getFwLog());
		TestLog.setInterimLog(droidConfiguration.getInterimLog());
		TestLog.setDebugOn(true);
		resultAggregator = ResultAggregator.getInstance();

        /** 
         * reboot flag is passed in order to reinitialise vector suite summary
         * with retreived values from run time config
         */
        TestLog.fwLog("GK: TestHarnessController init is called with rebootFlag - " + rebootFlag);
        resultAggregator.init(rebootFlag);
    }

    /**
     * This method is called by TestApp to start test cases execution.
     */
    public boolean execute() {
    String parent = null;
    TestLog.fwLog("Entering TestHarnessController: execute");

    // Read environment variables for selective stress suite execution
    for (int i = 1; i <= MAX_DROID_STRESS_NAMES_EXPORT_VARIABLES; i++) {
        String testName = runTimeConfig.getEnvValue("DROID_SOAK_STRESS_TEST_" + i);
        if (testName != null && testName.length() > 0) {
            stressSuiteTestNames.addElement(testName);
            TestLog.fwLog("Added DROID_SOAK_STRESS_TEST_" + i + "=" + testName + " for selective execution.");
        }
    }
    if (stressSuiteTestNames.isEmpty()) {
        TestLog.fwLog("No STRESS_SUITE environment variables set for selective test execution.");
    } else {
        TestLog.fwLog("Total selective stress tests to run: " + stressSuiteTestNames.size());
    }
    boolean status = false;
    masterConfigParser = new ConfigFileParser();
    if (masterConfigParser != null) {
        masterConfigParser.setPath(masterConfigPath);
        TestLog.fwLog("TestHarnessController: execute: masterConfigPath - " + masterConfigPath);
        masterConfigParser
            .setFileType(ConfigFileParser.FILE_TYPE_MASTER_CONFIG);
		if(masterConfigPath.startsWith("NDS") || masterConfigPath.startsWith("/NDS")) {
			parent = "linuxfs:";
			if (masterConfigParser.loadConfigFile(parent)) {
                status = true;
            }
		} else {
            if (masterConfigParser.loadConfigFile(parent)) {
		        status = true;
	        }
	    }
    }
    return status;
    }

    /**
     * Un init.
     */
    public void unInit() {
        TestLog.fwLog("Entering TestHarnessController: unInit");
    }

    public void registerTestCaseStatusListner(TestEndListener testEndListenerobj)
    {
        if(testEndListenerobj != null)  {
            this.testProgressListener = testEndListenerobj;
        }
    }

    /**
     * This method is called each time to open the test case config file.
     */
    private void loadClientConfig() {
        TestLog.fwLog("Entering TestHarnessController: loadClientConfig");
        int configFileType = ConfigFileParser.FILE_TYPE_TESTCASE_CONFIG;
        String tempStr = "/NDS/";
        String parent = null;
        String suiteName = null;
        boolean shouldRun = false;
        String stressTestCaseName = null;
        try {
            if ((masterConfigParser != null) && (masterConfigElement != null)) {
                // clientFileName = masterConfigElement.getClientOfMasterFile();
                idInfo = masterConfigElement.getNext();
                if(idInfo != null) {
                    /** 
                     * if config path is /NDS then element should be received for
                     * /NDS path. else get the /config path
                     */
                    if(masterConfigPath.startsWith("NDS") || masterConfigPath.startsWith("/NDS")) {
                        clientFileName = idInfo.getName();
                        clientFileName = tempStr.concat(clientFileName);
                        if(runTimeConfig.isFile(clientFileName)) {
                            idInfo.setName(clientFileName);
                            parent = "linuxfs:";
                        } else {
                            TestLog.fwLog("GK: loadClientConfig: File not found in /NDS/config/, read from buildtree loc");
                        }
                    }
                }
                TestCaseController.getInstance().setIDInfo(idInfo);
                if(idInfo != null) {
                    clientFileName = idInfo.getName();
                    suiteName = extractSuiteName(clientFileName);
                    // It should execute either if stressSuiteTestNames is empty or for clientfilename as suitename followed with "Suite"as suffix
                    if (stressSuiteTestNames.isEmpty() ||
                        (suiteName != null && (clientFileName.indexOf(suiteName + "Suite") != -1)))
                    {
                        TestLog.fwLog("No selective stress test execution, proceed with all tests or it is a suite config file.");
                        shouldRun = true;
                    }
                    else {
                        TestLog.fwLog("clientFileName: " +clientFileName +" stressSuiteTestNames.isEmpty()" + stressSuiteTestNames.isEmpty());
                        if(!stressSuiteTestNames.isEmpty() && suiteName != null && suiteName.equals("StressTest")){
                            stressTestCaseName = extractStressSuiteTestcaseName(clientFileName);
                            for (int i = 0; i < stressSuiteTestNames.size(); i++) {
                                if (stressTestCaseName.equals(stressSuiteTestNames.elementAt(i))) {
                                    shouldRun = true;
                                    break;
                                }
                            }
                        }
                     }
                }
            }
            else
            {
                clientFileName = null;
            }
            // Check if currentSuiteName is part of StressTest suite and should not run based on shouldRun value.
            if (!shouldRun && (clientFileName != null) && (extractSuiteName(clientFileName).equals("StressTest"))){
                TestLog.fwLog("Skipping stress test: " + stressTestCaseName + " as it is not in the specified STRESS_SUITE list.");
                notifyStatus(STATUS_STRESS_SUITE_TEST_CASE_NOT_PART_OF_EXPORTED_ENV_VAR, null);
            }
            else
            {
                TestLog.fwLog("CLIENTFILENAME is:" + clientFileName);
                if (clientFileName != null) {
                    TestLog.fwLog("Old Suite is:" + currentSuiteName);
                    if (isNewSuite()) {
                        endSuite();
                        configFileType = ConfigFileParser.FILE_TYPE_SUITE_CONFIG;
                        // startSuite();
                    }
                    clientConfigParser = new ConfigFileParser();
                    if (clientConfigParser != null) {
                        clientConfigParser.setPath(clientFileName);
                        clientConfigParser.setFileType(configFileType);
                        clientConfigParser.loadConfigFile(parent);
                    }
                } else {
                    removeMasterConfig();
                    notifyStatus(STATUS_MASTER_CONFIG_LINK_FILE_ACQUIRED, null);
                    // ExtendedReport completeReport = resultAggregator
                    // .getcompleteReport();
                    // if (completeReport != null) {
                    // testProgressListener.endReport(completeReport);
                    // }
                }
            }
        } catch (Exception e) {
            e.printStackTrace();
            TestLog.fwLog("Exception caught at loadClientConfig: "
                    + e.getMessage());
        }
    }

    /**
     * This method is called after.
     * 
     * @param seIterator
     *            the SimpleElemntIterator object.
     * @param testID
     *            the test case name.
     * 
     * @return the int
     */
    public int startTestCase(SimpleElementIterator seIterator, String testID) {
    int result = 0;
    TestCaseInfo Obj = null;

    TestLog.fwLog("Entering TestHarnessController: startTestCase");

    try {
        if (seIterator != null) {
            Obj = seIterator.extractTestCaseInfo();
			if (Obj != null)
				Obj.setSuite(currentSuite);
        }
        if (testCaseController != null) {
	    	
            if (testCaseController.initTestCase(Obj, testID,
                masterConfigElement.getTestDescription())) {
                result = testCaseController.runTestCase();
            }
        }
    } catch (Exception e) {
        e.printStackTrace();
        TestLog.fwLog("Exception caught at startTestCase: "
            + e.getMessage());
    }
    /*
     * if(status != TestCase.TC_WAIT) { //Add Memory Clean up code
     * TestLog.fwLog("startTestCase: loadClientConfig()");
     * loadClientConfig(); }
     */
    return result;
    }

    /**
     * Checks if is new suite.
     * 
     * @return true, if is new suite
     */
    private boolean isNewSuite() {
    boolean bIsNewSuite = true;

    TestLog.fwLog("Entering TestHarnessController: isNewSuite");

    if (extractSuiteName(clientFileName).equals(currentSuiteName)) {
        bIsNewSuite = false;
    }

    return bIsNewSuite;
    }

    /**
     * Called each time a new suite execution starts. Is used to inform the
     * logger to start collecting logs for this suite.
     */
    private void startSuite(SimpleElementIterator seIterator, String fileName) {
        boolean loadNextConfig = true;
        String suiteName = extractSuiteName(clientFileName);
        currentSuiteName = suiteName;
        TestCaseParam tcp = null;
        // TestCaseParam tcp = null;
        TestLog.fwLog("Entering TestHarnessController: startSuite");
        TestLog.fwLog("New Suite \"" + currentSuiteName + "\" Started");
        // Inform Logger
        currentSuite = ObjectGenerator.getSuite(currentSuiteName);
        if (currentSuite != null) {
    		SuiteInfo suiteInfo = null;
            if (seIterator != null) {
    			suiteInfo = seIterator.extractSuiteInfo();
    			if (suiteInfo != null) {
    				Vector obj = suiteInfo.getParameterVector();
    				if(obj != null){
    					tcp = new TestCaseParam(obj);
    				}
    				
                }
            }
            currentSuite.setName(currentSuiteName);
            currentSuite.setSuiteInfo(suiteInfo);
            try {
                if(rebootFlag) {
                    screen.showMessage("Rebooted....");
                } else {
                    screen.showMessage("");
                }
                currentSuite.setScreen(screen);
                currentSuite.init(tcp);
            } catch (Throwable th) {
                stopTimer();
                th.printStackTrace();
                TestLog.debug("Un Handled Exception in " + currentSuiteName
                        + " init()");
                // We should skip all the test cases in this suite as error
                // and skip to next suite if the suite init is a failure or if
                // there
                // is any exception during the process of init
            }
            screen.draw("Initializing", fileName);
            if (currentSuite.getState() == TestResult.TC_WAIT) {
                // startTimer(currentSuite.getTimeOutForCallback());
                loadNextConfig = false;
            }
        } else {
            TestLog.fwLog("Class Not Found for Suite : " + currentSuiteName);
        }
        
        resultAggregator.startSuite(currentSuiteName, masterConfigElement
                .getSuiteDescription());
        if (loadNextConfig) {
            loadClientConfig();
        }
    }

    /**
     * Called at the end of suite execution to unitialise the suite and to
     * inform the logger stop collecting logs and display summary for this
     * suite.
     */
    private void endSuite() {
        TestLog.fwLog("Entering TestHarnessController: endSuite");
        TestLog.fwLog("End Of Suite : \"" + currentSuiteName + "\"");

        if (currentSuiteName != null) {
            if (currentSuite != null) {
                try {
                    currentSuite.unInit();
                    stopTimer();
                } catch (Throwable th) {
                    th.printStackTrace();
                    TestLog.debug("Un Handled Exception in " + currentSuiteName
                            + " unInit()");
                }
                currentSuite = null;
            }

            ExtendedReport suitReport = resultAggregator.getSuiteReport(ExtendedReport.SUITE_REPORT);
            if(suitReport != null)  {
                testProgressListener.endReport(suitReport);
            }
            resultAggregator.endSuite(currentSuiteName);
            currentSuiteName = null;
        }
    }

    /**
     * Extract suite name from client file path.
     * 
     * @param clientFileName
     *            the client file path
     * 
     * @return the string
     */
    private String extractSuiteName(String clientFileName) {
    int lastIndexOfSlash;
    int lastIndex = suiteIDTag.length();

    TestLog.fwLog("Entering TestHarnessController: extractSuiteName");

    if(clientFileName.startsWith("NDS") || clientFileName.startsWith("/NDS")) {
		lastIndex = suiteIDTag1.length();
    }
    String newSuiteName = null;
    try {
        if (clientFileName.length() > suiteIDTag.length()) {
        lastIndexOfSlash = clientFileName.indexOf('/', lastIndex + 1);
        if (lastIndexOfSlash > lastIndex) {
            newSuiteName = clientFileName.substring(lastIndex,
                lastIndexOfSlash);
            TestLog.fwLog("New SuiteName:" + newSuiteName
                + " LastIndex:" + lastIndex + " lastIndexOfSlash:"
                + lastIndexOfSlash);
        }
        }
    } catch (Exception e) {
        e.printStackTrace();
    }

    return newSuiteName;
    }

    /**
     * Extract stress suite testcase name from client file path.
     *
     * @param clientFileName
     *            the client file path
     *
     * @return the string
     */
    private String extractStressSuiteTestcaseName(String clientFileName) {
        int lastIndexOfSlash;
        int lastIndex = stressSuiteIDTag.length();
        int lastIndexOfDot = 0;

        TestLog.fwLog("Entering TestHarnessController: extractStressSuiteTestcaseName");

        if (clientFileName.startsWith("NDS") || clientFileName.startsWith("/NDS")) {
            lastIndex = stressSuiteIDTag1.length();
        }
        String stressSuiteTestcase = null;
        try {
            if (clientFileName != null && clientFileName.length() > lastIndex) {
                stressSuiteTestcase = clientFileName.substring(lastIndex);
                lastIndexOfDot = stressSuiteTestcase.lastIndexOf('.');
                if (lastIndexOfDot > 0) {
                    stressSuiteTestcase = stressSuiteTestcase.substring(0, lastIndexOfDot);
                }

                TestLog.fwLog("New stressSuiteTestcase:" + stressSuiteTestcase + " LastIndex:"
                        + lastIndex);
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
        return stressSuiteTestcase;
    }

    /**
     * Free master ConfigParser object. It is called after finishing execution
     * of all test suites in the MasterConfig.
     */
    private void removeMasterConfig() {
    TestLog.fwLog("Entering TestHarnessController: removeMasterConfig");
    if (masterConfigParser != null) {
        masterConfigParser.cleanUp();
        masterConfigParser = null;
    }
    endSuite();
    // resultAggregator.displayEndSummary();
    masterConfigElement = null;
    }

    /**
     * Free test case ConfigParser object. It is called after finishing
     * execution of individual test case.
     */
    private void removeClientConfig() {
    TestLog.fwLog("Entering TestHarnessController: removeClientConfig");
    if (clientConfigParser != null) {
        clientConfigParser.cleanUp();
        clientConfigParser = null;
    }

    clientFileName = null;

    if (seIterator != null) {
        seIterator.cleanup();
        seIterator = null;
    }
    if (clientConfigElement != null) {
        clientConfigElement = null;
    }
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestAppListener#notifyStatus(int,
     * java.lang.Object)
     */
    public void notifyStatus(int Status, Object O) {
    TestLog.fwLog("Entering TestHarnessController: notifyStatus");

    switch (Status) {
    case STATUS_RESUME:
        if (currentSuite != null) {
        // this part has to be added later
        // currentSuite.getResult();
        // Start next operation
        loadClientConfig();
        }
        break;
    case STATUS_STRESS_SUITE_TEST_CASE_NOT_PART_OF_EXPORTED_ENV_VAR:
        removeClientConfig();
        loadClientConfig();
        break;
    case STATUS_TESTCASE_COMPLETE:
        TestLog.fwLog("notifyStatus: STATUS_SUCCESS: loadClientConfig()");
        if (testCaseController != null) {
            testCaseController.cleanUp();
        }
        Report testCaseReport = (Report) O;
        if (screen != null) {
            screen.draw("Finished", testCaseReport.getName());
            screen.showMessage("");
        }
        removeClientConfig();       
        testProgressListener.endReport(testCaseReport); 
        loadClientConfig();
        break;

    case STATUS_TEST_SUITE_LIST_AQURIED:
        TestLog.fwLog("notifyStatus: STATUS_MASTER_CONFIG_AQURIED");
        if (masterConfigParser != null) {
            //if reboot is true, then parse config with skip counts
            if( rebootFlag == true) {
               try {
                   //Need to skip to suites and test cases already executed
                   masterConfigElement = masterConfigParser.parseConfigFileWithSkipCount(suiteCount, testCaseCount);
               } catch (IOException e) {
                   /* TODO: Inform the application */
                   TestLog.fwLog("ERR1: error in XML format." + e.getMessage());
                   e.printStackTrace();
               }
            } else {
		        try {
		            masterConfigElement = masterConfigParser.parseConfigFile();
		        } catch (IOException e) {
		            /* TODO: Inform the application */
		            TestLog.fwLog("ERR2: error in XML format." + e.getMessage());
		            e.printStackTrace();
		        }
	        }
        }
        TestLog
            .fwLog("notifyStatus: STATUS_MASTER_CONFIG_AQURIED: loadClientConfig(): tc count: "+ masterConfigElement.getTestCaseCount());
        // Update the total test case count in the MainScreen object

        if (screen != null) {
            long result = ResultAggregator.getInstance().getStatusCount();
            short passCount = (short) (0XFFFF & result);
            short failCount = (short) (0xFFFF & (result >> 16));
            short errorCount = (short) (0xFFFF & (result >> 32));
            //If reboot is true, then set executeCount in MainScreen object with
            // already executed test case count before reboot
            TestLog
            .fwLog("GK: passCnt: " + passCount + "failcount: " + failCount + "errorCount: " + errorCount);
            if(rebootFlag == true) {
                screen.setTestCaseCount(passCount + failCount + errorCount + masterConfigElement.getTestCaseCount(), 
                    passCount + failCount + errorCount);
            } else {
                screen.setTestCaseCount(passCount + failCount + errorCount
                    + masterConfigElement.getTestCaseCount());
            }
        }
        loadClientConfig();
        break;

    case STATUS_TEST_SUITE_LIST_NOT_AQURIED:
        TestLog.fwLog("Err: Master Config File Not Aquired");
        TestLog
            .logResult("Err: Master Config File Not Aquired: ["
                + (String) O
                + "] Check the Build system if the file is available or not");
        if (screen != null) {
            screen.showMessage("Master Config File Not Present in "+masterConfigPath);
        }       
        removeMasterConfig();
        ExtendedReport completeReport = resultAggregator.getcompleteReport();
        if(completeReport != null)  {
            testProgressListener.endReport(completeReport);
        }
        resultAggregator.unInit();
        break;

    case STATUS_TEST_CASE_CONFIG_AQURIED:
        TestLog
            .fwLog("notifyStatus: STATUS_CLIENT_CONFIG_AQURIED for TestCase :"
                + (String) O);
        if (clientConfigParser != null) {
        if( rebootFlag == true) {
            try {
                //Need to skip sequences already executed
                clientConfigElement = clientConfigParser.parseConfigFileWithSeqSkipCount(sequenceCount);
            } catch (IOException e) {
                /* TODO: Inform the application */
                TestLog.fwLog("ERR1: error in XML format." + e.getMessage());
                e.printStackTrace();
            }
        } else {
	        try {
	            clientConfigElement = clientConfigParser.parseConfigFile();
	        } catch (IOException e) {
	            /* TODO: Inform the application */
	            TestLog.fwLog("ERR2: error in XML format." + e.getMessage());
	            e.printStackTrace();
	        }
        }
        if (clientConfigElement != null) {
            seIterator = new SimpleElementIterator(clientConfigElement);
        }
        if (screen != null) {
            screen.draw("Executing", (String) O);
        }
        startTestCase(seIterator, (String) O);
        }
        break;

    case STATUS_TEST_CASE_CONFIG_NOT_AQURIED:
        TestLog.fwLog("NotifyStatus: STATUS_CLIENT_CONFIG_NOT_AQURIED"
            + " for TestCase :" + (String) O);
            
        if (screen != null) {
            screen.draw("Executing", (String) O);
        }
        startTestCase(null, (String) O);
        break;

    case STATUS_SUITE_CONFIG_AQURIED:
        TestLog
            .fwLog("NotifyStatus: STATUS_SUITE_CONFIG_AQURIED for TestCase :"
                + (String) O);
        if (clientConfigParser != null) {
        try {
            clientConfigElement = clientConfigParser.parseConfigFile();
        } catch (IOException e) {
            /* TODO: Inform the application */
            TestLog.fwLog("ERR: error in XML format." + e.getMessage());
            e.printStackTrace();
        }
        if (clientConfigElement != null) {
            seIterator = new SimpleElementIterator(clientConfigElement);
        }
        startSuite(seIterator, (String) O);
        }
        break;

    case STATUS_SUITE_CONFIG_NOT_AQURIED:
        TestLog.fwLog("NotifyStatus: STATUS_SUITE_CONFIG_NOT_AQURIED"
            + " for TestCase :" + (String) O);
        startSuite(null, (String) O);
        break;

        case STATUS_MASTER_CONFIG_LINK_FILE_ACQUIRED:
            TestLog.fwLog("NotifyStatus : STATUS_MASTER_XML_LIST_ACQUIRED");
            if ((linkConfigParser != null) && (masterConfigList == null)) {
                try {
                    TestLog.fwLog("Parsing linkconfig");
                    masterConfigList = linkConfigParser.parseConfigFile();
                } catch (IOException e) {
                    /* TODO: Inform the application */
                    TestLog.fwLog("ERR2: error in XML format." + e.getMessage());
                    e.printStackTrace();
                }
            }
            TestLog
                    .fwLog("notifyStatus: STATUS_MASTER_XML_LIST_ACQUIRED: readConfigFile");

            TestLog.fwLog("masterConfigList  : " + masterConfigList);

            masterConfigPath = masterConfigList.getNextConfigFile();
            TestLog.fwLog("MasterConfig File name is : " + masterConfigPath);
            if (masterConfigPath != null) {
                screen.setMasterConfigFileName(masterConfigPath);
                execute();
            } else {
                TestLog.fwLog("No MasterConfig files");
                ResultAggregator.getInstance().displayEndSummary();
                ExtendedReport report = resultAggregator.getcompleteReport();
                if (report != null) {
                    testProgressListener.endReport(report);
                }
                linkConfigParser.cleanUp();
                masterConfigList = null;

            }
            break;

        case STATUS_MASTER_CONFIG_LINK_FILE_NOT_ACQUIRED:

            TestLog.fwLog("Err: MasterConfigLinkFile Not Aquired");
            TestLog
                    .logResult("Err: MasterConfigLinkFile: ["
                            + (String) O
                            + "] Check the Build system if the file is available or not");
            if (screen != null) {
                screen.showMessage("Config File Not Present in "
                        + masterConfigPath);
            }
            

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

    public boolean openLinkConfigFile() {

        TestLog.fwLog("Entering TestHarnessController: readConfigFileList");

        String parent = null;
        boolean status = false;
        linkConfigParser = new ConfigFileParser();
        if (linkConfigParser != null) {
            linkConfigParser.setPath(masterConfigPath);
            linkConfigParser
                    .setFileType(ConfigFileParser.FILE_TYPE_LINK_CONFIG);

			if(masterConfigPath.startsWith("NDS") || masterConfigPath.startsWith("/NDS")) {
				parent = "linuxfs:";
				if (linkConfigParser.loadConfigFile(parent)) {
	                status = true;
	            }
			} else {
	            if (linkConfigParser.loadConfigFile(parent)) {
	                status = true;
	            }
			}
        }
        return status;
    }
}
