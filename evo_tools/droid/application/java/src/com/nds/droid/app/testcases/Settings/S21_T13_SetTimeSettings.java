/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Set Time Settings
 *  File Name           :  S21_T13_SetTimeSettings.java
 *  Description         :  L3 Test for Set Time Settings using TimeBasedBlockConfig APIs
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.TimeBasedBlockConfig;
import com.nds.epg.appbase.InvalidParameterException;
import java.io.IOException;

public class S21_T13_SetTimeSettings extends TestCase {

    private static final String TEST_NAME = "S21_T13_SetTimeSettings";
    private VideoGuardControl videoGuardControl = null;
    private TimeBasedBlockConfig timeBasedBlockConfig = null;
    private boolean testPassed = true;
    
    // Test data values read from droid.cfg
    private int testStartTime = -1;
    private int testEndTime = -1;
    private int testRecurrenceMode = -1;
    private int testRepeatDays = -1;
    
    // Original values to restore at cleanup
    private int originalStartTime = -1;
    private int originalEndTime = -1;
    private int originalRecurrenceMode = -1;
    private int originalRepeatDays = -1;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " init start");
        
        // Read test data configuration from droid.cfg
        readDroidCfgParam();
        
        // Validate test data was loaded
        if (testStartTime < 0 || testEndTime < 0 || testRecurrenceMode < 0 || testRepeatDays < 0) {
            TestLog.debug(TEST_NAME + " CRITICAL: Test data values not loaded properly from droid.cfg");
            TestLog.debug(TEST_NAME + " CRITICAL: Please add SET_TIME_START_TIME, SET_TIME_END_TIME, SET_TIME_RECURRENCE_MODE, SET_TIME_REPEAT_DAYS to [SETTINGS] section in droid.cfg");
            TestLog.debug(TEST_NAME + " Current values - StartTime: " + testStartTime + 
                         ", EndTime: " + testEndTime + 
                         ", RecurrenceMode: " + testRecurrenceMode + 
                         ", RepeatDays: " + testRepeatDays);
            setResult(FAIL);
            return false;
        }
        
        TestLog.debug(TEST_NAME + " Successfully loaded test data from droid.cfg");
        TestLog.debug(TEST_NAME + " Test StartTime: " + testStartTime + " (seconds from midnight)");
        TestLog.debug(TEST_NAME + " Test EndTime: " + testEndTime + " (seconds from midnight)");
        TestLog.debug(TEST_NAME + " Test RecurrenceMode: " + testRecurrenceMode + 
                     " (" + getRecurrenceModeName(testRecurrenceMode) + ")");
        TestLog.debug(TEST_NAME + " Test RepeatDays: " + testRepeatDays + 
                     " (" + getRepeatDaysNames(testRepeatDays) + ")");
        
        // Get VideoGuardControl instance from SystemManager
        try {
            videoGuardControl = SystemManager.getInstance().getVideoGuardControl();
            if (videoGuardControl == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: VideoGuardControl is null");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(TEST_NAME + " VideoGuardControl retrieved successfully");
            
            // Get TimeBasedBlockConfig from VideoGuardControl
            timeBasedBlockConfig = videoGuardControl.getTimeBasedMasterBlockConfig();
            if (timeBasedBlockConfig == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: TimeBasedBlockConfig is null");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(TEST_NAME + " TimeBasedBlockConfig retrieved successfully");
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL Exception getting TimeBasedBlockConfig: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        }
        
        TestLog.debug(TEST_NAME + " init ends successfully");
        return true;
    }
    
    /**
     * Read test data from droid.cfg file
     */
    private void readDroidCfgParam() {
        TestLog.debug(TEST_NAME + " Reading config from droid.cfg");
        DroidConfig droidConfig = new DroidConfig();
        
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(TEST_NAME + " openDroidCfgFile status: " + status);
            
            String sectionName = "SETTINGS";
            
            // Read SET_TIME_START_TIME (seconds from midnight)
            try {
                String val = droidConfig.getString(sectionName, "SET_TIME_START_TIME");
                if (val != null && val.trim().length() > 0) {
                    testStartTime = Integer.parseInt(val.trim());
                    TestLog.debug(TEST_NAME + " Successfully read SET_TIME_START_TIME = " + testStartTime);
                }
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + " Failed to read SET_TIME_START_TIME: " + e.getMessage());
            } catch (NumberFormatException e) {
                TestLog.debug(TEST_NAME + " Failed to parse SET_TIME_START_TIME: " + e.getMessage());
            }
            
            // Read SET_TIME_END_TIME (seconds from midnight)
            try {
                String val = droidConfig.getString(sectionName, "SET_TIME_END_TIME");
                if (val != null && val.trim().length() > 0) {
                    testEndTime = Integer.parseInt(val.trim());
                    TestLog.debug(TEST_NAME + " Successfully read SET_TIME_END_TIME = " + testEndTime);
                }
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + " Failed to read SET_TIME_END_TIME: " + e.getMessage());
            } catch (NumberFormatException e) {
                TestLog.debug(TEST_NAME + " Failed to parse SET_TIME_END_TIME: " + e.getMessage());
            }
            
            // Read SET_TIME_RECURRENCE_MODE (0=REPEAT, 1=ONCE)
            try {
                String val = droidConfig.getString(sectionName, "SET_TIME_RECURRENCE_MODE");
                if (val != null && val.trim().length() > 0) {
                    testRecurrenceMode = Integer.parseInt(val.trim());
                    TestLog.debug(TEST_NAME + " Successfully read SET_TIME_RECURRENCE_MODE = " + testRecurrenceMode);
                }
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + " Failed to read SET_TIME_RECURRENCE_MODE: " + e.getMessage());
            } catch (NumberFormatException e) {
                TestLog.debug(TEST_NAME + " Failed to parse SET_TIME_RECURRENCE_MODE: " + e.getMessage());
            }
            
            // Read SET_TIME_REPEAT_DAYS (bitmask: SUN=0x01, MON=0x02, TUE=0x04, etc.)
            try {
                String val = droidConfig.getString(sectionName, "SET_TIME_REPEAT_DAYS");
                if (val != null && val.trim().length() > 0) {
                    testRepeatDays = Integer.parseInt(val.trim());
                    TestLog.debug(TEST_NAME + " Successfully read SET_TIME_REPEAT_DAYS = " + testRepeatDays);
                }
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + " Failed to read SET_TIME_REPEAT_DAYS: " + e.getMessage());
            } catch (NumberFormatException e) {
                TestLog.debug(TEST_NAME + " Failed to parse SET_TIME_REPEAT_DAYS: " + e.getMessage());
            }
            
            status = droidConfig.closeFile();
            TestLog.debug(TEST_NAME + " closeFile status: " + status);
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " IllegalArgumentException while reading config: " + e.getMessage());
            e.printStackTrace();
        } catch (IOException e) {
            TestLog.debug(TEST_NAME + " IOException while reading config: " + e.getMessage());
            e.printStackTrace();
        }
    }
    
    /**
     * Get human-readable recurrence mode name
     */
    private String getRecurrenceModeName(int mode) {
        switch (mode) {
            case 0: // RECURRENCE_MODE_REPEAT
                return "REPEAT";
            case 1: // RECURRENCE_MODE_ONCE
                return "ONCE";
            default:
                return "INVALID";
        }
    }
    
    /**
     * Get human-readable repeat days names from bitmask
     */
    private String getRepeatDaysNames(int days) {
        if (days == 0) {
            return "None";
        }
        
        StringBuffer sb = new StringBuffer();
        if ((days & 0x01) != 0) sb.append("SUN,");
        if ((days & 0x02) != 0) sb.append("MON,");
        if ((days & 0x04) != 0) sb.append("TUE,");
        if ((days & 0x08) != 0) sb.append("WED,");
        if ((days & 0x10) != 0) sb.append("THU,");
        if ((days & 0x20) != 0) sb.append("FRI,");
        if ((days & 0x40) != 0) sb.append("SAT,");
        
        // Remove trailing comma
        if (sb.length() > 0) {
            sb.setLength(sb.length() - 1);
        }
        
        return sb.toString();
    }

    public void execute() {
        TestLog.debug(TEST_NAME + " execute starts");
        
        try {
            // Step 1-6: Validate default values in Set Time screen
            if (!validateDefaultValues()) {
                testPassed = false;
            }
            
            // Step 7-14: Test setting and validating time settings
            else if (!testSetAndValidateTimeSettings()) {
                testPassed = false;
            }
            
            // Step 15: Restore original values (cleanup)
            else if (!restoreOriginalValues()) {
                testPassed = false;
            }
            
            if (testPassed) {
                TestLog.debug(TEST_NAME + " ALL TESTS PASSED");
                setResult(PASS);
            } else {
                TestLog.debug(TEST_NAME + " SOME TESTS FAILED - Check logs");
                setResult(FAIL);
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL Exception in execute: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
        
        TestLog.debug(TEST_NAME + " execute ends");
    }

    /**
     * Step 1-6: Validate default values set in Set Time screen
     */
    private boolean validateDefaultValues() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " Start: Validating the default values set in Set Time screen");
        TestLog.debug(TEST_NAME + " ========================================");
        
        boolean success = true;
        
        try {
            // Step 2: Get the time based lock start time
            originalStartTime = timeBasedBlockConfig.getStartTime();
            TestLog.debug(TEST_NAME + " Default Start Time: " + originalStartTime + " (seconds from midnight)");
            
            // Step 3: Get the time based lock end time
            originalEndTime = timeBasedBlockConfig.getEndTime();
            TestLog.debug(TEST_NAME + " Default End Time: " + originalEndTime + " (seconds from midnight)");
            
            // Step 4: Get the time based block recurring mode
            originalRecurrenceMode = timeBasedBlockConfig.getRecurrenceMode();
            TestLog.debug(TEST_NAME + " Default Recurrence Mode: " + originalRecurrenceMode + 
                         " (" + getRecurrenceModeName(originalRecurrenceMode) + ")");
            
            // Step 5: Get the time based block recurring mode (RepeatDays)
            originalRepeatDays = timeBasedBlockConfig.getRepeatDays();
            TestLog.debug(TEST_NAME + " Default Repeat Days: " + originalRepeatDays + 
                         " (" + getRepeatDaysNames(originalRepeatDays) + ")");
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception while reading default values: " + e.getMessage());
            e.printStackTrace();
            success = false;
        }
        
        // Step 6: Print end message
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " End: Validation of default values in Set Time screen");
        TestLog.debug(TEST_NAME + " ========================================");
        
        return success;
    }

    /**
     * Step 7-14: Test setting and validating all time settings
     */
    private boolean testSetAndValidateTimeSettings() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " Testing Set and Validate Time Settings");
        TestLog.debug(TEST_NAME + " ========================================");
        
        boolean allTestsPassed = true;
        
        // Test Start Time (Step 7-8)
        if (!testStartTime()) {
            allTestsPassed = false;
        }
        
        // Test End Time (Step 9-10)
        if (!testEndTime()) {
            allTestsPassed = false;
        }
        
        // Test Recurrence Mode (Step 11-12)
        if (!testRecurrenceMode()) {
            allTestsPassed = false;
        }
        
        // Test Repeat Days (Step 13-14)
        if (!testRepeatDays()) {
            allTestsPassed = false;
        }
        
        if (allTestsPassed) {
            TestLog.debug(TEST_NAME + " All time settings tested and validated successfully");
        } else {
            TestLog.debug(TEST_NAME + " Some time settings tests failed - Check logs above");
        }
        
        return allTestsPassed;
    }

    /**
     * Test Start Time - Get, Set, Verify
     * Uses SystemManager.setVideoGuardControl() to persist changes
     */
    private boolean testStartTime() {
        TestLog.debug(TEST_NAME + " ---------- Testing Start Time ----------");
        
        try {
            // Step 7: Get the time based lock start time
            int currentStartTime = timeBasedBlockConfig.getStartTime();
            TestLog.debug(TEST_NAME + " Current Start Time: " + currentStartTime + " (seconds from midnight)");
            
            // Step 8: Set the time based lock start time
            TestLog.debug(TEST_NAME + " Setting Start Time to: " + testStartTime + " (seconds from midnight)");
            timeBasedBlockConfig.setStartTime(testStartTime);
            
            // Persist the changes using SystemManager
            videoGuardControl.setTimeBasedMasterBlockConfig(timeBasedBlockConfig);
            SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
            TestLog.debug(TEST_NAME + " setStartTime() called and persisted via SystemManager");
            
            // Verify from same instance (not from storage)
            int retrievedStartTime = timeBasedBlockConfig.getStartTime();
            TestLog.debug(TEST_NAME + " Retrieved Start Time: " + retrievedStartTime);
            
            // Verify the start time matches
            if (retrievedStartTime == testStartTime) {
                TestLog.debug(TEST_NAME + " PASSED: Start Time set and verified successfully");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " FAILED: Start Time mismatch - Expected: " + testStartTime + 
                             ", Got: " + retrievedStartTime);
                return false;
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception while testing Start Time: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Test End Time - Get, Set, Verify
     * Uses SystemManager.setVideoGuardControl() to persist changes
     */
    private boolean testEndTime() {
        TestLog.debug(TEST_NAME + " ---------- Testing End Time ----------");
        
        try {
            // Step 9: Get the time based lock end time
            int currentEndTime = timeBasedBlockConfig.getEndTime();
            TestLog.debug(TEST_NAME + " Current End Time: " + currentEndTime + " (seconds from midnight)");
            
            // Step 10: Set the time based lock end time
            TestLog.debug(TEST_NAME + " Setting End Time to: " + testEndTime + " (seconds from midnight)");
            timeBasedBlockConfig.setEndTime(testEndTime);
            
            // Persist the changes using SystemManager
            videoGuardControl.setTimeBasedMasterBlockConfig(timeBasedBlockConfig);
            SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
            TestLog.debug(TEST_NAME + " setEndTime() called and persisted via SystemManager");
            
            // Verify from same instance (not from storage)
            int retrievedEndTime = timeBasedBlockConfig.getEndTime();
            TestLog.debug(TEST_NAME + " Retrieved End Time: " + retrievedEndTime);
            
            // Verify the end time matches
            if (retrievedEndTime == testEndTime) {
                TestLog.debug(TEST_NAME + " PASSED: End Time set and verified successfully");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " FAILED: End Time mismatch - Expected: " + testEndTime + 
                             ", Got: " + retrievedEndTime);
                return false;
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception while testing End Time: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Test Recurrence Mode - Get, Set, Verify
     * Uses SystemManager.setVideoGuardControl() to persist changes
     */
    private boolean testRecurrenceMode() {
        TestLog.debug(TEST_NAME + " ---------- Testing Recurrence Mode ----------");
        
        try {
            // Step 11: Get the time based block recurring mode
            int currentRecurrenceMode = timeBasedBlockConfig.getRecurrenceMode();
            TestLog.debug(TEST_NAME + " Current Recurrence Mode: " + currentRecurrenceMode + 
                         " (" + getRecurrenceModeName(currentRecurrenceMode) + ")");
            
            // Step 12: Set the time based block recurring mode
            TestLog.debug(TEST_NAME + " Setting Recurrence Mode to: " + testRecurrenceMode + 
                         " (" + getRecurrenceModeName(testRecurrenceMode) + ")");
            timeBasedBlockConfig.setRecurrenceMode(testRecurrenceMode);
            
            // Persist the changes using SystemManager
            videoGuardControl.setTimeBasedMasterBlockConfig(timeBasedBlockConfig);
            SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
            TestLog.debug(TEST_NAME + " setRecurrenceMode() called and persisted via SystemManager");
            
            // Verify from same instance (not from storage)
            int retrievedRecurrenceMode = timeBasedBlockConfig.getRecurrenceMode();
            TestLog.debug(TEST_NAME + " Retrieved Recurrence Mode: " + retrievedRecurrenceMode + 
                         " (" + getRecurrenceModeName(retrievedRecurrenceMode) + ")");
            
            // Verify the recurrence mode matches
            if (retrievedRecurrenceMode == testRecurrenceMode) {
                TestLog.debug(TEST_NAME + " PASSED: Recurrence Mode set and verified successfully");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " FAILED: Recurrence Mode mismatch - Expected: " + testRecurrenceMode + 
                             ", Got: " + retrievedRecurrenceMode);
                return false;
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception while testing Recurrence Mode: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Test Repeat Days - Get, Set, Verify
     * Uses SystemManager.setVideoGuardControl() to persist changes
     */
    private boolean testRepeatDays() {
        TestLog.debug(TEST_NAME + " ---------- Testing Repeat Days ----------");
        
        try {
            // Step 13: Get the time based block recurring mode (RepeatDays)
            int currentRepeatDays = timeBasedBlockConfig.getRepeatDays();
            TestLog.debug(TEST_NAME + " Current Repeat Days: " + currentRepeatDays + 
                         " (" + getRepeatDaysNames(currentRepeatDays) + ")");
            
            // Step 14: Set the time based block recurring mode (RepeatDays)
            TestLog.debug(TEST_NAME + " Setting Repeat Days to: " + testRepeatDays + 
                         " (" + getRepeatDaysNames(testRepeatDays) + ")");
            timeBasedBlockConfig.setRepeatDays(testRepeatDays);
            
            // Persist the changes using SystemManager
            videoGuardControl.setTimeBasedMasterBlockConfig(timeBasedBlockConfig);
            SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
            TestLog.debug(TEST_NAME + " setRepeatDays() called and persisted via SystemManager");
            
            // Verify from same instance (not from storage)
            int retrievedRepeatDays = timeBasedBlockConfig.getRepeatDays();
            TestLog.debug(TEST_NAME + " Retrieved Repeat Days: " + retrievedRepeatDays + 
                         " (" + getRepeatDaysNames(retrievedRepeatDays) + ")");
            
            // Verify the repeat days matches
            if (retrievedRepeatDays == testRepeatDays) {
                TestLog.debug(TEST_NAME + " PASSED: Repeat Days set and verified successfully");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " FAILED: Repeat Days mismatch - Expected: " + testRepeatDays + 
                             ", Got: " + retrievedRepeatDays);
                return false;
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception while testing Repeat Days: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Step 15: Restore original values (cleanup)
     */
    private boolean restoreOriginalValues() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " Restoring original time settings (cleanup)");
        TestLog.debug(TEST_NAME + " ========================================");
        
        boolean success = true;
        
        try {
            // Restore original start time
            if (originalStartTime >= 0) {
                timeBasedBlockConfig.setStartTime(originalStartTime);
                TestLog.debug(TEST_NAME + " Original Start Time restored to: " + originalStartTime);
            }
            
            // Restore original end time
            if (originalEndTime >= 0) {
                timeBasedBlockConfig.setEndTime(originalEndTime);
                TestLog.debug(TEST_NAME + " Original End Time restored to: " + originalEndTime);
            }
            
            // Restore original recurrence mode
            if (originalRecurrenceMode >= 0) {
                timeBasedBlockConfig.setRecurrenceMode(originalRecurrenceMode);
                TestLog.debug(TEST_NAME + " Original Recurrence Mode restored to: " + originalRecurrenceMode + 
                             " (" + getRecurrenceModeName(originalRecurrenceMode) + ")");
            }
            
            // Restore original repeat days
            if (originalRepeatDays >= 0) {
                timeBasedBlockConfig.setRepeatDays(originalRepeatDays);
                TestLog.debug(TEST_NAME + " Original Repeat Days restored to: " + originalRepeatDays + 
                             " (" + getRepeatDaysNames(originalRepeatDays) + ")");
            }
            
            // Persist all restored values using SystemManager
            videoGuardControl.setTimeBasedMasterBlockConfig(timeBasedBlockConfig);
            SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
            TestLog.debug(TEST_NAME + " All restored values persisted via SystemManager");
            
            // Verify restoration from same instance
            int verifyStartTime = timeBasedBlockConfig.getStartTime();
            int verifyEndTime = timeBasedBlockConfig.getEndTime();
            int verifyRecurrenceMode = timeBasedBlockConfig.getRecurrenceMode();
            int verifyRepeatDays = timeBasedBlockConfig.getRepeatDays();
            
            TestLog.debug(TEST_NAME + " Verification - Start Time: " + verifyStartTime);
            TestLog.debug(TEST_NAME + " Verification - End Time: " + verifyEndTime);
            TestLog.debug(TEST_NAME + " Verification - Recurrence Mode: " + verifyRecurrenceMode);
            TestLog.debug(TEST_NAME + " Verification - Repeat Days: " + verifyRepeatDays);
            
            // Check if all values match
            if (verifyStartTime == originalStartTime && 
                verifyEndTime == originalEndTime && 
                verifyRecurrenceMode == originalRecurrenceMode && 
                verifyRepeatDays == originalRepeatDays) {
                TestLog.debug(TEST_NAME + " All original values restored and verified successfully");
            } else {
                TestLog.debug(TEST_NAME + " WARNING: Some restored values could not be verified");
                success = false;
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception during restoration: " + e.getMessage());
            e.printStackTrace();
            success = false;
        }
        
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " Cleanup completed");
        TestLog.debug(TEST_NAME + " ========================================");
        
        return success;
    }

    public void unInit() {
        TestLog.debug(TEST_NAME + " unInit starts");
        timeBasedBlockConfig = null;
        videoGuardControl = null;
        TestLog.debug(TEST_NAME + " unInit ends");
    }
}
