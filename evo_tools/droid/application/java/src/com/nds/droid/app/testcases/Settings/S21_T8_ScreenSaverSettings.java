/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Screen Saver Settings
 *  File Name           :  S21_T8_ScreenSaverSettings.java
 *  Description         :  L3 Test for EPG Buffer Settings using PersistentStoreManager APIs
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.appbase.InvalidParameterException;
import java.io.IOException;

public class S21_T8_ScreenSaverSettings extends TestCase {

    private static final String SUITE_NAME = "S21_T8_ScreenSaverSettings";
    private PersistentStoreManager persistentStoreMgr = null;
    private boolean testPassed = true;
    
    // EPG Buffer configuration parameters - loaded from droid.cfg with defaults
    private int epgBufferStartIndex = 1; 
    private int epgBufferLength = 1;  
    
    // Maximum EPG buffer values to check (will auto-detect actual count from config)
    private static final int MAX_EPG_BUFFER_VALUES = 8;
    
    // Actual count of EPG buffer values found in config (dynamic)
    private int epgBufferValueCount = 0;
    
    // Original buffer to restore at cleanup
    private byte[] originalBuffer = null;
    
    // EPG Buffer timeout values - loaded from droid.cfg (dynamic size)
    private String[] epgBufferValues = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(SUITE_NAME + " init start");
        
        // Read configuration from droid.cfg (auto-detects count and reads buffer params)
        readDroidCfgParam();
        
        // Validate values were loaded
        if (epgBufferValueCount == 0) {
            TestLog.debug(SUITE_NAME + " CRITICAL: No EPG buffer values found in config");
            TestLog.debug(SUITE_NAME + " CRITICAL: Please add EPG_BUFFER_VALUE_0, EPG_BUFFER_VALUE_1, etc. to [SETTINGS] section in droid.cfg with quotes");
            setResult(FAIL);
            return false;
        }
        
        TestLog.debug(SUITE_NAME + " Successfully loaded " + epgBufferValueCount + " EPG buffer values from droid.cfg");
        
        // Log configuration parameters
        TestLog.debug(SUITE_NAME + " Configuration:");
        TestLog.debug(SUITE_NAME + "   Buffer StartIndex=" + epgBufferStartIndex + ", Length=" + epgBufferLength);
        TestLog.debug(SUITE_NAME + "   (Used for both GET and SET operations)");
        
        // Get PersistentStoreManager instance
        persistentStoreMgr = PersistentStoreManager.getInstance();
        if (persistentStoreMgr == null) {
            TestLog.debug(SUITE_NAME + " CRITICAL: PersistentStoreManager is null");
            setResult(FAIL);
            return false;
        }
        TestLog.debug(SUITE_NAME + " PersistentStoreManager retrieved successfully");
        
