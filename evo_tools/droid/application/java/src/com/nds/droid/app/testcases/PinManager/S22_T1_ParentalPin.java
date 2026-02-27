/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  PinManager - Parental PIN Change and Verification
 *  File Name           :  S22_T1_ParentalPin.java
 *  Description         :  Test case to verify parental PIN change operations including
 *                         verification of current PIN, changing to new PIN, verifying
 *                         new PIN works, confirming old PIN fails, and reverting PIN.
 *  Author              :  L3 Test Team
 */

package com.nds.droid.app.testcases.PinManager;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * S22_T1_ParentalPin - Parental PIN Change and Verification Test
 * 
 * Test Purpose:
 * This test validates the complete PIN change lifecycle including:
 * 1. Verification of current PIN
 * 2. Changing PIN to a new value
 * 3. Verification that new PIN works
 * 4. Verification that old PIN fails after change
 * 5. Reverting PIN back to original value
 * 
 * Test Scope:
 * - PIN verification with valid credentials
 * - PIN change operation
 * - PIN verification failure with invalid credentials
 * - PIN revert operation
 * 
 * Prerequisites:
 * - System must support PIN management
 * - PIN type must be configured in droid.cfg
 * - Current PIN must be set correctly in system
 */
public class S22_T1_ParentalPin extends TestCase {
    
    private static final String TEST_NAME = "S22_T1_ParentalPin";
    private static final String CONFIG_SECTION = "PARENTAL_PIN_TEST";
    
    // PIN Manager instance
    private PinManager pinManager = null;
    
    // Configuration holder
    private TestConfig testConfig = null;
    
    // Test state tracking
    private boolean step1Passed = false; // Verify current PIN
    private boolean step2Passed = false; // Change to new PIN
    private boolean step3Passed = false; // Verify new PIN
    private boolean step4Passed = false; // Old PIN should fail
    private boolean step5Passed = false; // Revert PIN
    
    // Inner class for configuration
    private static class TestConfig {
        int pinType = -1;
        byte[] currentPin = new byte[4];
        byte[] newPin = new byte[4];
    }
    
