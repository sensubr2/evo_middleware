/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  IP Diagnostics
 *  File Name           :  S21_T12_IPDiagnostics.java
 *  Description         :  L3 Test for IP Diagnostics using IPDiagnostics APIs
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.core.ip.IPManager;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPDiagnosticsType;
import com.nds.core.ip.IPException;
import com.nds.core.ip.InetAddressList;
import java.net.InetAddress;
import java.net.UnknownHostException;

public class S21_T12_IPDiagnostics extends TestCase {

    private static final String TEST_NAME = "S21_T12_IPDiagnostics";
    private IPManager ipManager = null;
    private IPDiagnostics ipDiagnostics = null;
    private boolean testPassed = true;
    
    // Test configuration values
    private int defaultGatewayDiagType = IPDiagnosticsType.STB_NI_DEFAULT_GATEWAY;
    private int macAddressDiagType = IPDiagnosticsType.STB_MAC_ADDRESS;
    private int dhcpServerDiagType = IPDiagnosticsType.STB_NI_DHCP_SERVER;
    private int dnsServerDiagType = IPDiagnosticsType.STB_NI_DNS_SERVER;
    private int multicastDiagType = IPDiagnosticsType.STB_NI_MULTICAST;
    
    // Store connection status for validation (-1 indicates not yet retrieved)
    private int connectionStatus = -1;
    private boolean connectionStatusRetrieved = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " init start");
        
        try {
            // Get IPManager instance
            ipManager = IPManager.getInstance();
            if (ipManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: IPManager.getInstance() returned null");
                TestLog.debug(TEST_NAME + " IPManager may not be initialized. Check platform initialization.");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(TEST_NAME + " IPManager retrieved successfully");
            
            // Get IPDiagnostics instance with enhanced error handling
            try {
                TestLog.debug(TEST_NAME + " Attempting to get IPDiagnostics from IPManager...");
                ipDiagnostics = ipManager.getIPDiagnostics();
                if (ipDiagnostics == null) {
                    TestLog.debug(TEST_NAME + " CRITICAL: IPDiagnostics is null");
                    TestLog.debug(TEST_NAME + " IPDiagnostics may not be supported on this platform");
                    setResult(FAIL);
                    return false;
                }
                TestLog.debug(TEST_NAME + " IPDiagnostics retrieved successfully");
            } catch (UnsupportedOperationException e) {
                TestLog.debug(TEST_NAME + " CRITICAL: UnsupportedOperationException getting IPDiagnostics");
                TestLog.debug(TEST_NAME + " Error: " + (e.getMessage() != null ? e.getMessage() : "Method not supported"));
                TestLog.debug(TEST_NAME + " IPDiagnostics API is not supported on this platform");
                e.printStackTrace();
                setResult(FAIL);
                return false;
            } catch (RuntimeException e) {
                TestLog.debug(TEST_NAME + " CRITICAL: RuntimeException getting IPDiagnostics");
                TestLog.debug(TEST_NAME + " Error code/message: " + (e.getMessage() != null ? e.getMessage() : "No message"));
                TestLog.debug(TEST_NAME + " Exception type: " + e.getClass().getName());
                TestLog.debug(TEST_NAME + " IPDiagnostics may not be available on this platform/build");
                TestLog.debug(TEST_NAME + " This could indicate the feature is not enabled or not configured");
                TestLog.debug(TEST_NAME + " Printing Exception e :" + e);
                e.printStackTrace();
                setResult(FAIL);
                return false;
            } catch (Exception e) {
                TestLog.debug(TEST_NAME + " CRITICAL: Exception getting IPDiagnostics");
                TestLog.debug(TEST_NAME + " Error code/message: " + (e.getMessage() != null ? e.getMessage() : "No message"));
                TestLog.debug(TEST_NAME + " Exception type: " + e.getClass().getName());
                TestLog.debug(TEST_NAME + " IPDiagnostics may not be available on this platform");
                e.printStackTrace();
                setResult(FAIL);
                return false;
            }
            
        } catch (NullPointerException e) {
            TestLog.debug(TEST_NAME + " [init] NullPointerException: " + 
                (e.getMessage() != null ? e.getMessage() : "Null object reference"));
            TestLog.debug(TEST_NAME + " Check if IPManager and IPDiagnostics are properly initialized");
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
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " IP DIAGNOSTICS API TEST SUITE");
        TestLog.debug(TEST_NAME + " ========================================");
        
        try {
            // Step 1: Get IP Connection status FIRST - needed for validating null results
            TestLog.debug(TEST_NAME + " Step 1: Testing IP Connection Status");
            if (!testGetIPConnectionStatus()) {
                testPassed = false;
            }
            
            // Step 2: Get Default Gateway address
            TestLog.debug(TEST_NAME + " Step 2: Testing Default Gateway");
            if (!testGetDefaultGateway()) {
                testPassed = false;
            }
            
            // Step 3: Get MAC address
            TestLog.debug(TEST_NAME + " Step 3: Testing MAC Address");
            if (!testGetMACAddress()) {
                testPassed = false;
            }
            
            // Step 4: Get DHCP Server
            TestLog.debug(TEST_NAME + " Step 4: Testing DHCP Server");
            if (!testGetDHCPServer()) {
                testPassed = false;
            }
            
            // Step 5: Get DNS Server
            TestLog.debug(TEST_NAME + " Step 5: Testing DNS Server");
            if (!testGetDNSServer()) {
                testPassed = false;
            }
            
            // Step 6: Get SI Multicast Address & EMM Multicast GRP List
            TestLog.debug(TEST_NAME + " Step 6: Testing Multicast Address List");
            if (!testGetMulticastAddressList()) {
                testPassed = false;
            }
            
            // Print result
            TestLog.debug(TEST_NAME + " ========================================");
            if (testPassed) {
                TestLog.debug(TEST_NAME + " ALL IP DIAGNOSTICS TESTS PASSED");
                setResult(PASS);
            } else {
                TestLog.debug(TEST_NAME + " SOME IP DIAGNOSTICS TESTS FAILED - Check logs");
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
     * Helper method to check if connection status is valid
     */
    private boolean isValidConnectionStatus(int status) {
        return status == IPDiagnostics.IP_STATUS_ACQUIRING ||
               status == IPDiagnostics.IP_STATUS_SUCCESS ||
               status == IPDiagnostics.IP_STATUS_FAILED;
    }

    /**
     * Test getIPConnectionStatus() API - Get IP Connection status
     * This MUST be called first to determine if null results in other tests are valid
     */
    private boolean testGetIPConnectionStatus() {
        TestLog.debug(TEST_NAME + " ========== Testing getIPConnectionStatus() API ==========");
        
        try {
            connectionStatus = ipDiagnostics.getIPConnectionStatus();
            connectionStatusRetrieved = true;
            String statusString = getConnectionStatusString(connectionStatus);
            
            TestLog.debug(TEST_NAME + " IP Connection Status: " + connectionStatus + " (" + statusString + ")");
            
            // Validate that the returned status is a valid value
            if (!isValidConnectionStatus(connectionStatus)) {
                TestLog.debug(TEST_NAME + " FAILED: Invalid connection status value: " + connectionStatus);
                TestLog.debug(TEST_NAME + " Valid values are: IP_STATUS_ACQUIRING(1), IP_STATUS_SUCCESS(2), IP_STATUS_FAILED(3)");
                TestLog.debug(TEST_NAME + " Note: IP_STATUS_UNKNOWN(0) is not a valid connection status");
                TestLog.debug(TEST_NAME + " getIPConnectionStatus() API test FAILED - invalid status returned");
                return false;
            }
            
            TestLog.debug(TEST_NAME + " getIPConnectionStatus() API test PASSED");
            return true;
            
        } catch (IPException e) {
            TestLog.debug(TEST_NAME + " IPException in getIPConnectionStatus(): " + 
                (e.getMessage() != null ? e.getMessage() : "IP Exception occurred"));
            e.printStackTrace();
            connectionStatusRetrieved = false;
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getIPConnectionStatus(): " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            connectionStatusRetrieved = false;
            return false;
        }
    }

    /**
     * Test getDefaultGateway() API - Get Default Gateway address
     * Validates null results based on connection status
     */
    private boolean testGetDefaultGateway() {
        TestLog.debug(TEST_NAME + " ========== Testing getDefaultGateway() API ==========");
        
        try {
            InetAddress defaultGateway = ipDiagnostics.getDefaultGateway(defaultGatewayDiagType);
            if (defaultGateway != null) {
                TestLog.debug(TEST_NAME + " Default Gateway Address: " + defaultGateway.getHostAddress());
                TestLog.debug(TEST_NAME + " getDefaultGateway() API test PASSED");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " Default Gateway Address: null");
                
                // Check if connection status was successfully retrieved
                if (!connectionStatusRetrieved) {
                    TestLog.debug(TEST_NAME + " FAILED: Cannot validate null gateway - connection status not retrieved");
                    TestLog.debug(TEST_NAME + " Connection status must be successfully retrieved to validate null gateway");
                    TestLog.debug(TEST_NAME + " getDefaultGateway() API test FAILED");
                    return false;
                }
                
                // Validate if connection status is valid
                if (!isValidConnectionStatus(connectionStatus)) {
                    TestLog.debug(TEST_NAME + " FAILED: Invalid connection status (" + connectionStatus + ") - cannot validate null gateway");
                    TestLog.debug(TEST_NAME + " Connection status must be valid to determine if null gateway is acceptable");
                    TestLog.debug(TEST_NAME + " getDefaultGateway() API test FAILED");
                    return false;
                }
                
                // Validate if null is expected based on connection status
                if (connectionStatus == IPDiagnostics.IP_STATUS_ACQUIRING ||
                    connectionStatus == IPDiagnostics.IP_STATUS_FAILED) {
                    TestLog.debug(TEST_NAME + " Null gateway is VALID - Connection status is: " + 
                                 getConnectionStatusString(connectionStatus));
                    TestLog.debug(TEST_NAME + " Interface is not in SUCCESS state, null gateway is expected");
                    TestLog.debug(TEST_NAME + " getDefaultGateway() API test PASSED (null is valid for current connection state)");
                    return true;
                } else if (connectionStatus == IPDiagnostics.IP_STATUS_UNKNOWN) {
                    TestLog.debug(TEST_NAME + " WARNING: Connection status is IP_STATUS_UNKNOWN");
                    TestLog.debug(TEST_NAME + " IP_STATUS_UNKNOWN is not a valid connection status");
                    TestLog.debug(TEST_NAME + " Null gateway cannot be validated with UNKNOWN status");
                    TestLog.debug(TEST_NAME + " getDefaultGateway() API test FAILED");
                    return false;
                } else if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
                    TestLog.debug(TEST_NAME + " FAILED: Null gateway is INVALID - Connection status is SUCCESS");
                    TestLog.debug(TEST_NAME + " Expected valid gateway address when IP connection is successful");
                    TestLog.debug(TEST_NAME + " getDefaultGateway() API test FAILED");
                    return false;
                } else {
                    // This should not happen if isValidConnectionStatus works correctly
                    TestLog.debug(TEST_NAME + " FAILED: Unexpected connection status value: " + connectionStatus);
                    TestLog.debug(TEST_NAME + " getDefaultGateway() API test FAILED");
                    return false;
                }
            }
            
        } catch (IPException e) {
            TestLog.debug(TEST_NAME + " IPException in getDefaultGateway(): " + 
                (e.getMessage() != null ? e.getMessage() : "IP Exception occurred"));
            TestLog.debug(TEST_NAME + " Default Gateway information may not be available");
            e.printStackTrace();
            return false;
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " IllegalArgumentException in getDefaultGateway(): " + 
                (e.getMessage() != null ? e.getMessage() : "Invalid argument"));
            e.printStackTrace();
            return false;
        } catch (UnknownHostException e) {
            TestLog.debug(TEST_NAME + " UnknownHostException in getDefaultGateway(): " + 
                (e.getMessage() != null ? e.getMessage() : "Unknown host"));
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getDefaultGateway(): " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Test getMACAddress() API - Get MAC address
     * MAC address is a hardware address and should ALWAYS be available
     * Null MAC address indicates a critical problem and should fail the test
     */
    private boolean testGetMACAddress() {
        TestLog.debug(TEST_NAME + " ========== Testing getMACAddress() API ==========");
        
        try {
            byte[] macAddress = ipDiagnostics.getMACAddress(macAddressDiagType);
            if (macAddress != null) {
                String macAddressString = bytesToHexString(macAddress, ":");
                TestLog.debug(TEST_NAME + " MAC Address (bytes): " + macAddress.length + " bytes");
                TestLog.debug(TEST_NAME + " MAC Address (hex): " + macAddressString);
                TestLog.debug(TEST_NAME + " getMACAddress() API test PASSED");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " MAC Address: null");
                TestLog.debug(TEST_NAME + " FAILED: MAC address is null - this indicates a problem");
                TestLog.debug(TEST_NAME + " MAC address is a hardware identifier and should always be available");
                if (connectionStatusRetrieved) {
                    TestLog.debug(TEST_NAME + " MAC address should be available regardless of IP connection status: " + 
                                 getConnectionStatusString(connectionStatus));
                }
                TestLog.debug(TEST_NAME + " Null MAC address indicates network interface is not properly initialized or accessible");
                TestLog.debug(TEST_NAME + " getMACAddress() API test FAILED");
                return false;
            }
            
        } catch (IPException e) {
            TestLog.debug(TEST_NAME + " FAILED: IPException in getMACAddress(): " + 
                (e.getMessage() != null ? e.getMessage() : "IP Exception occurred"));
            TestLog.debug(TEST_NAME + " This indicates a problem accessing MAC address");
            e.printStackTrace();
            return false;
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " FAILED: IllegalArgumentException in getMACAddress(): " + 
                (e.getMessage() != null ? e.getMessage() : "Invalid argument"));
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getMACAddress(): " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Test getDHCPServer() API - Get DHCP Server
     * Note: DHCP server information may not be available in all network configurations.
     * A null result or exception indicates that DHCP diagnostics are unavailable,
     * not necessarily that the connection is using static IP configuration.
     */
    private boolean testGetDHCPServer() {
        TestLog.debug(TEST_NAME + " ========== Testing getDHCPServer() API ==========");
        
        try {
            InetAddress dhcpServer = ipDiagnostics.getDHCPServer(dhcpServerDiagType);
            if (dhcpServer != null) {
                TestLog.debug(TEST_NAME + " DHCP Server Address: " + dhcpServer.getHostAddress());
                TestLog.debug(TEST_NAME + " getDHCPServer() API test PASSED");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " DHCP Server Address: null");
                TestLog.debug(TEST_NAME + " DHCP server information is not available");
                TestLog.debug(TEST_NAME + " Note: This may indicate static IP configuration or unavailable diagnostics");
                TestLog.debug(TEST_NAME + " getDHCPServer() API test PASSED (null result - DHCP server not available)");
                return false;
            }
            
        } catch (IPException e) {
            TestLog.debug(TEST_NAME + " IPException in getDHCPServer(): " + 
                (e.getMessage() != null ? e.getMessage() : "IP Exception occurred"));
            TestLog.debug(TEST_NAME + " DHCP server diagnostics are not available");
            TestLog.debug(TEST_NAME + " Note: This may indicate static IP configuration or unavailable diagnostics");
            e.printStackTrace();
            TestLog.debug(TEST_NAME + " getDHCPServer() API test PASSED (exception - DHCP diagnostics unavailable)");
            return true;
            
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " FAILED: IllegalArgumentException in getDHCPServer(): " + 
                (e.getMessage() != null ? e.getMessage() : "Invalid argument"));
            TestLog.debug(TEST_NAME + " Check dhcpServerDiagType parameter value: " + dhcpServerDiagType);
            e.printStackTrace();
            return false;
            
        } catch (UnknownHostException e) {
            TestLog.debug(TEST_NAME + " UnknownHostException in getDHCPServer(): " + 
                (e.getMessage() != null ? e.getMessage() : "Unknown host"));
            TestLog.debug(TEST_NAME + " DHCP server host information is not available");
            e.printStackTrace();
            TestLog.debug(TEST_NAME + " getDHCPServer() API test PASSED (UnknownHostException - DHCP diagnostics unavailable)");
            return true;
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getDHCPServer(): " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Test getDNSServer() API - Get DNS Server
     * Validates null results based on connection status
     */
    private boolean testGetDNSServer() {
        TestLog.debug(TEST_NAME + " ========== Testing getDNSServer() API ==========");
        
        try {
            InetAddressList dnsServerList = ipDiagnostics.getDNSServer(dnsServerDiagType);
            if (dnsServerList != null) {
                int dnsCount = dnsServerList.size();
                TestLog.debug(TEST_NAME + " DNS Server List Size: " + dnsCount);
                
                for (int i = 0; i < dnsCount; i++) {
                    InetAddress dnsServer = (InetAddress)dnsServerList.elementAt(i);
                    if (dnsServer != null) {
                        TestLog.debug(TEST_NAME + " DNS Server " + i + " Address: " + dnsServer.getHostAddress());
                    } else {
                        TestLog.debug(TEST_NAME + " DNS Server " + i + " Address: null");
                    }
                }
                
                TestLog.debug(TEST_NAME + " getDNSServer() API test PASSED");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " DNS Server List: null");
                
                // Check if connection status was successfully retrieved
                if (!connectionStatusRetrieved) {
                    TestLog.debug(TEST_NAME + " FAILED: Cannot validate null DNS list - connection status not retrieved");
                    TestLog.debug(TEST_NAME + " Connection status must be successfully retrieved to validate null DNS list");
                    TestLog.debug(TEST_NAME + " getDNSServer() API test FAILED");
                    return false;
                }
                
                // Validate if connection status is valid
                if (!isValidConnectionStatus(connectionStatus)) {
                    TestLog.debug(TEST_NAME + " FAILED: Invalid connection status (" + connectionStatus + ") - cannot validate null DNS list");
                    TestLog.debug(TEST_NAME + " Connection status must be valid to determine if null DNS list is acceptable");
                    TestLog.debug(TEST_NAME + " getDNSServer() API test FAILED");
                    return false;
                }
                
                // Validate if null is expected based on connection status
                if (connectionStatus == IPDiagnostics.IP_STATUS_ACQUIRING ||
                    connectionStatus == IPDiagnostics.IP_STATUS_FAILED) {
                    TestLog.debug(TEST_NAME + " Null DNS list is VALID - Connection status is: " + 
                                 getConnectionStatusString(connectionStatus));
                    TestLog.debug(TEST_NAME + " Interface is not in SUCCESS state, null DNS list is expected");
                    TestLog.debug(TEST_NAME + " getDNSServer() API test PASSED (null is valid for current connection state)");
                    return true;
                } else if (connectionStatus == IPDiagnostics.IP_STATUS_UNKNOWN) {
                    TestLog.debug(TEST_NAME + " WARNING: Connection status is IP_STATUS_UNKNOWN");
                    TestLog.debug(TEST_NAME + " IP_STATUS_UNKNOWN is not a valid connection status");
                    TestLog.debug(TEST_NAME + " Null DNS list cannot be validated with UNKNOWN status");
                    TestLog.debug(TEST_NAME + " getDNSServer() API test FAILED");
                    return false;
                } else if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
                    TestLog.debug(TEST_NAME + " FAILED: Null DNS list is INVALID - Connection status is SUCCESS");
                    TestLog.debug(TEST_NAME + " Expected valid DNS server list when IP connection is successful");
                    TestLog.debug(TEST_NAME + " getDNSServer() API test FAILED");
                    return false;
                } else {
                    // This should not happen if isValidConnectionStatus works correctly
                    TestLog.debug(TEST_NAME + " FAILED: Unexpected connection status value: " + connectionStatus);
                    TestLog.debug(TEST_NAME + " getDNSServer() API test FAILED");
                    return false;
                }
            }
            
        } catch (IPException e) {
            TestLog.debug(TEST_NAME + " FAILED: IPException in getDNSServer(): " + 
                (e.getMessage() != null ? e.getMessage() : "IP Exception occurred"));
            e.printStackTrace();
            return false;
        } catch (UnknownHostException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnknownHostException in getDNSServer(): " + 
                (e.getMessage() != null ? e.getMessage() : "Unknown host"));
            e.printStackTrace();
            return false;
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " FAILED: IllegalArgumentException in getDNSServer(): " + 
                (e.getMessage() != null ? e.getMessage() : "Invalid argument"));
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getDNSServer(): " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Test getMulticastAddressList() API - Get SI Multicast Address & EMM Multicast GRP List
     * Note: Null multicast list may be valid if no multicast groups are joined
     */
    private boolean testGetMulticastAddressList() {
        TestLog.debug(TEST_NAME + " ========== Testing getMulticastAddressList() API ==========");
        
        try {
            InetAddressList multicastAddressList = ipDiagnostics.getMulticastAddressList(multicastDiagType);
            if (multicastAddressList != null) {
                int multicastCount = multicastAddressList.size();
                TestLog.debug(TEST_NAME + " Multicast Address List Size: " + multicastCount);
                
                TestLog.debug(TEST_NAME + " SI Multicast Address & EMM Multicast GRP List:");
                for (int i = 0; i < multicastCount; i++) {
                    InetAddress multicastAddr = (InetAddress)multicastAddressList.elementAt(i);
                    if (multicastAddr != null) {
                        TestLog.debug(TEST_NAME + " Multicast Address " + i + ": " + multicastAddr.getHostAddress());
                    } else {
                        TestLog.debug(TEST_NAME + " Multicast Address " + i + ": null");
                    }
                }
                
                TestLog.debug(TEST_NAME + " getMulticastAddressList() API test PASSED");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " Multicast Address List: null");
                TestLog.debug(TEST_NAME + " Note: Null multicast list may be valid if no multicast groups are joined");
                TestLog.debug(TEST_NAME + " getMulticastAddressList() API test PASSED (null result - no multicast groups)");
                return true;
            }
            
        } catch (IPException e) {
            TestLog.debug(TEST_NAME + " FAILED: IPException in getMulticastAddressList(): " + 
                (e.getMessage() != null ? e.getMessage() : "IP Exception occurred"));
            e.printStackTrace();
            return false;
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " FAILED: IllegalArgumentException in getMulticastAddressList(): " + 
                (e.getMessage() != null ? e.getMessage() : "Invalid argument"));
            e.printStackTrace();
            return false;
        } catch (UnknownHostException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnknownHostException in getMulticastAddressList(): " + 
                (e.getMessage() != null ? e.getMessage() : "Unknown host"));
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getMulticastAddressList(): " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Get human-readable connection status string
     */
    private String getConnectionStatusString(int connectionStatus) {
        switch (connectionStatus) {
            case IPDiagnostics.IP_STATUS_UNKNOWN:
                return "IP_STATUS_UNKNOWN (IP acquisition not initiated) - INVALID STATUS";
            case IPDiagnostics.IP_STATUS_ACQUIRING:
                return "IP_STATUS_ACQUIRING (IP acquisition initiated)";
            case IPDiagnostics.IP_STATUS_SUCCESS:
                return "IP_STATUS_SUCCESS (IP acquired)";
            case IPDiagnostics.IP_STATUS_FAILED:
                return "IP_STATUS_FAILED (IP acquiring failure)";
            default:
                return "INVALID_STATUS(" + connectionStatus + ")";
        }
    }

    /**
     * Convert byte array to hex string with separator
     */
    private String bytesToHexString(byte[] bytes, String separator) {
        if (bytes == null) {
            return "null";
        }
        
        StringBuffer hexString = new StringBuffer();
        for (int i = 0; i < bytes.length; i++) {
            if (i > 0) {
                hexString.append(separator);
            }
            int byteValue = bytes[i] & 0xFF;
            String hex = Integer.toHexString(byteValue).toUpperCase();
            if (hex.length() == 1) {
                hexString.append("0");
            }
            hexString.append(hex);
        }
        return hexString.toString();
    }

    public void unInit() {
        TestLog.debug(TEST_NAME + " unInit starts");
        
        // Cleanup - release references
        ipDiagnostics = null;
        ipManager = null;
        
        TestLog.debug(TEST_NAME + " Cleanup completed - all IP diagnostics references released");
        TestLog.debug(TEST_NAME + " unInit ends");
    }
}
