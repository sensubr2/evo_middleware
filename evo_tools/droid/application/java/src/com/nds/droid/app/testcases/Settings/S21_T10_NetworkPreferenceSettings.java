/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Network Preference Settings
 *  File Name           :  S21_T10_NetworkPreferenceSettings.java
 *  Description         :  L3 Test for Network Preference Settings using ReturnPathConfiguration APIs
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.ReturnPathConfiguration;
import com.nds.core.ip.IPManager;

public class S21_T10_NetworkPreferenceSettings extends TestCase {

    private static final String TEST_NAME = "S21_T10_NetworkPreferenceSettings";
    private ReturnPathConfiguration returnPathConfig = null;
    private boolean testPassed = true;
    
    // Original network device type to restore at cleanup
    private byte originalDeviceType = -1;
    
    // Test configuration values
    private byte testDeviceTypeEthernet = IPManager.NW_DEV_TYPE_ETHERNET;
    private byte testDeviceTypeWifi = IPManager.NW_DEV_TYPE_WIFI;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " init start");
        
        try {
            // Get SystemManager instance
            SystemManager systemManager = SystemManager.getInstance();
            if (systemManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: SystemManager.getInstance() returned null");
                TestLog.debug(TEST_NAME + " SystemManager may not be initialized. Check platform initialization.");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(TEST_NAME + " SystemManager retrieved successfully");
            
            // Get ReturnPathConfiguration instance with enhanced error handling
            try {
                TestLog.debug(TEST_NAME + " Attempting to get ReturnPathConfiguration from SystemManager...");
                returnPathConfig = systemManager.getReturnPathConfiguration();
                if (returnPathConfig == null) {
                    TestLog.debug(TEST_NAME + " CRITICAL: ReturnPathConfiguration is null");
                    TestLog.debug(TEST_NAME + " ReturnPathConfiguration may not be supported on this platform");
                    setResult(FAIL);
                    return false;
                }
                TestLog.debug(TEST_NAME + " ReturnPathConfiguration retrieved successfully");
            } catch (UnsupportedOperationException e) {
                TestLog.debug(TEST_NAME + " CRITICAL: UnsupportedOperationException getting ReturnPathConfiguration");
                TestLog.debug(TEST_NAME + " Error: " + (e.getMessage() != null ? e.getMessage() : "Method not supported"));
                TestLog.debug(TEST_NAME + " ReturnPathConfiguration API is not supported on this platform");
                e.printStackTrace();
                setResult(FAIL);
                return false;
            }  catch (RuntimeException e) {
                TestLog.debug(TEST_NAME + " CRITICAL: RuntimeException getting ReturnPathConfiguration");
                TestLog.debug(TEST_NAME + " Error code/message: " + (e.getMessage() != null ? e.getMessage() : "No message"));
                TestLog.debug(TEST_NAME + " Exception type: " + e.getClass().getName());
                TestLog.debug(TEST_NAME + " ReturnPathConfiguration may not be available on this platform/build");
                TestLog.debug(TEST_NAME + " This could indicate the feature is not enabled or not configured");
                TestLog.debug(TEST_NAME + " Printing Exception e :" + e);
                e.printStackTrace();
                setResult(FAIL);
                return false;
            } catch (Exception e) {
                TestLog.debug(TEST_NAME + " CRITICAL: Exception getting ReturnPathConfiguration");
                TestLog.debug(TEST_NAME + " Error code/message: " + (e.getMessage() != null ? e.getMessage() : "No message"));
                TestLog.debug(TEST_NAME + " Exception type: " + e.getClass().getName());
                TestLog.debug(TEST_NAME + " ReturnPathConfiguration may not be available on this platform");
                e.printStackTrace();
                setResult(FAIL);
                return false;
            }
            
        } catch (NullPointerException e) {
            TestLog.debug(TEST_NAME + " [init] NullPointerException: " + 
                (e.getMessage() != null ? e.getMessage() : "Null object reference"));
            TestLog.debug(TEST_NAME + " Check if SystemManager and ReturnPathConfiguration are properly initialized");
            e.printStackTrace();
            setResult(FAIL);
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL Exception in init: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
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
            // Step 1: Get and store original network device type
            if (!testGetDeviceType()) {
                testPassed = false;
            }
            
            // Step 2: Test setting and validating network device type (switch to alternate type)
            else if (!testSetDeviceType()) {
                testPassed = false;
            }
            
            // Step 3: Restore original network device type (cleanup)
            else if (!restoreOriginalDeviceType()) {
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
            TestLog.debug(TEST_NAME + " CRITICAL Exception in execute: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            setResult(FAIL);
        }
        
        TestLog.debug(TEST_NAME + " execute ends");
    }

    /**
     * Test getDeviceType() API - Get original network device type and store for restoration
     */
    private boolean testGetDeviceType() {
        TestLog.debug(TEST_NAME + " ========== Testing getDeviceType() API ==========");
        
        try {
            originalDeviceType = returnPathConfig.getDeviceType();
            String deviceTypeName = getDeviceTypeName(originalDeviceType);
            
            TestLog.debug(TEST_NAME + " Current Network Device Type: " + originalDeviceType + 
                         " (" + deviceTypeName + ")");
            
            // Validate the returned device type is a valid known type
            if (!isValidDeviceType(originalDeviceType)) {
                TestLog.debug(TEST_NAME + " FAILED: getDeviceType() returned invalid/unknown device type: " + 
                             originalDeviceType + " (" + deviceTypeName + ")");
                TestLog.debug(TEST_NAME + " Device type is not set or not a recognized type");
                TestLog.debug(TEST_NAME + " Valid device types are: ETHERNET, WIFI, MOCA, BRIDGE");
                TestLog.debug(TEST_NAME + " Terminating test - cannot proceed with invalid device type");
                return false;
            }
            
            TestLog.debug(TEST_NAME + " getDeviceType() API test PASSED - Valid device type retrieved");
            return true;
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getDeviceType(): " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Check if the device type is a valid known type
     */
    private boolean isValidDeviceType(byte deviceType) {
        return (deviceType == IPManager.NW_DEV_TYPE_ETHERNET ||
                deviceType == IPManager.NW_DEV_TYPE_WIFI ||
                deviceType == IPManager.NW_DEV_TYPE_MOCA ||
                deviceType == IPManager.NW_DEV_TYPE_BRIDGE);
    }

    /**
     * Test setDeviceType() API - Switch to alternate device type and validate
     */
    private boolean testSetDeviceType() {
        TestLog.debug(TEST_NAME + " ========== Testing setDeviceType() API ==========");
        
        boolean testPassed = true;
        
        try {
            // Determine target device type (toggle from current)
            byte targetDeviceType;
            String currentTypeName = getDeviceTypeName(originalDeviceType);
            
            if (originalDeviceType == testDeviceTypeEthernet) {
                targetDeviceType = testDeviceTypeWifi;
                TestLog.debug(TEST_NAME + " Current device type is Ethernet, switching to WiFi");
            } else if (originalDeviceType == testDeviceTypeWifi) {
                targetDeviceType = testDeviceTypeEthernet;
                TestLog.debug(TEST_NAME + " Current device type is WiFi, switching to Ethernet");
            } else {
                // If neither Ethernet nor WiFi, try setting to Ethernet first
                targetDeviceType = testDeviceTypeEthernet;
                TestLog.debug(TEST_NAME + " Current device type is " + currentTypeName + 
                             ", setting to Ethernet");
            }
            
            String targetTypeName = getDeviceTypeName(targetDeviceType);
            
            // Set to target device type and verify
            TestLog.debug(TEST_NAME + " Setting device type to: " + targetDeviceType + 
                         " (" + targetTypeName + ")");
            
            returnPathConfig.setDeviceType(targetDeviceType);
            TestLog.debug(TEST_NAME + " setDeviceType() called successfully");
            
            // Validate by reading back the device type
            byte readDeviceType = returnPathConfig.getDeviceType();
            String readTypeName = getDeviceTypeName(readDeviceType);
            TestLog.debug(TEST_NAME + " Retrieved device type: " + readDeviceType + 
                         " (" + readTypeName + ")");
            
            // Verify the device type matches
            if (readDeviceType == targetDeviceType) {
                TestLog.debug(TEST_NAME + " setDeviceType() PASSED: Device type set and verified successfully");
            } else {
                TestLog.debug(TEST_NAME + " setDeviceType() FAILED: Device type mismatch - Expected: " + 
                             targetDeviceType + " (" + targetTypeName + "), Got: " + 
                             readDeviceType + " (" + readTypeName + ")");
                testPassed = false;
            }
            
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " FAILED: IllegalArgumentException in setDeviceType(): " + 
                (e.getMessage() != null ? e.getMessage() : "Invalid argument"));
            TestLog.debug(TEST_NAME + " This may indicate an invalid device type value");
            e.printStackTrace();
            testPassed = false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in setDeviceType(): " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            testPassed = false;
        }
        
        return testPassed;
    }

    /**
     * Restore original network device type (cleanup)
     */
    private boolean restoreOriginalDeviceType() {
        TestLog.debug(TEST_NAME + " ========== Restoring original network device type ==========");
        
        if (originalDeviceType < 0) {
            TestLog.debug(TEST_NAME + " FAILED: No valid original device type to restore");
            TestLog.debug(TEST_NAME + " Original device type was not set properly during testGetDeviceType()");
            return false;
        }
        
        try {
            String originalTypeName = getDeviceTypeName(originalDeviceType);
            
            // Restore the original device type
            TestLog.debug(TEST_NAME + " Restoring device type to: " + originalDeviceType + 
                         " (" + originalTypeName + ")");
            returnPathConfig.setDeviceType(originalDeviceType);
            TestLog.debug(TEST_NAME + " Original device type set successfully");
            
            // Verify restoration
            byte verifyDeviceType = returnPathConfig.getDeviceType();
            String verifyTypeName = getDeviceTypeName(verifyDeviceType);
            TestLog.debug(TEST_NAME + " Restored device type: " + verifyDeviceType + 
                         " (" + verifyTypeName + ")");
            
            // Verify device type matches original
            if (verifyDeviceType == originalDeviceType) {
                TestLog.debug(TEST_NAME + " Original device type restored and verified successfully");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " FAILED: Device type restoration could not be verified - Expected: " + 
                             originalDeviceType + " (" + originalTypeName + "), Got: " + 
                             verifyDeviceType + " (" + verifyTypeName + ")");
                return false;
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception during restoration: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Get human-readable name for device type
     */
    private String getDeviceTypeName(byte deviceType) {
        switch (deviceType) {
            case IPManager.NW_DEV_TYPE_ETHERNET:
                return "ETHERNET";
            case IPManager.NW_DEV_TYPE_WIFI:
                return "WIFI";
            case IPManager.NW_DEV_TYPE_MOCA:
                return "MOCA";
            case IPManager.NW_DEV_TYPE_BRIDGE:
                return "BRIDGE";
            default:
                return "UNKNOWN(" + deviceType + ")";
        }
    }

    public void unInit() {
        TestLog.debug(TEST_NAME + " unInit starts");
        returnPathConfig = null;
        TestLog.debug(TEST_NAME + " unInit ends");
    }
}