    /**
     * Initialization method - Setup and configuration loading
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " PARENTAL PIN CHANGE TEST");
        TestLog.debug(TEST_NAME + " ========================================");
        
        try {
            // Get PinManager instance
            pinManager = PinManager.getInstance();
            if (pinManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: PinManager is null");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(TEST_NAME + " PinManager initialized successfully");
            
            // Load configuration
            testConfig = new TestConfig();
            if (!loadConfiguration()) {
                TestLog.debug(TEST_NAME + " CRITICAL: Configuration load failed");
                setResult(FAIL);
                return false;
            }
            
            TestLog.debug(TEST_NAME + " init completed successfully");
            return true;
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Exception in init: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        }
    }
    
    /**
     * Load configuration from droid.cfg
     */
    private boolean loadConfiguration() {
        TestLog.debug(TEST_NAME + " Loading configuration from droid.cfg");
        DroidConfig droidConfig = new DroidConfig();
        
        try {
            int status = droidConfig.openDroidCfgFile();
            if (status != 0) {
                TestLog.debug(TEST_NAME + " ERROR: Failed to open droid.cfg");
                return false;
            }
            
            // Read PIN type (mandatory)
            testConfig.pinType = droidConfig.getInteger(CONFIG_SECTION, "PIN_TYPE");
            TestLog.debug(TEST_NAME + " Config PIN_TYPE: " + testConfig.pinType);
            
            // Read current PIN as string (mandatory)
            String currentPinStr = droidConfig.getString(CONFIG_SECTION, "CURRENT_PIN");
            if (currentPinStr == null || currentPinStr.length() != 4) {
                TestLog.debug(TEST_NAME + " ERROR: CURRENT_PIN must be exactly 4 digits");
                return false;
            }
            
            // Convert string directly to byte array
            testConfig.currentPin = currentPinStr.getBytes();
            TestLog.debug(TEST_NAME + " Config CURRENT_PIN: [loaded]");
            
            // Read new PIN as string (mandatory)
            String newPinStr = droidConfig.getString(CONFIG_SECTION, "NEW_PIN");
            if (newPinStr == null || newPinStr.length() != 4) {
                TestLog.debug(TEST_NAME + " ERROR: NEW_PIN must be exactly 4 digits");
                return false;
            }
            
            // Convert string directly to byte array
            testConfig.newPin = newPinStr.getBytes();
            TestLog.debug(TEST_NAME + " Config NEW_PIN: [loaded]");
            
            return true;
            
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Required config key missing: " + e.getMessage());
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Exception reading config: " + e.getMessage());
            e.printStackTrace();
            return false;
        } finally {
            if (droidConfig != null) {
                try {
                    int status = droidConfig.closeFile();
                    TestLog.debug(TEST_NAME + " closeFile status: " + status);
                } catch (Exception e) {
                    TestLog.debug(TEST_NAME + " WARNING: Error closing config file: " + 
                        (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
                }
                
            }
        }
    }
    
    /**
     * Main test execution method
     */
    public void execute() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " EXECUTE: Starting PIN Change Test");
        TestLog.debug(TEST_NAME + " ========================================");
        
        try {
            // Step 1: Verify current PIN
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            TestLog.debug(TEST_NAME + " STEP 1: Verify Current PIN");
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            step1Passed = verifyPin(testConfig.currentPin, "current PIN", true);
            
            if (!step1Passed) {
                TestLog.debug(TEST_NAME + " FAIL: Step 1 - Current PIN verification failed");
                setResult(FAIL);
                return;
            }
            TestLog.debug(TEST_NAME + " PASS: Step 1 - Current PIN verified successfully");
            
            // Step 2: Change PIN to new value
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            TestLog.debug(TEST_NAME + " STEP 2: Change PIN to New Value");
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            step2Passed = changePin(testConfig.newPin, "new value");
            
            if (!step2Passed) {
                TestLog.debug(TEST_NAME + " FAIL: Step 2 - PIN change operation failed");
                setResult(FAIL);
                return;
            }
            TestLog.debug(TEST_NAME + " PASS: Step 2 - PIN changed successfully");
            
            // Step 3: Verify new PIN works
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            TestLog.debug(TEST_NAME + " STEP 3: Verify New PIN");
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            step3Passed = verifyPin(testConfig.newPin, "new PIN", true);
            
            if (!step3Passed) {
                TestLog.debug(TEST_NAME + " FAIL: Step 3 - New PIN verification failed");
                setResult(FAIL);
                return;
            }
            TestLog.debug(TEST_NAME + " PASS: Step 3 - New PIN verified successfully");
            
            // Step 4: Verify old PIN fails
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            TestLog.debug(TEST_NAME + " STEP 4: Verify Old PIN Fails");
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            step4Passed = verifyOldPinFails();
            
            if (!step4Passed) {
                TestLog.debug(TEST_NAME + " FAIL: Step 4 - Old PIN should have failed but didn't");
                setResult(FAIL);
                return;
            }
            TestLog.debug(TEST_NAME + " PASS: Step 4 - Old PIN correctly rejected");
            
            // Step 5: Revert PIN to original value
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            TestLog.debug(TEST_NAME + " STEP 5: Revert PIN to Original Value");
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            step5Passed = changePin(testConfig.currentPin, "original value");
            
            if (!step5Passed) {
                TestLog.debug(TEST_NAME + " FAIL: Step 5 - PIN revert operation failed");
                setResult(FAIL);
                return;
            }
            
            // Verify the revert worked
            TestLog.debug(TEST_NAME + " Verifying reverted PIN...");
            boolean revertVerified = verifyPin(testConfig.currentPin, "reverted PIN", true);
            
            if (!revertVerified) {
                TestLog.debug(TEST_NAME + " FAIL: Step 5 - PIN revert verification failed");
                step5Passed = false;
                setResult(FAIL);
                return;
            }
            TestLog.debug(TEST_NAME + " PASS: Step 5 - PIN reverted successfully");
            
            // All steps passed
            TestLog.debug(TEST_NAME + " ========================================");
            TestLog.debug(TEST_NAME + " TEST: PASSED - All 5 steps completed");
            TestLog.debug(TEST_NAME + " ========================================");
            setResult(PASS);
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Exception in execute: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        } finally {
            // Ensure PIN is reverted if we changed it but didn't complete the test
            if (step2Passed && !step5Passed) {
                TestLog.debug(TEST_NAME + " CLEANUP: Attempting to revert PIN after failure");
                try {
                    pinManager.change(testConfig.currentPin, testConfig.pinType);
                    TestLog.debug(TEST_NAME + " CLEANUP: PIN reverted to original value");
                } catch (Exception e) {
                    TestLog.debug(TEST_NAME + " CLEANUP: Failed to revert PIN: " + e.getMessage());
                    e.printStackTrace();
                    setResult(FAIL);
                }
            }
        }
    }
    
