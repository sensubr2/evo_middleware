/* ******************************************************************************
 *           Copyright (c) 2010       : NDS                 
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        
 * without whose prior written permission its contents must not be published,   
 * adapted or reproduced in any form or disclosed or issued to any third party. 
 ********************************************************************************
 *                                                                             
 *  Project Name            :  EpgEngine                                      
 *  Task/Module Name        :  com.nds.epg.droid                                
 *  File Name               :  RunTimeConfig.java                                       
 *  Author                  :  ashwinn                                             
 *  Originated              :                                                       
 *                                                                              
 *  Description             :  Class to get run time config for Droid       
 ********************************************************************************/

package com.nds.epg.droid;

public class RunTimeConfig {

    private String configFilePath = null;
    
    private String streamFilePath = null;
    
    private String featureEnabled = null;
    
    private int streamType = LogMessenger.STREAM_COM;               //default type - COM

	private int frontEndType = -1;               //default type

    /** Changes for reboot handling */
    private int suiteCount = 0;
    private int testCaseCount = 0;
    private int sequenceCount = 0;
    private int sResult = 0;
    private int fPassCount = 0;
    private int fFailCount = 0;
    private int fErrorCount = 0;
    private int pCount = 0;
    private int fCount = 0;
    private int eCount = 0;
    private int prevState = 0;
    private int fwLog = 0;
    private int interimLog = 0;
    private boolean rebootFlag = false;

    public void getRunTimeConfig() {
        natGetRunTimeConfig(this);
    }

    /**
     * method to get run time configurations after reboot
     * in reboot scenario handling
     */
    public void getRebootRunTimeConfig() {
        natGetRebootRunTimeConfig(this);
    }

    /**
     * method to get vector suite summary after reboot
     * in reboot scenario handling
     */
    public void getVectorRunTimeConfig() {
        natGetVectorRunTimeConfig(this);
    }
    /**
     * method to write acquired test report before rebooting
     * in reboot scenario handling
     */
    public void writeRunTimeConfig() {
        natWriteRunTimeConfig(this);
    }

    /** 
     * method to check if file exists
     * @param file
     *        String representing the file path
     */
    public boolean isFile(String file) {
        boolean retStatus = false;
		retStatus = natIsFilePresent(file);
        return (retStatus);
    }
	
    /** 
     * to set number of suites already executed
     * @param cnt
     *        Number of suites to skip after reboot
     */
    public void setSuiteCount (int cnt) {
        suiteCount = cnt;
    }

    /** 
     * to set number of test cases in suite already executed
     * @param cnt
     *        Number of test case count to skip after reboot
     */
    public void setTestCaseCount (int cnt) {
        testCaseCount = cnt;
    }

    /** 
     * to set number of sequences already executed of test case
     * @param cnt
     *        Number of sequences of test case to skip after reboot
     */
    public void setSequenceCount (int cnt) {
        sequenceCount = cnt;
    }

    /** 
     * to set sequence result of test case
     * @param cnt
     *        result of test case after already executed sequences
     */
    public void setSResult (int result) {
        sResult = result;
    }

    /** 
     * to set final pass count of test report
     * @param cnt
     *        final pass count of report
     */
    public void setFinalPassCount (int cnt) {
        fPassCount = cnt;
    }

    /** 
     * to set final fail count of test report
     * @param cnt
     *        final fail count of the report
     */
    public void setFinalFailCount (int cnt) {
        fFailCount = cnt;
    }

    /** 
     * to set final error count of test report
     * @param cnt
     *        final error count of the report
     */
    public void setFinalErrorCount (int cnt) {
        fErrorCount = cnt;
    }

    /** 
     * to set pass count of present test suite
     * @param cnt
     *        Number of test case passed in suite
     */
    public void setPassCount (int cnt) {
        pCount = cnt;
    }

    /** 
     * to set fail count of present suite
     * @param cnt
     *        Number of test cases failed in suite
     */
    public void setFailCount (int cnt) {
        fCount = cnt;
    }