        TestLog.debug(SUITE_NAME + " init ends successfully");
        return true;
    }
    
    private void readDroidCfgParam() {
        TestLog.debug(SUITE_NAME + " Reading config from droid.cfg");
        DroidConfig droidConfig = new DroidConfig();
        
        // Temporary array to hold values during discovery
        String[] tempValues = new String[MAX_EPG_BUFFER_VALUES];
        int validCount = 0;
        
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(SUITE_NAME + " openDroidCfgFile status: " + status);
            
            // Read EPG buffer configuration parameters from SETTINGS section
            try {
                String val = droidConfig.getString("SETTINGS", "EPG_BUFFER_START_INDEX");
                if (val != null && val.trim().length() > 0) {
                    epgBufferStartIndex = Integer.parseInt(val.trim());
                    TestLog.debug(SUITE_NAME + " Read EPG_BUFFER_START_INDEX = " + epgBufferStartIndex);
                }
            } catch (InvalidParameterException e) {
                TestLog.debug(SUITE_NAME + " EPG_BUFFER_START_INDEX not found in config, using default: " + epgBufferStartIndex);
            } catch (NumberFormatException e) {
                TestLog.debug(SUITE_NAME + " Invalid EPG_BUFFER_START_INDEX value, using default: " + epgBufferStartIndex);
            }
            
            try {
                String val = droidConfig.getString("SETTINGS", "EPG_BUFFER_LENGTH");
                if (val != null && val.trim().length() > 0) {
                    epgBufferLength = Integer.parseInt(val.trim());
                    TestLog.debug(SUITE_NAME + " Read EPG_BUFFER_LENGTH = " + epgBufferLength);
                }
            } catch (InvalidParameterException e) {
                TestLog.debug(SUITE_NAME + " EPG_BUFFER_LENGTH not found in config, using default: " + epgBufferLength);
            } catch (NumberFormatException e) {
                TestLog.debug(SUITE_NAME + " Invalid EPG_BUFFER_LENGTH value, using default: " + epgBufferLength);
            }
            
            // Read EPG_BUFFER_VALUE_0 through EPG_BUFFER_VALUE_N from SETTINGS section
            for (int i = 0; i < MAX_EPG_BUFFER_VALUES; i++) {
                String sectionName = "SETTINGS";
                String keyName = "EPG_BUFFER_VALUE_" + i;
                
                try {
                    String val = droidConfig.getString(sectionName, keyName);
                    
                    if (val != null && val.length() > 0) {
                        val = val.trim();
                        
                        if (val.length() == 0) {
                            break; // Empty value - stop searching
                        }
                        
                        // Validate that the value looks like a timeout value
                        String valLower = val.toLowerCase();
                        if (valLower.indexOf("min") < 0 && valLower.indexOf("disabled") < 0) {
                            TestLog.debug(SUITE_NAME + " Invalid timeout value for " + keyName + ": [" + val + "] - stopping search");
                            break;
                        }
                        
                        tempValues[validCount] = val;
                        validCount++;
                        TestLog.debug(SUITE_NAME + " Successfully read " + keyName + " = [" + val + "]");
                    } else {
                        // Null or empty - no more values
                        break;
                    }
                } catch (InvalidParameterException e) {
                    // Key not found - no more values
                    break;
                }
            }
            
            status = droidConfig.closeFile();
            TestLog.debug(SUITE_NAME + " closeFile status: " + status);
        } catch (IllegalArgumentException e) {
            TestLog.debug(SUITE_NAME + " IllegalArgumentException while reading config: " + e.getMessage());
            e.printStackTrace();
        } catch (IOException e) {
            TestLog.debug(SUITE_NAME + " IOException while reading config: " + e.getMessage());
            e.printStackTrace();
        }
        
        // Set the actual count and create right-sized array
        epgBufferValueCount = validCount;
        if (validCount > 0) {
            epgBufferValues = new String[validCount];
            for (int i = 0; i < validCount; i++) {
                epgBufferValues[i] = tempValues[i];
            }
        }
        
        TestLog.debug(SUITE_NAME + " Auto-detected " + epgBufferValueCount + " EPG buffer values in config");
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " execute starts");
        
        try {
            // Step 1: Get and store original EPG buffer values
            if (!testGetEPGBuffer()) {
                testPassed = false;
            }
            
            // Step 2: Test setting and validating each EPG buffer value in loop
            else if (!testSetAndValidateEPGBufferValues()) {
                testPassed = false;
            }
            
            // Step 3: Restore original buffer (cleanup)
            else if (!restoreOriginalBuffer()) {
                testPassed = false;
            }
            
            if (testPassed) {
                TestLog.debug(SUITE_NAME + " ALL TESTS PASSED");
                setResult(PASS);
            } else {
                TestLog.debug(SUITE_NAME + " SOME TESTS FAILED - Check logs");
                setResult(FAIL);
            }
            
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " CRITICAL Exception in execute: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
        
        TestLog.debug(SUITE_NAME + " execute ends");
    }

    /**
     * Test getEPGBuffer() API - Get original buffer values and store for restoration
     */
    private boolean testGetEPGBuffer() {
        TestLog.debug(SUITE_NAME + " ========== Testing getEPGBuffer() API ==========");
        
        try {
            originalBuffer = persistentStoreMgr.getEPGBuffer(epgBufferStartIndex, epgBufferLength);
            
            if (originalBuffer == null) {
                TestLog.debug(SUITE_NAME + " FAILED: getEPGBuffer() returned null");
                return false;
            }
            
            TestLog.debug(SUITE_NAME + " Original EPG Buffer retrieved successfully");
            TestLog.debug(SUITE_NAME + "   Start Index: " + epgBufferStartIndex);
            TestLog.debug(SUITE_NAME + "   Length: " + epgBufferLength);
            TestLog.debug(SUITE_NAME + "   Buffer Size: " + originalBuffer.length);
            TestLog.debug(SUITE_NAME + "   Buffer Contents: [" + formatBufferAsHex(originalBuffer) + "]");
            
            TestLog.debug(SUITE_NAME + " getEPGBuffer() API test PASSED");
            return true;
            
        } catch (PersistentStoreException e) {
            TestLog.debug(SUITE_NAME + " FAILED: PersistentStoreException in getEPGBuffer(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " FAILED: InvalidParameterException in getEPGBuffer(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getEPGBuffer(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Test setEPGBuffer() and getEPGBuffer() APIs in loop for all timeout values
     */
    private boolean testSetAndValidateEPGBufferValues() {
        TestLog.debug(SUITE_NAME + " ========== Testing setEPGBuffer() and validation in loop ==========");
        TestLog.debug(SUITE_NAME + " Testing " + epgBufferValueCount + " EPG buffer timeout values");
        
        boolean allTestsPassed = true;
        
        // Loop through all EPG buffer timeout values (dynamic count)
        for (int i = 0; i < epgBufferValueCount; i++) {
            String valueName = (epgBufferValues[i] != null) ? epgBufferValues[i] : "NULL";
            TestLog.debug(SUITE_NAME + " ---------- Testing Index [0x" + Integer.toHexString(i).toUpperCase() + 
                         "] = [" + valueName + "] ----------");
            
            try {
                // Prepare buffer with the test value - use index as the byte value
                byte[] testBuffer = new byte[epgBufferLength];
                testBuffer[0] = (byte)i;
                
                TestLog.debug(SUITE_NAME + "   Setting buffer: [" + formatBufferAsHex(testBuffer) + "]");
                
                // Set the EPG buffer
                persistentStoreMgr.setEPGBuffer(testBuffer, epgBufferStartIndex, epgBufferLength);
                TestLog.debug(SUITE_NAME + "   setEPGBuffer() called successfully");
                
                // Validate by reading back the buffer
                byte[] readBuffer = persistentStoreMgr.getEPGBuffer(epgBufferStartIndex, epgBufferLength);
                
                if (readBuffer == null) {
                    TestLog.debug(SUITE_NAME + "   FAILED: getEPGBuffer() returned null after set");
                    allTestsPassed = false;
                    continue;
                }
                
                TestLog.debug(SUITE_NAME + "   Retrieved buffer: [" + formatBufferAsHex(readBuffer) + "]");
                
                // Verify the buffer matches using common verification method
                if (verifyBufferMatch(testBuffer, readBuffer)) {
                    TestLog.debug(SUITE_NAME + "   PASSED: Index [0x" + Integer.toHexString(i).toUpperCase() + 
                                 "] = [" + valueName + "] - Buffer verified successfully");
                } else {
                    TestLog.debug(SUITE_NAME + "   FAILED: Index [0x" + Integer.toHexString(i).toUpperCase() + 
                                 "] = [" + valueName + "] - Buffer verification failed");
                    allTestsPassed = false;
                }
                
            } catch (PersistentStoreException e) {
                TestLog.debug(SUITE_NAME + "   FAILED: PersistentStoreException for Index [0x" + 
                             Integer.toHexString(i).toUpperCase() + "]: " + e.getMessage());
                e.printStackTrace();
                allTestsPassed = false;
            } catch (InvalidParameterException e) {
                TestLog.debug(SUITE_NAME + "   FAILED: InvalidParameterException for Index [0x" + 
                             Integer.toHexString(i).toUpperCase() + "]: " + e.getMessage());
                e.printStackTrace();
                allTestsPassed = false;
            } catch (Exception e) {
                TestLog.debug(SUITE_NAME + "   FAILED: Exception for Index [0x" + 
                             Integer.toHexString(i).toUpperCase() + "]: " + e.getMessage());
                e.printStackTrace();
                allTestsPassed = false;
            }
        }
        
        if (allTestsPassed) {
            TestLog.debug(SUITE_NAME + " All " + epgBufferValueCount + " EPG buffer values tested and validated successfully");
        } else {
            TestLog.debug(SUITE_NAME + " Some EPG buffer tests failed - Check logs above");
        }
        
        return allTestsPassed;
    }

    /**
     * Restore original EPG buffer values (cleanup)
     */
    private boolean restoreOriginalBuffer() {
        TestLog.debug(SUITE_NAME + " ========== Restoring original EPG buffer ==========");
        
        if (originalBuffer == null) {
            TestLog.debug(SUITE_NAME + " WARNING: No original buffer to restore");
            return true;
        }
        
        try {
            // Restore the original buffer
            persistentStoreMgr.setEPGBuffer(originalBuffer, epgBufferStartIndex, originalBuffer.length);
            TestLog.debug(SUITE_NAME + " Original buffer set successfully");
            
            // Verify restoration
            byte[] verifyBuffer = persistentStoreMgr.getEPGBuffer(epgBufferStartIndex, epgBufferLength);
            
            if (verifyBuffer == null) {
                TestLog.debug(SUITE_NAME + " WARNING: Could not verify buffer restoration - getEPGBuffer() returned null");
                return false;
            }
            
            TestLog.debug(SUITE_NAME + " Restored buffer: [" + formatBufferAsHex(verifyBuffer) + "]");
            
            // Verify buffer matches original using common verification method
            if (verifyBufferMatch(originalBuffer, verifyBuffer)) {
                TestLog.debug(SUITE_NAME + " Original EPG buffer restored and verified successfully");
                return true;
            } else {
                TestLog.debug(SUITE_NAME + " WARNING: Buffer restoration could not be verified");
                return false;
            }
            
        } catch (PersistentStoreException e) {
            TestLog.debug(SUITE_NAME + " FAILED: PersistentStoreException during restoration: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (InvalidParameterException e) {
            TestLog.debug(SUITE_NAME + " FAILED: InvalidParameterException during restoration: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception during restoration: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Verify if two byte buffers match
     * @param expected Expected buffer
     * @param actual Actual buffer to compare
     * @return true if buffers match, false otherwise
     */
    private boolean verifyBufferMatch(byte[] expected, byte[] actual) {
        if (expected == null || actual == null) {
            TestLog.debug(SUITE_NAME + "   WARNING: Null buffer in comparison");
            return false;
        }
        
        if (actual.length != expected.length) {
            TestLog.debug(SUITE_NAME + "   WARNING: Buffer length mismatch - Expected: " + 
                         expected.length + ", Got: " + actual.length);
            return false;
        }
        
        for (int i = 0; i < expected.length; i++) {
            if (actual[i] != expected[i]) {
                TestLog.debug(SUITE_NAME + "   WARNING: Buffer mismatch at index " + i + 
                             " - Expected: 0x" + toHexString(expected[i]) + 
                             ", Got: 0x" + toHexString(actual[i]));
                return false;
            }
        }
        
        return true;
    }

    /**
     * Format byte array as comma-separated hex string
     * @param buffer Byte array to format
     * @return Formatted hex string (e.g., "0x01, 0x02, 0x03")
     */
    private String formatBufferAsHex(byte[] buffer) {
        if (buffer == null || buffer.length == 0) {
            return "";
        }
        
        StringBuffer hexBuffer = new StringBuffer();
        for (int i = 0; i < buffer.length; i++) {
            if (i > 0) {
                hexBuffer.append(", ");
            }
            hexBuffer.append("0x").append(toHexString(buffer[i]));
        }
        return hexBuffer.toString();
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit starts");
        persistentStoreMgr = null;
        originalBuffer = null;
        epgBufferValues = null;
        TestLog.debug(SUITE_NAME + " unInit ends");
    }
    
    /**
     * Convert byte to 2-digit hex string (Java 1.4 compatible)
     */
    private String toHexString(byte b) {
        String hex = Integer.toHexString(b & 0xFF).toUpperCase();
        return (hex.length() == 1) ? "0" + hex : hex;
    }
}
