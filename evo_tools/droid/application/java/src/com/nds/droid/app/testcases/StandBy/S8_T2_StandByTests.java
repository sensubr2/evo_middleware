/*
*  Copyright (c) 2025 : Synamedia Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  Project Name        :  Evo Platform L3
*  Task/Module Name    :  Standby 
*  File Name           :  S8_T2_StandByTests.java
*  Description         :  L3 Test for Standby functionality using AutoStandbyControl API.
*  Author              :  kprathyusha
*
*****************************************************************************
*/

package com.nds.droid.app.testcases.StandBy;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.CFGDataHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.AutoStandbyControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.core.event.CoreKeyEvent;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.system.AutoStandbyListener;
import com.nds.epg.appbase.InvalidParameterException;


public class S8_T2_StandByTests extends TestCase implements AutoStandbyListener {

    private SystemManager systemManager = SystemManager.getInstance();
    private ServiceSelector serviceSelector = null;
    private AutoStandbyControl autoStandbyControlOrg = null;
    private int actTsSdClrService = 0;
    private boolean resultPrinted = false;
    private static final String testCaseName = "S8_T2_StandByTests";

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("=== Entering S8_T2_StandByTests: init ===");
        serviceSelector = new ServiceSelector();
        actTsSdClrService = new CFGDataHelper().getActTS_SD_CLR_Service();
        TestLog.debug("S8_T2_StandByTests: init actTsSdClrService " + actTsSdClrService);
        try {
            autoStandbyControlOrg = systemManager.getAutoStandbyControl();
        } catch (PersistentStoreException e) {
            TestLog.debug("Exception getting AutoStandbyControl: " + e.getMessage());
            return false;
        }
        try {
            TestLog.debug("Tuning to service " + actTsSdClrService + " in init.");
            serviceSelector.tuneToChannel(actTsSdClrService);
        } catch (Exception e) {
            TestLog.debug("Exception tuning to service in init: " + e.getMessage());
            return false;
        }
        //Added stall for tuning action.
        stall(5000);
        return true;
    }

    public void execute() {
        TestLog.debug("=== Entering S8_T2_StandByTests: execute ===");
        try {
            AutoStandbyControl autoStandbyControl = null;
            
            //Set the AutoStandby config window to 00:00 am to 11:59 pm.

            String startStr = "0000";
            String endStr = "2359";       
            int inactivityMinutes = 2; 
            byte warningMinutes = 1;
            
            systemManager.registerAutoStandbyListener(this);
            autoStandbyControl = systemManager.getAutoStandbyControl();

            autoStandbyControl.setAutoStandbyMode(AutoStandbyControl.MODE_ENABLE);
            autoStandbyControl.setOperatingPeriodStartTime(startStr);
            autoStandbyControl.setOperatingPeriodEndTime(endStr);
            autoStandbyControl.setInactivityTimePeriod(inactivityMinutes); 
            autoStandbyControl.setWarningPeriod(warningMinutes);

            int waitSeconds = (inactivityMinutes + warningMinutes) * 2 * 60 + 10; // Adding extra 10 seconds buffer for processing . 
            TestLog.debug(testCaseName + " Attempting to configure Auto Standby with an inactivity period of " + waitSeconds + " Seconds.");
            systemManager.setAutoStandbyControl(autoStandbyControl);

            TestLog.debug(testCaseName + " Stalling for " + waitSeconds + " seconds..." + " at time " + EPGTime.getLocalCurrentTime());
            stall(waitSeconds * 1000);
            autoStandbyControl = null;

            TestLog.debug(testCaseName + " in execute at time " + EPGTime.getLocalCurrentTime());
        } catch (Exception e) {
            TestLog.debug("Exception during execute: " + e.getMessage());
            printFinalResult(false);
        } 
    }

    public void statusChanged(int autoStandbyAction) {
        TestLog.debug(testCaseName + "Received statusChanged callback. Action: " + autoStandbyAction + " at time " + EPGTime.getLocalCurrentTime());
        if(AutoStandbyListener.SWITCH_TO_STANDBY == autoStandbyAction) {
            TestLog.debug("Auto Standby is switching to Standby mode now.");
            try{
                systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
                int confirmedMode = systemManager.getSTBOperatingMode();
                TestLog.debug("Confirmed STB Operating Mode after set: " + confirmedMode);
                TestLog.debug(testCaseName + "FROM statusChanged-> PASS: STB is in Standby mode as expected.");
                if(confirmedMode == SystemManager.OPERATING_MODE_STANDBY) {
                    printFinalResult(true);
                } else {
                    printFinalResult(false);
                    TestLog.debug("STB did not enter Standby mode as expected.");
                }
                stall(0);
            } catch (PersistentStoreException e) { 
                TestLog.debug("FROM statusChanged-> FAIL: Exception setting STB to Standby mode: " + e.getMessage());
                printFinalResult(false);
                stall(0);
            } catch (InvalidParameterException e) {
                TestLog.debug("InvalidParameterException during standby transition: " + e.getMessage());
                e.printStackTrace();
                printFinalResult(false);
                stall(0);
            }
        }
    }

    private void printFinalResult(boolean passed) {
        TestLog.debug("Inside printFinalResult" + (passed ? " - Test Passed" : " - Test Failed"));
        TestLog.debug(" printFinalResult at time " + EPGTime.getLocalCurrentTime());
        if (resultPrinted) return;
        resultPrinted = true;
        setResult(passed ? PASS : FAIL);
    }

    public void unInit() {
        TestLog.debug(" unInit at time " + EPGTime.getLocalCurrentTime());

        try {
        	//Restore original AutoStandbyControl window
            systemManager.setAutoStandbyControl(autoStandbyControlOrg);
            int currentMode = systemManager.getSTBOperatingMode();
            if (currentMode == SystemManager.OPERATING_MODE_STANDBY) {
                TestLog.debug("Box is in Standby mode during unInit. Attempting to bring it out of standby.");
                systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL); 
                serviceSelector.tuneToChannel(actTsSdClrService);
            }
            
            systemManager.deregisterAutoStandbyListener(this);
            systemManager = null;
            serviceSelector = null;
            autoStandbyControlOrg = null;
        } catch (Exception e) {
            // ignore cleanup exceptions
        }
    }
}
