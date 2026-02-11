/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Clear Lock Settings
 *  File Name           :  S21_T14_ClearLockSettings.java
 *  Description         :  L3 Test for Clear Lock Settings using TimeBasedBlockConfig APIs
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

public class S21_T14_ClearLockSettings extends TestCase {

    private static final String TEST_NAME = "S21_T14_ClearLockSettings";
    private VideoGuardControl videoGuardControl = null;
    private TimeBasedBlockConfig timeBasedBlockConfig = null;
    private boolean testPassed = true;
    
    // Test data values read from droid.cfg
    private int testStartTime = -1;
    private int testEndTime = -1;
    private int testRecurrenceMode = -1;
    private int testRepeatDays = -1;
    
    // Original values to restore at cleanup
    private int originalBlockMode = -1;
    private boolean originalEnabledStatus = false;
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
            TestLog.debug(TEST_NAME + " Current values - StartTime: " + testStartTime + 
                         ", EndTime: " + testEndTime + 
                         ", RecurrenceMode: " + testRecurrenceMode + 
                         ", RepeatDays: " + testRepeatDays);
            setResult(FAIL);
            return false;
        }
        
        TestLog.debug(TEST_NAME + " Successfully loaded test data from droid.cfg - StartTime: " + testStartTime + 
                     ", EndTime: " + testEndTime + ", RecurrenceMode: " + testRecurrenceMode + 
                     ", RepeatDays: " + testRepeatDays);
        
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

    public void execute() {
        TestLog.debug(TEST_NAME + " execute starts");
        
        try {
            // Step 1: Get block mode and disable if enabled
            if (!disableMasterLock()) {
                testPassed = false;
            }
            
            // Step 2: Test setting and validating all time settings
            else if (!testSetAndValidateTimeSettings()) {
                testPassed = false;
            }
            
            // Step 3: Restore original values (cleanup)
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
     * Step 1: Get block mode and disable if enabled
     * Merged testGetBlockMode() and testEnabledStatus()
     */
    private boolean disableMasterLock() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " Step 1: Get Block Mode and Disable if Enabled");
        TestLog.debug(TEST_NAME + " ========================================");
        
        try {
            // Get the time based block Mode
            originalBlockMode = timeBasedBlockConfig.getBlockMode();
            TestLog.debug(TEST_NAME + " Current Block Mode: " + originalBlockMode + 
                         " (" + getBlockModeName(originalBlockMode) + ")");
            TestLog.debug(TEST_NAME + " getBlockMode() API test PASSED");
            
            // Get the time based block mode status
            originalEnabledStatus = timeBasedBlockConfig.isEnabled();
            TestLog.debug(TEST_NAME + " Current Enabled Status: " + originalEnabledStatus);
            
            // Disable if enabled
            if (originalEnabledStatus) {
                TestLog.debug(TEST_NAME + " Disabling time based block (currently enabled)");
                timeBasedBlockConfig.enable(false);
                TestLog.debug(TEST_NAME + " enable(false) called successfully");
                
                // Persist the changes using SystemManager
                videoGuardControl.setTimeBasedMasterBlockConfig(timeBasedBlockConfig);
                SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
                TestLog.debug(TEST_NAME + " Changes persisted via SystemManager");
                
                // Verify the enabled status from same instance
                boolean verifyEnabledStatus = timeBasedBlockConfig.isEnabled();
                TestLog.debug(TEST_NAME + " Retrieved Enabled Status from same instance: " + verifyEnabledStatus);
                
                // Verify the status is disabled
                if (!verifyEnabledStatus) {
                    TestLog.debug(TEST_NAME + " PASSED: Time based block is disabled as expected");
                    return true;
                } else {
                    TestLog.debug(TEST_NAME + " FAILED: Expected disabled status, but got enabled");
                    return false;
                }
            } else {
                TestLog.debug(TEST_NAME + " Time based block is already disabled, no changes needed");
                TestLog.debug(TEST_NAME + " PASSED: Time based block is disabled as expected");
                return true;
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception while testing block mode and enabled status: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Step 2: Test setting and validating all time settings
     */
    private boolean testSetAndValidateTimeSettings() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " Step 2: Testing Set and Validate Time Settings");
        TestLog.debug(TEST_NAME + " ========================================");
        
        try {
            // Get all original values
            originalStartTime = timeBasedBlockConfig.getStartTime();
            originalEndTime = timeBasedBlockConfig.getEndTime();
            originalRecurrenceMode = timeBasedBlockConfig.getRecurrenceMode();
            originalRepeatDays = timeBasedBlockConfig.getRepeatDays();
            
            TestLog.debug(TEST_NAME + " Original Values - StartTime: " + originalStartTime + 
                         ", EndTime: " + originalEndTime + 
                         ", RecurrenceMode: " + originalRecurrenceMode + 
                         " (" + getRecurrenceModeName(originalRecurrenceMode) + ")" +
                         ", RepeatDays: " + originalRepeatDays + 
                         " (" + getRepeatDaysNames(originalRepeatDays) + ")");
            
            // Set all time settings together
            TestLog.debug(TEST_NAME + " Setting all time settings...");
            timeBasedBlockConfig.setStartTime(testStartTime);
            timeBasedBlockConfig.setEndTime(testEndTime);
            timeBasedBlockConfig.setRecurrenceMode(testRecurrenceMode);
            timeBasedBlockConfig.setRepeatDays(testRepeatDays);
            
            TestLog.debug(TEST_NAME + " Test Values - StartTime: " + testStartTime + 
                         ", EndTime: " + testEndTime + 
                         ", RecurrenceMode: " + testRecurrenceMode + 
                         " (" + getRecurrenceModeName(testRecurrenceMode) + ")" +
                         ", RepeatDays: " + testRepeatDays + 
                         " (" + getRepeatDaysNames(testRepeatDays) + ")");
            
            // Persist all changes together using SystemManager
            videoGuardControl.setTimeBasedMasterBlockConfig(timeBasedBlockConfig);
            SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
            TestLog.debug(TEST_NAME + " All time settings persisted via SystemManager");
            
            // Validate all settings in one shot - get fresh instances from system
            TestLog.debug(TEST_NAME + " Validating all time settings from persisted data...");
            VideoGuardControl verifyVideoGuardControl = SystemManager.getInstance().getVideoGuardControl();
            TimeBasedBlockConfig verifyTimeBasedBlockConfig = verifyVideoGuardControl.getTimeBasedMasterBlockConfig();
            
            int retrievedStartTime = verifyTimeBasedBlockConfig.getStartTime();
            int retrievedEndTime = verifyTimeBasedBlockConfig.getEndTime();
            int retrievedRecurrenceMode = verifyTimeBasedBlockConfig.getRecurrenceMode();
            int retrievedRepeatDays = verifyTimeBasedBlockConfig.getRepeatDays();
            
            TestLog.debug(TEST_NAME + " Retrieved Values - StartTime: " + retrievedStartTime + 
                         ", EndTime: " + retrievedEndTime + 
                         ", RecurrenceMode: " + retrievedRecurrenceMode + 
                         " (" + getRecurrenceModeName(retrievedRecurrenceMode) + ")" +
                         ", RepeatDays: " + retrievedRepeatDays + 
                         " (" + getRepeatDaysNames(retrievedRepeatDays) + ")");
            
            // Check if all values match
            boolean allMatch = (retrievedStartTime == testStartTime) &&
                              (retrievedEndTime == testEndTime) &&
                              (retrievedRecurrenceMode == testRecurrenceMode) &&
                              (retrievedRepeatDays == testRepeatDays);
            
            if (allMatch) {
                TestLog.debug(TEST_NAME + " PASSED: All time settings set and verified successfully");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " FAILED: Some time settings mismatched");
                if (retrievedStartTime != testStartTime) {
                    TestLog.debug(TEST_NAME + " FAILED: Start Time mismatch - Expected: " + testStartTime + 
                                 ", Got: " + retrievedStartTime);
                }
                if (retrievedEndTime != testEndTime) {
                    TestLog.debug(TEST_NAME + " FAILED: End Time mismatch - Expected: " + testEndTime + 
                                 ", Got: " + retrievedEndTime);
                }
                if (retrievedRecurrenceMode != testRecurrenceMode) {
                    TestLog.debug(TEST_NAME + " FAILED: Recurrence Mode mismatch - Expected: " + testRecurrenceMode + 
                                 " (" + getRecurrenceModeName(testRecurrenceMode) + "), Got: " + retrievedRecurrenceMode + 
                                 " (" + getRecurrenceModeName(retrievedRecurrenceMode) + ")");
                }
                if (retrievedRepeatDays != testRepeatDays) {
                    TestLog.debug(TEST_NAME + " FAILED: Repeat Days mismatch - Expected: " + testRepeatDays + 
                                 " (" + getRepeatDaysNames(testRepeatDays) + "), Got: " + retrievedRepeatDays + 
                                 " (" + getRepeatDaysNames(retrievedRepeatDays) + ")");
                }
                return false;
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception while setting/validating time settings: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Step 3: Restore original values (cleanup)
     */
    private boolean restoreOriginalValues() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " Step 3: Restoring original values (cleanup)");
        TestLog.debug(TEST_NAME + " ========================================");
        
        boolean success = true;
        
        try {
            // Restore original enabled status only if it was modified (was enabled, so we disabled it)
            if (originalEnabledStatus) {
                timeBasedBlockConfig.enable(originalEnabledStatus);
                TestLog.debug(TEST_NAME + " Original Enabled Status restored to: " + originalEnabledStatus);
            } else {
                TestLog.debug(TEST_NAME + " Enabled Status was not modified (was already disabled), no restoration needed");
            }
            
            // Restore original start time
            if (originalStartTime >= 0) {
                timeBasedBlockConfig.setStartTime(originalStartTime);
                TestLog.debug(TEST_NAME + " Original Start Time restored to: " + originalStartTime + " (seconds from midnight)");
            }
            
            // Restore original end time
            if (originalEndTime >= 0) {
                timeBasedBlockConfig.setEndTime(originalEndTime);
                TestLog.debug(TEST_NAME + " Original End Time restored to: " + originalEndTime + " (seconds from midnight)");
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
            
            // Verify restoration from fresh instances
            VideoGuardControl verifyVideoGuardControl = SystemManager.getInstance().getVideoGuardControl();
            TimeBasedBlockConfig verifyTimeBasedBlockConfig = verifyVideoGuardControl.getTimeBasedMasterBlockConfig();
            
            boolean verifyEnabledStatus = verifyTimeBasedBlockConfig.isEnabled();
            int verifyStartTime = verifyTimeBasedBlockConfig.getStartTime();
            int verifyEndTime = verifyTimeBasedBlockConfig.getEndTime();
            int verifyRecurrenceMode = verifyTimeBasedBlockConfig.getRecurrenceMode();
            int verifyRepeatDays = verifyTimeBasedBlockConfig.getRepeatDays();
            
            TestLog.debug(TEST_NAME + " Verification - Enabled Status: " + verifyEnabledStatus);
            TestLog.debug(TEST_NAME + " Verification - Start Time: " + verifyStartTime);
            TestLog.debug(TEST_NAME + " Verification - End Time: " + verifyEndTime);
            TestLog.debug(TEST_NAME + " Verification - Recurrence Mode: " + verifyRecurrenceMode + 
                         " (" + getRecurrenceModeName(verifyRecurrenceMode) + ")");
            TestLog.debug(TEST_NAME + " Verification - Repeat Days: " + verifyRepeatDays + 
                         " (" + getRepeatDaysNames(verifyRepeatDays) + ")");
            
            // Check if values match (only verify enabled status if it was modified)
            boolean enabledMatch = originalEnabledStatus ? (verifyEnabledStatus == originalEnabledStatus) : true;
            boolean allMatch = enabledMatch &&
                              (verifyStartTime == originalStartTime) &&
                              (verifyEndTime == originalEndTime) &&
                              (verifyRecurrenceMode == originalRecurrenceMode) &&
                              (verifyRepeatDays == originalRepeatDays);
            
            if (allMatch) {
                TestLog.debug(TEST_NAME + " All original values restored and verified successfully");
            } else {
                TestLog.debug(TEST_NAME + " WARNING: Some restored values could not be verified");
                if (originalEnabledStatus && verifyEnabledStatus != originalEnabledStatus) {
                    TestLog.debug(TEST_NAME + " WARNING: Enabled Status mismatch - Expected: " + originalEnabledStatus + 
                                 ", Got: " + verifyEnabledStatus);
                }
                if (verifyStartTime != originalStartTime) {
                    TestLog.debug(TEST_NAME + " WARNING: Start Time mismatch - Expected: " + originalStartTime + 
                                 ", Got: " + verifyStartTime);
                }
                if (verifyEndTime != originalEndTime) {
                    TestLog.debug(TEST_NAME + " WARNING: End Time mismatch - Expected: " + originalEndTime + 
                                 ", Got: " + verifyEndTime);
                }
                if (verifyRecurrenceMode != originalRecurrenceMode) {
                    TestLog.debug(TEST_NAME + " WARNING: Recurrence Mode mismatch - Expected: " + originalRecurrenceMode + 
                                 ", Got: " + verifyRecurrenceMode);
                }
                if (verifyRepeatDays != originalRepeatDays) {
                    TestLog.debug(TEST_NAME + " WARNING: Repeat Days mismatch - Expected: " + originalRepeatDays + 
                                 ", Got: " + verifyRepeatDays);
                }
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
    
    /**
     * Read test data from droid.cfg file
     */
    private void readDroidCfgParam() {
        TestLog.debug(TEST_NAME + " Reading config from droid.cfg");
        DroidConfig droidConfig = new DroidConfig();
        
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(TEST_NAME + " openDroidCfgFile status: " + status);
            
            try {
                String sectionName = "SETTINGS";
                
                // Read all config values in single try block
                testStartTime = Integer.parseInt(droidConfig.getString(sectionName, "SET_TIME_START_TIME"));
                testEndTime = Integer.parseInt(droidConfig.getString(sectionName, "SET_TIME_END_TIME"));
                testRecurrenceMode = Integer.parseInt(droidConfig.getString(sectionName, "SET_TIME_RECURRENCE_MODE"));
                testRepeatDays = Integer.parseInt(droidConfig.getString(sectionName, "SET_TIME_REPEAT_DAYS"));
                
                TestLog.debug(TEST_NAME + " Config values read - StartTime: " + testStartTime + ", EndTime: " + testEndTime + ", RecurrenceMode: " + testRecurrenceMode + ", RepeatDays: " + testRepeatDays);
                
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + " ERROR: Required config parameter missing: " + e.getMessage());
                e.printStackTrace();
            } catch (NumberFormatException e) {
                TestLog.debug(TEST_NAME + " ERROR: Config parameter is not a valid integer: " + e.getMessage());
                e.printStackTrace();
            } finally {
                // Always close the file, even if an exception occurs
                status = droidConfig.closeFile();
                TestLog.debug(TEST_NAME + " closeFile status: " + status);
            }
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " IllegalArgumentException while reading config: " + e.getMessage());
            e.printStackTrace();
        } catch (IOException e) {
            TestLog.debug(TEST_NAME + " IOException while reading config: " + e.getMessage());
            e.printStackTrace();
        }
    }
    
    /**
     * Get human-readable block mode name
     */
    private String getBlockModeName(int mode) {
        switch (mode) {
            case 0: // BLOCK_MODE_INVALID
                return "INVALID";
            case 1: // BLOCK_MODE_SERVICE_LOCK
                return "SERVICE_LOCK";
            case 2: // BLOCK_MODE_MASTER_LOCK
                return "MASTER_LOCK";
            default:
                return "UNKNOWN";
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
}