    /**
     * Verify PIN with specified value
     * @param pin The PIN bytes to verify
     * @param description Description for logging (e.g., "current PIN", "new PIN")
     * @param enableLock Whether to enable PIN lock on failure
     * @return true if verification succeeds, false otherwise
     */
    private boolean verifyPin(byte[] pin, String description, boolean enableLock) {
        try {
            TestLog.debug(TEST_NAME + " Verifying " + description + "...");
            boolean result = pinManager.verify(pin, testConfig.pinType, enableLock);
            
            if (result) {
                TestLog.debug(TEST_NAME + "     Result: " + description + " verified successfully");
                return true;
            } else {
                TestLog.debug(TEST_NAME + "     Result: " + description + " verification failed");
                return false;
            }
            
        } catch (PinException e) {
            TestLog.debug(TEST_NAME + " ERROR: PinException - " + e.getMessageId());
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " ERROR: Exception - " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }
    
    /**
     * Change PIN to specified value
     * @param newPin The new PIN bytes
     * @param description Description for logging (e.g., "new value", "original value")
     * @return true if change succeeds, false otherwise
     */
    private boolean changePin(byte[] newPin, String description) {
        try {
            TestLog.debug(TEST_NAME + " Changing PIN to " + description + "...");
            pinManager.change(newPin, testConfig.pinType);
            TestLog.debug(TEST_NAME + "     Result: PIN change command executed");
            return true;
            
        } catch (PinException e) {
            TestLog.debug(TEST_NAME + " ERROR: PinException - " + e.getMessageId());
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " ERROR: Exception - " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }
    
    /**
     * Step 4: Verify old PIN fails (should return false)
     */
    private boolean verifyOldPinFails() {
        try {
            TestLog.debug(TEST_NAME + " Attempting verification with old PIN (should fail)...");
            boolean result = pinManager.verify(testConfig.currentPin, testConfig.pinType, false);
            
            if (!result) {
                TestLog.debug(TEST_NAME + "     Result: Old PIN correctly rejected");
                return true; // Test passes because old PIN failed as expected
            } else {
                TestLog.debug(TEST_NAME + "     Result: ERROR - Old PIN still works!");
                return false; // Test fails because old PIN should not work
            }
            
        } catch (PinException e) {
            TestLog.debug(TEST_NAME + " ERROR: PinException - " + e.getMessageId());
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " ERROR: Exception - " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }
    
    /**
     * Cleanup method
     */
    public void unInit() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " CLEANUP");
        TestLog.debug(TEST_NAME + " ========================================");
        
        TestLog.debug(TEST_NAME + " Test Summary:");
        TestLog.debug(TEST_NAME + "     Step 1 (Verify Current PIN): " + (step1Passed ? "PASS" : "FAIL"));
        TestLog.debug(TEST_NAME + "     Step 2 (Change to New PIN): " + (step2Passed ? "PASS" : "FAIL"));
        TestLog.debug(TEST_NAME + "     Step 3 (Verify New PIN): " + (step3Passed ? "PASS" : "FAIL"));
        TestLog.debug(TEST_NAME + "     Step 4 (Old PIN Fails): " + (step4Passed ? "PASS" : "FAIL"));
        TestLog.debug(TEST_NAME + "     Step 5 (Revert PIN): " + (step5Passed ? "PASS" : "FAIL"));
        
        pinManager = null;
        testConfig = null;
        
        TestLog.debug(TEST_NAME + " Cleanup completed");
    }
}
