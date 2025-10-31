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
 *  Task/Module Name    :  com.nds.droid.framework.testapp.DroidConfiguration
 *  File Name           :  DroidConfiguration.java
 *  Author              :  prashanthnp
 *
 ******************************************************************************/
package com.nds.droid.framework.testapp;

import com.nds.droid.framework.util.ResultScreen;
import com.nds.droid.framework.util.Logger;


/**
 * @author prashanthnh
 * 
 */
public class DroidConfiguration {

    public static int LOG_COM = 0;

    public static int LOG_IP = 1;

    public static int LOG_FILE = 2;

    public static int DEBUG_MSG_NONE = 0x0000;

    public static int DEBUG_MSG_SUCCUESS = 0x0001;

    public static int DEBUG_MSG_FAILURE = 0x0010;

    private String masterConfigPath = null;

    private int logTerminal;

    private String logFilePath = null;

    private String logIPPort = null;

    private int appEngineCacheSize = 0;

    private int debugLogMask = DEBUG_MSG_FAILURE;
    private ResultScreen screen = null;

    private MemAnalyser memoryAnalyser = null;
    private Logger loger;
    private String masterConfigLinkPath = null;

   //changes for reboot handling
   private int suiteCount = 0;
   private int testCaseCount = 0;
    private int sequenceCount = 0;
   private boolean rebootFlag = false;
   private boolean fwLog = false;
   private boolean interimLog = false;


    /**
     * @param flag
     *  the rebootFlag to set
     */
    public void setRebootFlag(boolean flag) {
        this.rebootFlag = flag;
    }

    /**
     * @return the rebootFlag
     */
    public boolean getRebootFlag() {
        return this.rebootFlag;
    }

    /**
     * @param cnt
     *  the suiteCount to set
     */
    public void setSuiteCount(int cnt) {
        this.suiteCount = cnt;
    }

    /**
     * @return the suiteCount
     */
    public int getSuiteCount() {
        return this.suiteCount;
    }

    /**
     * @param cnt
     * the testCaseCount to set
     */
    public void setTestCaseCount(int cnt) {
        this.testCaseCount = cnt;
    }

    /**
     * @return the testCaseCount
     */
    public int getTestCaseCount() {
        return this.testCaseCount;
    }
    
    /**
     * @param cnt
     * the sequenceCount to set
     */
    public void setSequenceCount(int cnt) {
        this.sequenceCount = cnt;
    }

    /**
     * @return the sequenceCount
     */
    public int getSequenceCount() {
        return this.sequenceCount;
    }
    
    public void setLogger(Logger log) {
        this.loger = log;
    }
    
    public Logger getLogger() {
        return this.loger;
    }

    /**
     * @return the logTerminal
     */
    public int getLogTerminal() {
        return logTerminal;
    }

    /**
     * @param logTerminal
     *            the logTerminal to set
     */
    public void setLogTerminal(int logTerminal) {
    this.logTerminal = logTerminal;
    }// = LOG_COM;

    /**
     * @param logFilePath
     *            the logFilePath to set
     */
    public void setLogFilePath(String logFilePath) {
    this.logFilePath = logFilePath;
    }

    /**
     * @return the logFilePath
     */
    public String getLogFilePath() {
    return logFilePath;
    }

    /**
     * @param logIPPort
     *            the logIPPort to set
     */
    public void setLogIPPort(String logIPPort) {
    this.logIPPort = logIPPort;
    }

    /**
     * @return the logIPPort
     */
    public String getLogIPPort() {
    return logIPPort;
    }

    /**
     * @param masterConfigPath
     *            the masterConfigPath to set
     */
    public void setMasterConfigPath(String masterConfigPath) {
    this.masterConfigPath = masterConfigPath;
    }

    /**
     * @return the masterConfigPath
     */
    public String getMasterConfigPath() {
    return masterConfigPath;
    }

    /**
     * @param masterConfigLinkPath
     *            the masterConfigLinkPath to set
     */
    public void setMasterConfigLinkPath(String masterConfigLinkPath) {
        this.masterConfigLinkPath = masterConfigLinkPath;
    }

    public String getMasterConfigLinkPath() {
        return masterConfigLinkPath;
    }

    /**
     * @param debugLogMask
     *            the debugLogMask to set
     */
    public void setDebugLogMask(int debugLogMask) {
        this.debugLogMask = debugLogMask;
    }

    /**
     * @return the debugLogMask
     */
    public int getDebugLogMask() {
    return debugLogMask;
    }

    /**
     * @param appEngineCacheSize
     *            the appEngineCacheSize to set
     */
    public void setAppEngineCacheSize(int appEngineCacheSize) {
    this.appEngineCacheSize = appEngineCacheSize;
    }

    /**
     * @return the appEngineCacheSize
     */
    public int getAppEngineCacheSize() {
    return appEngineCacheSize;
    }

    public void setScreenObj(ResultScreen screen) {
    this.screen = screen;
    }

    public ResultScreen getScreenObj() {
    return screen;
    }

    public void setMemoryAnalyser(MemAnalyser memoryAnalyser){
        this.memoryAnalyser = memoryAnalyser;
    }       

    public MemAnalyser getMemoryAnalyser(){
        return memoryAnalyser;
    }

    /**
     * @param fwLog the fwLog to set
     */
    public void setFwLog(boolean fwLog) {
        this.fwLog = fwLog;
    }

    /**
     * @return the fwLog
     */
    public boolean getFwLog() {
        return this.fwLog;
    }

    /**
     * @param interimLog the interimLog to set
     */
    public void setInterimLog(boolean interimLog) {
        this.interimLog = interimLog;
    }

    /**
     * @return the interimLog
     */
    public boolean getInterimLog() {
        return this.interimLog;
    }
}
