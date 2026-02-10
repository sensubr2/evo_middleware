/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  PVR Settings
 *  File Name           :  S21_T17_PVRSettings.java
 *  Description         :  L3 Test for PVR Settings - RB depth, start guard and end guard time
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
import com.nds.epg.system.PVRControl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import java.io.IOException;

public class S21_T17_PVRSettings extends TestCase {

    private static final String TEST_NAME = "S21_T17_PVRSettings";
    private SystemManager systemManager = null;
    private PVRControl pvrControl = null;
    private boolean testPassed = true;
    
    // Guard time types
    private static final int GUARD_TIME_TYPE_START = 0;
    private static final int GUARD_TIME_TYPE_END = 1;
    
    // Default expected values (in milliseconds)
    private int defaultStartGuardTime = 10 * 60 * 1000;  // 10 minutes
    private int defaultEndGuardTime = 30 * 60 * 1000;    // 30 minutes
    private int defaultRBDuration = 45 * 60 * 1000;      // 45 minutes
    
    // Test values for guard times (in minutes) - read from config
    private int[] guardTimeTestValues = null;
    private int guardTimeValueCount = 0;
    
    // Test values for RB duration (in minutes) - read from config
    private int[] rbDurationTestValues = null;
    private int rbDurationValueCount = 0;
    
    // Maximum test values to check
    private static final int MAX_GUARD_TIME_VALUES = 10;
    private static final int MAX_RB_DURATION_VALUES = 10;
    