    /** 
     * to set error count of present test suite
     * @param cnt
     *        Number of test cases failed with error
     */
    public void setErrorCount (int cnt) {
        eCount = cnt;
    }

    /** 
     * to set previous state used in test case controller
     * @param state
     *        previous state in test case controller used after reboot
     */
    public void setPreviousState (int state) {
        prevState = state;
    }

    /** 
     * to set reboot flag
     * @param flag
     *        boolean value to represent reboot status
     */
    public void setRebootFlag(boolean flag) {
        rebootFlag = flag;
    }


    /**
     * Method to get the path of the runtime config file.
     * 
     * @return runtime config path.
     */

    public String getConfigFilePath() {
        return configFilePath;
    }

    /**
     * @return the streamFilePath
     */
    public String getStreamFilePath() {
        return streamFilePath;
    }
    
    /**
     * @return the featureEnabled
     */
    public String getFeatureEnabled() {
        return featureEnabled;
    }

    /**
     * @return the streamType
     */
    public int getStreamType() {
        return streamType;
    }
    /**
     * @return the frontEndType
     */
    public int getFrontEndType() {
        return frontEndType;
    }

    /**
     * to get reboot status
     * @return the rebootFlag
     */
    public boolean getRebootFlag() {
        return rebootFlag;
    }

    /**
         * to get suite count to skip
     * @return the suiteCount
     */
    public int getSuiteCount() {
        return suiteCount;
    }

    /**
     * to get test case count to skip
     * @return the testCaseCount
     */
    public int getTestCaseCount() {
        return testCaseCount;
    }

    /**
     * to get sequence count to skip
     * @return the sequenceCount
     */
    public int getSequenceCount() {
        return sequenceCount;
    }

    /**
     * to set sequence result of test case which had sequences
     * @return the sResult
     */
    public int getSResult() {
        return sResult;
    }
    
    /**
     * to get final pass count of test report
     * @return the fPassCount
     */
    public int getFinalPassCount () {
        return fPassCount;
    }

    /**
     * to get final fail count of test report
     * @return the fFailCount
     */
    public int getFinalFailCount () {
        return fFailCount;
    }

    /**
     * to get final error count of test report
     * @return the fErrorCount
     */
    public int getFinalErrorCount () {
        return fErrorCount;
    }

    /**
     * to get pass count of executing suite
     * @return the pCount
     */
    public int getPassCount () {
        return pCount;
    }

    /**
     * to get fail count of executing suite
     * @return the fCount
     */
    public int getFailCount () {
        return fCount;
    }

    /**
     * to get error count of executing suite
     * @return the eCount
     */
    public int getErrorCount () {
        return eCount;
    }

    /** 
     * to get previous state used in test case controller
     * @return prevState
     *        previous state in test case controller used after reboot
     */
    public int getPreviousState () {
        return prevState;
    }

    /**
     * to get Framework log enabled status
     * @return the fwLog
     */
    public boolean getFwLog() {
        return (fwLog == 1) ? true : false;
    }

    /**
     * to get Intermediate log enabled status
     * @return the interimLog
     */
    public boolean getInterimLog() {
        return (interimLog == 1) ? true : false;
    }

	public String getEnvValue(String test_name)
	{
		String testName =natGetEnvValue(test_name);
		if(testName == null)
		{
			System.out.println("getEnvValue exit, testName: is null ");
		}
		else
		{
			System.out.println("getEnvValue exit, testName:"+testName);
		}
		return testName;
	}

    private static native void natGetRunTimeConfig(RunTimeConfig runTimeConfig);
    private static native void natWriteRunTimeConfig(RunTimeConfig runTimeConfig);
    private static native void natGetRebootRunTimeConfig(RunTimeConfig runTimeConfig);
    private static native void natGetVectorRunTimeConfig(RunTimeConfig runTimeConfig);
	private static native boolean natIsFilePresent(String file);
	private native static String natGetEnvValue(String test_name);

}