    // Original values to restore at cleanup
    private int originalStartGuardTime = 0;
    private int originalEndGuardTime = 0;
    private int originalRBDuration = 0;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " init start");
        
        // Get SystemManager instance
        systemManager = SystemManager.getInstance();
        if (systemManager == null) {
            TestLog.debug(TEST_NAME + " CRITICAL: SystemManager is null");
            setResult(FAIL);
            return false;
        }
        TestLog.debug(TEST_NAME + " SystemManager retrieved successfully");
        
        // Read configuration from droid.cfg
        readDroidCfgParam();
        
        // Validate values were loaded
        if (guardTimeValueCount == 0 || rbDurationValueCount == 0) {
            TestLog.debug(TEST_NAME + " CRITICAL: Required test values not found in config");
            TestLog.debug(TEST_NAME + " CRITICAL: Please add GUARD_TIME_VALUE_* and RB_DURATION_VALUE_* to [PVR_SETTINGS] section in droid.cfg");
            setResult(FAIL);
            return false;
        }
        
        TestLog.debug(TEST_NAME + " Successfully loaded " + guardTimeValueCount + " guard time test values");
        TestLog.debug(TEST_NAME + " Successfully loaded " + rbDurationValueCount + " RB duration test values");
        
        TestLog.debug(TEST_NAME + " init ends successfully");
        return true;
    }
    
    private void readDroidCfgParam() {
        TestLog.debug(TEST_NAME + " Reading config from droid.cfg");
        DroidConfig droidConfig = new DroidConfig();
        
        // Temporary arrays to hold values during discovery
        int[] tempGuardTimeValues = new int[MAX_GUARD_TIME_VALUES];
        int[] tempRBDurationValues = new int[MAX_RB_DURATION_VALUES];
        int validCount = 0;
        int rbValidCount = 0;
        int status = 0;
        
        try {
            status = droidConfig.openDroidCfgFile();
            TestLog.debug(TEST_NAME + " openDroidCfgFile status: " + status);
            
            // Read default expected values from PVR_SETTINGS section (in minutes, convert to ms)
            try {
                int startGuardMinutes = droidConfig.getInteger("PVR_SETTINGS", "DEFAULT_START_GUARD_TIME");
                defaultStartGuardTime = startGuardMinutes * 60 * 1000;
                TestLog.debug(TEST_NAME + " Read DEFAULT_START_GUARD_TIME = " + startGuardMinutes + " minutes (" + defaultStartGuardTime + " ms)");
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + " DEFAULT_START_GUARD_TIME not found in config, using expected value: " + (defaultStartGuardTime / 60000) + " minutes");
            }
            
            try {
                int endGuardMinutes = droidConfig.getInteger("PVR_SETTINGS", "DEFAULT_END_GUARD_TIME");
                defaultEndGuardTime = endGuardMinutes * 60 * 1000;
                TestLog.debug(TEST_NAME + " Read DEFAULT_END_GUARD_TIME = " + endGuardMinutes + " minutes (" + defaultEndGuardTime + " ms)");
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + " DEFAULT_END_GUARD_TIME not found in config, using expected value: " + (defaultEndGuardTime / 60000) + " minutes");
            }
            
            try {
                int rbDurationMinutes = droidConfig.getInteger("PVR_SETTINGS", "DEFAULT_RB_DURATION");
                defaultRBDuration = rbDurationMinutes * 60 * 1000;
                TestLog.debug(TEST_NAME + " Read DEFAULT_RB_DURATION = " + rbDurationMinutes + " minutes (" + defaultRBDuration + " ms)");
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + " DEFAULT_RB_DURATION not found in config, using expected value: " + (defaultRBDuration / 60000) + " minutes");
            }
            
            // Read guard time test values (in minutes) from PVR_SETTINGS section
            for (int i = 0; i < MAX_GUARD_TIME_VALUES; i++) {
                String sectionName = "PVR_SETTINGS";
                String keyName = "GUARD_TIME_VALUE_" + i;
                
                try {
                    int timeInMinutes = droidConfig.getInteger(sectionName, keyName);
                    tempGuardTimeValues[validCount] = timeInMinutes;
                    validCount++;
                    TestLog.debug(TEST_NAME + " Successfully read " + keyName + " = " + timeInMinutes + " minutes");
                } catch (InvalidParameterException e) {
                    // Key not found - no more values
                    break;
                }
            }
            
            // Read RB duration test values (in minutes) from PVR_SETTINGS section
            for (int i = 0; i < MAX_RB_DURATION_VALUES; i++) {
                String sectionName = "PVR_SETTINGS";
                String rbKeyName = "RB_DURATION_VALUE_" + i;
                
                try {
                    int durationInMinutes = droidConfig.getInteger(sectionName, rbKeyName);
                    tempRBDurationValues[rbValidCount] = durationInMinutes;
                    rbValidCount++;
                    TestLog.debug(TEST_NAME + " Successfully read " + rbKeyName + " = " + durationInMinutes + " minutes");
                } catch (InvalidParameterException e) {
                    // Key not found - no more values
                    break;
                }
            }
            
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " IllegalArgumentException while reading config: " + e.getMessage());
            e.printStackTrace();
        } catch (IOException e) {
            TestLog.debug(TEST_NAME + " IOException while reading config: " + e.getMessage());
            e.printStackTrace();
        } finally {
            try {
                status = droidConfig.closeFile();
                TestLog.debug(TEST_NAME + " closeFile status: " + status);
            } catch (IOException e) {
                TestLog.debug(TEST_NAME + " IOException while closing config file: " + e.getMessage());
                e.printStackTrace();
            }
        }
        
        // Set the actual count and create right-sized arrays
        guardTimeValueCount = validCount;
        if (validCount > 0) {
            guardTimeTestValues = new int[validCount];
            for (int i = 0; i < validCount; i++) {
                guardTimeTestValues[i] = tempGuardTimeValues[i];
            }
        }
        
        rbDurationValueCount = rbValidCount;
        if (rbValidCount > 0) {
            rbDurationTestValues = new int[rbValidCount];
            for (int i = 0; i < rbValidCount; i++) {
                rbDurationTestValues[i] = tempRBDurationValues[i];
            }
        }
        
        TestLog.debug(TEST_NAME + " Auto-detected " + guardTimeValueCount + " guard time test values in config");
        TestLog.debug(TEST_NAME + " Auto-detected " + rbDurationValueCount + " RB duration test values in config");
    }

    public void execute() {
        TestLog.debug(TEST_NAME + " execute starts");
        
        try {
            // Step 1: Get and validate default PVR control values
            if (!testGetAndValidateDefaultValues()) {
                testPassed = false;
            }
            
            // Step 2: Test setting and validating guard times in loop
            else if (!testSetAndValidateGuardTimes()) {
                testPassed = false;
            }
            
            // Step 3: Test setting and validating RB duration in loop
            else if (!testSetAndValidateRBDuration()) {
                testPassed = false;
            }
            
            // Step 4: Restore original values (cleanup)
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
            TestLog.debug(TEST_NAME + " Exception in execute: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
        
        TestLog.debug(TEST_NAME + " execute ends");
    }
    
    /**
     * Step 1: Get default PVR control values and validate against expected defaults
     */
    private boolean testGetAndValidateDefaultValues() {
        TestLog.debug(TEST_NAME + " Step 1: Getting and validating default PVR values");
        
        try {
            // Get PVRControl object from SystemManager
            pvrControl = systemManager.getXTVControl();
            if (pvrControl == null) {
                TestLog.debug(TEST_NAME + " ERROR: PVRControl is null");
                return false;
            }
            TestLog.debug(TEST_NAME + " PVRControl retrieved successfully");
            
            // Get current values and store as originals
            originalStartGuardTime = pvrControl.getRecordGuardTime(GUARD_TIME_TYPE_START);
            originalEndGuardTime = pvrControl.getRecordGuardTime(GUARD_TIME_TYPE_END);
            originalRBDuration = pvrControl.getRBDuration();
            
            TestLog.debug(TEST_NAME + " Current PVR values:");
            TestLog.debug(TEST_NAME + "   Start Guard Time: " + originalStartGuardTime + " ms (" + (originalStartGuardTime / 60000) + " min)");
            TestLog.debug(TEST_NAME + "   End Guard Time: " + originalEndGuardTime + " ms (" + (originalEndGuardTime / 60000) + " min)");
            TestLog.debug(TEST_NAME + "   RB Duration: " + originalRBDuration + " ms (" + (originalRBDuration / 60000) + " min)");
            
            // Compare with expected defaults from droid.cfg
            if (originalStartGuardTime != defaultStartGuardTime) {
                TestLog.debug(TEST_NAME + " FAIL: Start Guard Time mismatch - Expected: " + defaultStartGuardTime + " ms, Got: " + originalStartGuardTime + " ms");
                TestLog.debug(TEST_NAME + " Step 1 FAILED - Default values do not match expected values from droid.cfg");
                return false;
            } else {
                TestLog.debug(TEST_NAME + " PASS: Start Guard Time matches expected default");
            }
            
            if (originalEndGuardTime != defaultEndGuardTime) {
                TestLog.debug(TEST_NAME + " FAIL: End Guard Time mismatch - Expected: " + defaultEndGuardTime + " ms, Got: " + originalEndGuardTime + " ms");
                TestLog.debug(TEST_NAME + " Step 1 FAILED - Default values do not match expected values from droid.cfg");
                return false;
            } else {
                TestLog.debug(TEST_NAME + " PASS: End Guard Time matches expected default");
            }
            
            if (originalRBDuration != defaultRBDuration) {
                TestLog.debug(TEST_NAME + " FAIL: RB Duration mismatch - Expected: " + defaultRBDuration + " ms, Got: " + originalRBDuration + " ms");
                TestLog.debug(TEST_NAME + " Step 1 FAILED - Default values do not match expected values from droid.cfg");
                return false;
            }             
            TestLog.debug(TEST_NAME + " Step 1 completed successfully");
            return true;
            
        } catch (PersistentStoreException e) {
            TestLog.debug(TEST_NAME + " PersistentStoreException getting PVR values: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " InvalidParameterException getting PVR values: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " Exception getting PVR values: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }
    
    /**
     * Step 2: Test setting and validating guard times for all configured values
     */
    private boolean testSetAndValidateGuardTimes() {
        TestLog.debug(TEST_NAME + " Step 2: Testing guard time set/get operations");
        
        boolean allTestsPassed = true;
        
        // Test each guard time value
        for (int i = 0; i < guardTimeValueCount; i++) {
            int guardTimeMinutes = guardTimeTestValues[i];
            int guardTimeMs = guardTimeMinutes * 60 * 1000;
            
            TestLog.debug(TEST_NAME + " Testing value set [" + (i + 1) + "/" + guardTimeValueCount + "]: GuardTime=" + guardTimeMinutes + " min");
            
            try {
                // Set start guard time
                pvrControl.setRecordGuardTime(guardTimeMs, GUARD_TIME_TYPE_START);
                TestLog.debug(TEST_NAME + "   Set Start Guard Time to: " + guardTimeMs + " ms");
                
                // Set end guard time
                pvrControl.setRecordGuardTime(guardTimeMs, GUARD_TIME_TYPE_END);
                TestLog.debug(TEST_NAME + "   Set End Guard Time to: " + guardTimeMs + " ms");
                
                // Commit the changes to persistent store
                systemManager.setXTVControl(pvrControl);
                TestLog.debug(TEST_NAME + "   Changes committed to persistent store");
                
                // Re-read PVRControl to verify changes
                pvrControl = systemManager.getXTVControl();
                if (pvrControl == null) {
                    TestLog.debug(TEST_NAME + "   ERROR: PVRControl is null after re-reading");
                    allTestsPassed = false;
                    break;
                }
                
                // Validate start guard time
                int readStartTime = pvrControl.getRecordGuardTime(GUARD_TIME_TYPE_START);
                if (readStartTime != guardTimeMs) {
                    TestLog.debug(TEST_NAME + "   FAIL: Start Guard Time mismatch - Set: " + guardTimeMs + " ms, Read: " + readStartTime + " ms");
                    allTestsPassed = false;
                    break;
                }
                
                // Validate end guard time
                int readEndTime = pvrControl.getRecordGuardTime(GUARD_TIME_TYPE_END);
                if (readEndTime != guardTimeMs) {
                    TestLog.debug(TEST_NAME + "   FAIL: End Guard Time mismatch - Set: " + guardTimeMs + " ms, Read: " + readEndTime + " ms");
                    allTestsPassed = false;
                    break;
                }
                
            } catch (PersistentStoreException e) {
                TestLog.debug(TEST_NAME + "   PersistentStoreException: " + e.getMessage());
                e.printStackTrace();
                allTestsPassed = false;
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + "   InvalidParameterException: " + e.getMessage());
                e.printStackTrace();
                allTestsPassed = false;
            } catch (Exception e) {
                TestLog.debug(TEST_NAME + "   Exception: " + e.getMessage());
                e.printStackTrace();
                allTestsPassed = false;
            }
        }
        
        TestLog.debug(TEST_NAME + " Step 2 completed with status " + allTestsPassed);
        return allTestsPassed;
    }
    
    /**
     * Step 3: Test setting and validating RB duration for all configured values
     */
    private boolean testSetAndValidateRBDuration() {
        TestLog.debug(TEST_NAME + " Step 3: Testing RB duration set/get operations");
        
        boolean allTestsPassed = true;
        
        // Test each RB duration value
        for (int i = 0; i < rbDurationValueCount; i++) {
            int rbDurationMinutes = rbDurationTestValues[i];
            int rbDurationMs = rbDurationMinutes * 60 * 1000;
            
            TestLog.debug(TEST_NAME + " Testing RB duration [" + (i + 1) + "/" + rbDurationValueCount + "]: Duration=" + rbDurationMinutes + " min");
            
            try {
                // Set RB duration
                pvrControl.setRBDuration(rbDurationMs, true);
                TestLog.debug(TEST_NAME + "   Set RB Duration to: " + rbDurationMs + " ms");
                
                // Commit the changes to persistent store
                systemManager.setXTVControl(pvrControl);
                TestLog.debug(TEST_NAME + "   Changes committed to persistent store");
                
                // Re-read PVRControl to verify changes
                pvrControl = systemManager.getXTVControl();
                if (pvrControl == null) {
                    TestLog.debug(TEST_NAME + "   ERROR: PVRControl is null after re-reading");
                    allTestsPassed = false;
                    break;
                }
                
                // Validate RB duration
                int readRBDuration = pvrControl.getRBDuration();
                if (readRBDuration != rbDurationMs) {
                    TestLog.debug(TEST_NAME + "   FAIL: RB Duration mismatch - Set: " + rbDurationMs + " ms, Read: " + readRBDuration + " ms");
                    allTestsPassed = false;
                    break;
                }
                
            } catch (PersistentStoreException e) {
                TestLog.debug(TEST_NAME + "   PersistentStoreException: " + e.getMessage());
                e.printStackTrace();
                allTestsPassed = false;
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + "   InvalidParameterException: " + e.getMessage());
                e.printStackTrace();
                allTestsPassed = false;
            } catch (Exception e) {
                TestLog.debug(TEST_NAME + "   Exception: " + e.getMessage());
                e.printStackTrace();
                allTestsPassed = false;
            }
        }
        
        TestLog.debug(TEST_NAME + " Step 3 completed with status " + allTestsPassed);
        
        return allTestsPassed;
    }
    
    /**
     * Step 4: Restore original values
     */
    private boolean restoreOriginalValues() {
        TestLog.debug(TEST_NAME + " Step 4: Restoring original PVR values");
        
        try {
            // Restore start guard time
            pvrControl.setRecordGuardTime(originalStartGuardTime, GUARD_TIME_TYPE_START);
            TestLog.debug(TEST_NAME + "   Restored Start Guard Time to: " + originalStartGuardTime + " ms");
            
            // Restore end guard time
            pvrControl.setRecordGuardTime(originalEndGuardTime, GUARD_TIME_TYPE_END);
            TestLog.debug(TEST_NAME + "   Restored End Guard Time to: " + originalEndGuardTime + " ms");
            
            // Restore RB duration (if it was modified)
            // Note: Current test doesn't modify RB duration, but included for completeness
            pvrControl.setRBDuration(originalRBDuration, true);
            TestLog.debug(TEST_NAME + "   Restored RB Duration to: " + originalRBDuration + " ms");
            
            // Commit the changes
            systemManager.setXTVControl(pvrControl);
            TestLog.debug(TEST_NAME + "   Original values committed to persistent store");
            
            // Verify restoration
            pvrControl = systemManager.getXTVControl();
            if (pvrControl == null) {
                TestLog.debug(TEST_NAME + "   ERROR: PVRControl is null after restoration");
                return false;
            }
            
            int verifyStart = pvrControl.getRecordGuardTime(GUARD_TIME_TYPE_START);
            int verifyEnd = pvrControl.getRecordGuardTime(GUARD_TIME_TYPE_END);
            int verifyRB = pvrControl.getRBDuration();
            
            if (verifyStart != originalStartGuardTime || verifyEnd != originalEndGuardTime || verifyRB != originalRBDuration) {
                TestLog.debug(TEST_NAME + "   WARNING: Verification mismatch after restoration");
                TestLog.debug(TEST_NAME + "     Start: Expected=" + originalStartGuardTime + ", Got=" + verifyStart);
                TestLog.debug(TEST_NAME + "     End: Expected=" + originalEndGuardTime + ", Got=" + verifyEnd);
                TestLog.debug(TEST_NAME + "     RB: Expected=" + originalRBDuration + ", Got=" + verifyRB);
                return false;
            }
            
            TestLog.debug(TEST_NAME + " Step 4 completed successfully - Original values restored");
            return true;
            
        } catch (PersistentStoreException e) {
            TestLog.debug(TEST_NAME + " PersistentStoreException restoring values: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " InvalidParameterException restoring values: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " Exception restoring values: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    public void unInit() {
        TestLog.debug(TEST_NAME + " unInit starts");
        pvrControl = null;
        systemManager = null;
        guardTimeTestValues = null;
        rbDurationTestValues = null;
        TestLog.debug(TEST_NAME + " unInit ends");
    }
}


