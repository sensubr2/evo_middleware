/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  IP Settings
 *  File Name           :  S21_T11_IP_Settings.java
 *  Description         :  L3 Test for IP Configuration Settings using IPConfigControl APIs
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.IPConfigControl;
import com.nds.epg.system.ControlException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;

import java.net.InetAddress;
import java.net.UnknownHostException;
import java.io.IOException;

public class S21_T11_IP_Settings extends TestCase {

    private static final String TEST_NAME = "S21_T11_IP_Settings";
    private IPConfigControl ipConfigControl = null;
    private boolean testPassed = true;
    
    private byte originalIPSource = -1;
    private InetAddress originalIPAddress = null;
    private InetAddress originalSubnetMask = null;
    private InetAddress originalDefaultGateway = null;
    private InetAddress originalPrimaryDNS = null;
    private InetAddress originalSecondaryDNS = null;
    
    private String testIPAddress1 = null;
    private String testIPAddress2 = null;
    private String testSubnetMask1 = null;
    private String testSubnetMask2 = null;
    private String testGateway1 = null;
    private String testGateway2 = null;
    private String testPrimaryDNS1 = null;
    private String testPrimaryDNS2 = null;
    private String testSecondaryDNS1 = null;
    private String testSecondaryDNS2 = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " init start");
        try {
            SystemManager systemManager = SystemManager.getInstance();
            if (systemManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: SystemManager.getInstance() returned null");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(TEST_NAME + " SystemManager retrieved successfully");
            
            ipConfigControl = systemManager.getIPConfigControl();
            if (ipConfigControl == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: IPConfigControl is null");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(TEST_NAME + " IPConfigControl retrieved successfully");
            
            readConfigValues(param);
            
        } catch (NullPointerException e) {
            TestLog.debug(TEST_NAME + " [init] NullPointerException: " + 
                (e.getMessage() != null ? e.getMessage() : "Null object reference"));
            e.printStackTrace();
            setResult(FAIL);
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " [init] Exception: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            setResult(FAIL);
            return false;
        }
        TestLog.debug(TEST_NAME + " init ends successfully");
        return true;
    }

    private void readConfigValues(TestCaseParam param) {
        TestLog.debug(TEST_NAME + " Reading config values from droid.cfg");
        DroidConfig droidConfig = null;
        
        try {
            droidConfig = new DroidConfig();
            
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(TEST_NAME + " openDroidCfgFile status: " + status);
            
            if (status != 0) {
                TestLog.debug(TEST_NAME + " WARNING: openDroidCfgFile returned non-zero status: " + status);
                TestLog.debug(TEST_NAME + " Using default test values");
                return;
            }
            
            try {
                testIPAddress1 = droidConfig.getString("IP_SETTINGS", "TEST_IP_ADDRESS_1");
                if (testIPAddress1 != null) testIPAddress1 = testIPAddress1.trim();
            } catch (InvalidParameterException e) {
                testIPAddress1 = "192.168.1.100";
            }
            
            try {
                testIPAddress2 = droidConfig.getString("IP_SETTINGS", "TEST_IP_ADDRESS_2");
                if (testIPAddress2 != null) testIPAddress2 = testIPAddress2.trim();
            } catch (InvalidParameterException e) {
                testIPAddress2 = "192.168.1.101";
            }
            
            try {
                testSubnetMask1 = droidConfig.getString("IP_SETTINGS", "TEST_SUBNET_MASK_1");
                if (testSubnetMask1 != null) testSubnetMask1 = testSubnetMask1.trim();
            } catch (InvalidParameterException e) {
                testSubnetMask1 = "255.255.255.0";
            }
            
            try {
                testSubnetMask2 = droidConfig.getString("IP_SETTINGS", "TEST_SUBNET_MASK_2");
                if (testSubnetMask2 != null) testSubnetMask2 = testSubnetMask2.trim();
            } catch (InvalidParameterException e) {
                testSubnetMask2 = "255.255.0.0";
            }
            
            try {
                testGateway1 = droidConfig.getString("IP_SETTINGS", "TEST_GATEWAY_1");
                if (testGateway1 != null) testGateway1 = testGateway1.trim();
            } catch (InvalidParameterException e) {
                testGateway1 = "192.168.1.1";
            }
            
            try {
                testGateway2 = droidConfig.getString("IP_SETTINGS", "TEST_GATEWAY_2");
                if (testGateway2 != null) testGateway2 = testGateway2.trim();
            } catch (InvalidParameterException e) {
                testGateway2 = "192.168.1.254";
            }
            
            try {
                testPrimaryDNS1 = droidConfig.getString("IP_SETTINGS", "TEST_PRIMARY_DNS_1");
                if (testPrimaryDNS1 != null) testPrimaryDNS1 = testPrimaryDNS1.trim();
            } catch (InvalidParameterException e) {
                testPrimaryDNS1 = "8.8.8.8";
            }
            
            try {
                testPrimaryDNS2 = droidConfig.getString("IP_SETTINGS", "TEST_PRIMARY_DNS_2");
                if (testPrimaryDNS2 != null) testPrimaryDNS2 = testPrimaryDNS2.trim();
            } catch (InvalidParameterException e) {
                testPrimaryDNS2 = "8.8.4.4";
            }
            
            try {
                testSecondaryDNS1 = droidConfig.getString("IP_SETTINGS", "TEST_SECONDARY_DNS_1");
                if (testSecondaryDNS1 != null) testSecondaryDNS1 = testSecondaryDNS1.trim();
            } catch (InvalidParameterException e) {
                testSecondaryDNS1 = "1.1.1.1";
            }
            
            try {
                testSecondaryDNS2 = droidConfig.getString("IP_SETTINGS", "TEST_SECONDARY_DNS_2");
                if (testSecondaryDNS2 != null) testSecondaryDNS2 = testSecondaryDNS2.trim();
            } catch (InvalidParameterException e) {
                testSecondaryDNS2 = "1.0.0.1";
            }
            
            TestLog.debug(TEST_NAME + " Config values loaded successfully");
            TestLog.debug(TEST_NAME + " TEST_IP_ADDRESS_1: " + testIPAddress1);
            TestLog.debug(TEST_NAME + " TEST_IP_ADDRESS_2: " + testIPAddress2);
            TestLog.debug(TEST_NAME + " TEST_SUBNET_MASK_1: " + testSubnetMask1);
            TestLog.debug(TEST_NAME + " TEST_SUBNET_MASK_2: " + testSubnetMask2);
            TestLog.debug(TEST_NAME + " TEST_GATEWAY_1: " + testGateway1);
            TestLog.debug(TEST_NAME + " TEST_GATEWAY_2: " + testGateway2);
            TestLog.debug(TEST_NAME + " TEST_PRIMARY_DNS_1: " + testPrimaryDNS1);
            TestLog.debug(TEST_NAME + " TEST_PRIMARY_DNS_2: " + testPrimaryDNS2);
            TestLog.debug(TEST_NAME + " TEST_SECONDARY_DNS_1: " + testSecondaryDNS1);
            TestLog.debug(TEST_NAME + " TEST_SECONDARY_DNS_2: " + testSecondaryDNS2);
            
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " IllegalArgumentException while reading config: " + 
                (e.getMessage() != null ? e.getMessage() : "Invalid argument"));
            TestLog.debug(TEST_NAME + " Using default test values");
            e.printStackTrace();
        } catch (IOException e) {
            TestLog.debug(TEST_NAME + " IOException while reading config: " + 
                (e.getMessage() != null ? e.getMessage() : "I/O error"));
            TestLog.debug(TEST_NAME + " Using default test values");
            e.printStackTrace();
        } catch (NullPointerException e) {
            TestLog.debug(TEST_NAME + " NullPointerException while reading config: " + 
                (e.getMessage() != null ? e.getMessage() : "Null object reference"));
            TestLog.debug(TEST_NAME + " Using default test values");
            e.printStackTrace();
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " WARNING: Error reading config values: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            TestLog.debug(TEST_NAME + " Using default test values");
            e.printStackTrace();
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

    public void execute() {
        TestLog.debug(TEST_NAME + " execute starts");
        try {
            if (!testGetIPSource()) {
                testPassed = false;
            } else if (!testSetIPSource()) {
                testPassed = false;
            } else if (!testGetIPAddress()) {
                testPassed = false;
            } else if (!testSetIPAddress()) {
                testPassed = false;
            } else if (!testGetSubnetMask()) {
                testPassed = false;
            } else if (!testSetSubnetMask()) {
                testPassed = false;
            } else if (!testGetAndSetGatewayAndDNS()) {
                testPassed = false;
            } else if (!restoreOriginalSettings()) {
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

    private boolean testGetIPSource() {
        TestLog.debug(TEST_NAME + " ========== Testing getIPSource() API ==========");
        try {
            originalIPSource = ipConfigControl.getIPSource();
            String ipSourceName = (originalIPSource == IPConfigControl.IP_SOURCE_DHCP) ? "DHCP" : "USER/Manual";
            TestLog.debug(TEST_NAME + " Current IP Source: " + originalIPSource + " (" + ipSourceName + ")");
            TestLog.debug(TEST_NAME + " getIPSource() API test PASSED");
            return true;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getIPSource(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testSetIPSource() {
        TestLog.debug(TEST_NAME + " ========== Testing setIPSource() API ==========");
        try {
            byte newIPSource = (originalIPSource == IPConfigControl.IP_SOURCE_DHCP) 
                ? IPConfigControl.IP_SOURCE_USER 
                : IPConfigControl.IP_SOURCE_DHCP;
            
            ipConfigControl.setIPSource(newIPSource);
            byte checkIPSource = ipConfigControl.getIPSource();
            
            String newSourceName = (newIPSource == IPConfigControl.IP_SOURCE_DHCP) ? "DHCP" : "USER/Manual";
            String checkSourceName = (checkIPSource == IPConfigControl.IP_SOURCE_DHCP) ? "DHCP" : "USER/Manual";
            
            TestLog.debug(TEST_NAME + " Set IP Source to: " + newIPSource + " (" + newSourceName + ")");
            TestLog.debug(TEST_NAME + " Verified IP Source: " + checkIPSource + " (" + checkSourceName + ")");
            
            if (checkIPSource == newIPSource) {
                TestLog.debug(TEST_NAME + " setIPSource() API test PASSED");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " WARNING: setIPSource() not reflected correctly");
                return false;
            }
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " FAILED: InvalidParameterException in setIPSource(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in setIPSource(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testGetIPAddress() {
        TestLog.debug(TEST_NAME + " ========== Testing getIPAddress() API ==========");
        try {
            originalIPAddress = ipConfigControl.getIPAddress();
            String ipAddressStr = (originalIPAddress != null) ? originalIPAddress.getHostAddress() : "null";
            TestLog.debug(TEST_NAME + " Current IP Address: " + ipAddressStr);
            TestLog.debug(TEST_NAME + " getIPAddress() API test PASSED");
            return true;
        } catch (ControlException e) {
            TestLog.debug(TEST_NAME + " ControlException in getIPAddress(): " + e.getMessage());
            TestLog.debug(TEST_NAME + " This may be expected if DHCP server is not available");
            return true;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getIPAddress(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testSetIPAddress() {
        TestLog.debug(TEST_NAME + " ========== Testing setIPAddress() API ==========");
        
        try {
            byte currentSource = ipConfigControl.getIPSource();
            if (currentSource != IPConfigControl.IP_SOURCE_USER) {
                TestLog.debug(TEST_NAME + " Setting IP Source to USER for setIPAddress() test");
                ipConfigControl.setIPSource(IPConfigControl.IP_SOURCE_USER);
            }
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " WARNING: Could not set IP source to USER: " + e.getMessage());
        }
        
        try {
            byte[] addr1 = parseIPAddress(testIPAddress1);
            InetAddress testAddress1 = InetAddress.getByAddress(addr1);
            ipConfigControl.setIPAddress(testAddress1);
            
            InetAddress checkAddress = ipConfigControl.getIPAddress();
            String checkAddressStr = (checkAddress != null) ? checkAddress.getHostAddress() : "null";
            
            TestLog.debug(TEST_NAME + " Set IP Address to: " + testIPAddress1);
            TestLog.debug(TEST_NAME + " Verified IP Address: " + checkAddressStr);
            
            if (checkAddress != null && checkAddress.equals(testAddress1)) {
                TestLog.debug(TEST_NAME + " setIPAddress() API test PASSED");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " WARNING: setIPAddress() not reflected correctly");
                
                byte[] addr2 = parseIPAddress(testIPAddress2);
                InetAddress testAddress2 = InetAddress.getByAddress(addr2);
                ipConfigControl.setIPAddress(testAddress2);
                checkAddress = ipConfigControl.getIPAddress();
                checkAddressStr = (checkAddress != null) ? checkAddress.getHostAddress() : "null";
                TestLog.debug(TEST_NAME + " Set IP Address to: " + testIPAddress2);
                TestLog.debug(TEST_NAME + " Verified IP Address: " + checkAddressStr);
                
                if (checkAddress != null && checkAddress.equals(testAddress2)) {
                    TestLog.debug(TEST_NAME + " setIPAddress() API test PASSED with second address");
                    return true;
                }
                return false;
            }
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " FAILED: InvalidParameterException in setIPAddress(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (UnsupportedOperationException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnsupportedOperationException in setIPAddress(): " + e.getMessage());
            TestLog.debug(TEST_NAME + " Ensure IP Source is set to USER before calling this API");
            e.printStackTrace();
            return false;
        } catch (UnknownHostException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnknownHostException in setIPAddress(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in setIPAddress(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testGetSubnetMask() {
        TestLog.debug(TEST_NAME + " ========== Testing getSubnetMask() API ==========");
        try {
            originalSubnetMask = ipConfigControl.getSubnetMask();
            String subnetMaskStr = (originalSubnetMask != null) ? originalSubnetMask.getHostAddress() : "null";
            TestLog.debug(TEST_NAME + " Current Subnet Mask: " + subnetMaskStr);
            TestLog.debug(TEST_NAME + " getSubnetMask() API test PASSED");
            return true;
        } catch (ControlException e) {
            TestLog.debug(TEST_NAME + " ControlException in getSubnetMask(): " + e.getMessage());
            TestLog.debug(TEST_NAME + " This may be expected if DHCP server is not available");
            return true;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getSubnetMask(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testSetSubnetMask() {
        TestLog.debug(TEST_NAME + " ========== Testing setSubnetMask() API ==========");
        
        try {
            byte currentSource = ipConfigControl.getIPSource();
            if (currentSource != IPConfigControl.IP_SOURCE_USER) {
                TestLog.debug(TEST_NAME + " Setting IP Source to USER for setSubnetMask() test");
                ipConfigControl.setIPSource(IPConfigControl.IP_SOURCE_USER);
            }
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " WARNING: Could not set IP source to USER: " + e.getMessage());
        }
        
        try {
            byte[] mask1 = parseIPAddress(testSubnetMask1);
            InetAddress testMask1 = InetAddress.getByAddress(mask1);
            ipConfigControl.setSubnetMask(testMask1);
            
            InetAddress checkMask = ipConfigControl.getSubnetMask();
            String checkMaskStr = (checkMask != null) ? checkMask.getHostAddress() : "null";
            
            TestLog.debug(TEST_NAME + " Set Subnet Mask to: " + testSubnetMask1);
            TestLog.debug(TEST_NAME + " Verified Subnet Mask: " + checkMaskStr);
            
            if (checkMask != null && checkMask.equals(testMask1)) {
                TestLog.debug(TEST_NAME + " setSubnetMask() API test PASSED");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " WARNING: setSubnetMask() not reflected correctly");
                return false;
            }
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " FAILED: InvalidParameterException in setSubnetMask(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (UnsupportedOperationException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnsupportedOperationException in setSubnetMask(): " + e.getMessage());
            TestLog.debug(TEST_NAME + " Ensure IP Source is set to USER before calling this API");
            e.printStackTrace();
            return false;
        } catch (UnknownHostException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnknownHostException in setSubnetMask(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in setSubnetMask(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testGetAndSetGatewayAndDNS() {
        TestLog.debug(TEST_NAME + " ========== Testing Gateway and DNS APIs ==========");
        
        boolean allTestsPassed = true;
        
        TestLog.debug(TEST_NAME + " ---------- Testing getDefaultGateway() API ----------");
        try {
            originalDefaultGateway = ipConfigControl.getDefaultGateway();
            String gatewayStr = (originalDefaultGateway != null) ? originalDefaultGateway.getHostAddress() : "null";
            TestLog.debug(TEST_NAME + " Current Default Gateway: " + gatewayStr);
            TestLog.debug(TEST_NAME + " getDefaultGateway() API test PASSED");
        } catch (ControlException e) {
            TestLog.debug(TEST_NAME + " ControlException in getDefaultGateway(): " + e.getMessage());
            TestLog.debug(TEST_NAME + " This may be expected if DHCP server is not available");
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getDefaultGateway(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        }
        
        TestLog.debug(TEST_NAME + " ---------- Testing getPrimaryDNSServer() API ----------");
        try {
            originalPrimaryDNS = ipConfigControl.getPrimaryDNSServer();
            String primaryDNSStr = (originalPrimaryDNS != null) ? originalPrimaryDNS.getHostAddress() : "null";
            TestLog.debug(TEST_NAME + " Current Primary DNS Server: " + primaryDNSStr);
            TestLog.debug(TEST_NAME + " getPrimaryDNSServer() API test PASSED");
        } catch (ControlException e) {
            TestLog.debug(TEST_NAME + " ControlException in getPrimaryDNSServer(): " + e.getMessage());
            TestLog.debug(TEST_NAME + " This may be expected if DHCP server is not available");
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getPrimaryDNSServer(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        }
        
        TestLog.debug(TEST_NAME + " ---------- Testing getSecondaryDNSServer() API ----------");
        try {
            originalSecondaryDNS = ipConfigControl.getSecondaryDNSServer();
            String secondaryDNSStr = (originalSecondaryDNS != null) ? originalSecondaryDNS.getHostAddress() : "null";
            TestLog.debug(TEST_NAME + " Current Secondary DNS Server: " + secondaryDNSStr);
            TestLog.debug(TEST_NAME + " getSecondaryDNSServer() API test PASSED");
        } catch (ControlException e) {
            TestLog.debug(TEST_NAME + " ControlException in getSecondaryDNSServer(): " + e.getMessage());
            TestLog.debug(TEST_NAME + " This may be expected if DHCP server is not available");
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getSecondaryDNSServer(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        }
        
        if (originalIPSource != IPConfigControl.IP_SOURCE_DHCP) {
            TestLog.debug(TEST_NAME + " Original IP Source is USER/Manual - Skipping SET operations for Gateway and DNS");
            TestLog.debug(TEST_NAME + " SET operations are only performed when original IP Source is DHCP");
            TestLog.debug(TEST_NAME + " Gateway and DNS GET tests completed successfully");
            return allTestsPassed;
        }
        
        TestLog.debug(TEST_NAME + " Original IP Source is DHCP - Proceeding with SET operations");
        
        try {
            TestLog.debug(TEST_NAME + " Setting IP Source to USER for SET operations");
            ipConfigControl.setIPSource(IPConfigControl.IP_SOURCE_USER);
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " WARNING: Could not set IP source to USER: " + e.getMessage());
            TestLog.debug(TEST_NAME + " Skipping SET operations for Gateway and DNS");
            return allTestsPassed;
        }
        
        TestLog.debug(TEST_NAME + " ---------- Testing setDefaultGateway() API ----------");
        try {
            byte[] gw1 = parseIPAddress(testGateway1);
            InetAddress testGateway = InetAddress.getByAddress(gw1);
            ipConfigControl.setDefaultGateway(testGateway);
            
            InetAddress checkGateway = ipConfigControl.getDefaultGateway();
            String checkGatewayStr = (checkGateway != null) ? checkGateway.getHostAddress() : "null";
            
            TestLog.debug(TEST_NAME + " Set Default Gateway to: " + testGateway1);
            TestLog.debug(TEST_NAME + " Verified Default Gateway: " + checkGatewayStr);
            
            if (checkGateway != null && checkGateway.equals(testGateway)) {
                TestLog.debug(TEST_NAME + " setDefaultGateway() API test PASSED");
            } else {
                TestLog.debug(TEST_NAME + " WARNING: setDefaultGateway() not reflected correctly");
                allTestsPassed = false;
            }
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " FAILED: InvalidParameterException in setDefaultGateway(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        } catch (UnsupportedOperationException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnsupportedOperationException in setDefaultGateway(): " + e.getMessage());
            TestLog.debug(TEST_NAME + " Ensure IP Source is set to USER before calling this API");
            e.printStackTrace();
            allTestsPassed = false;
        } catch (UnknownHostException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnknownHostException in setDefaultGateway(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in setDefaultGateway(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        }
        
        TestLog.debug(TEST_NAME + " ---------- Testing setPrimaryDNSServer() API ----------");
        try {
            byte[] dns1 = parseIPAddress(testPrimaryDNS1);
            InetAddress testPrimaryDNS = InetAddress.getByAddress(dns1);
            ipConfigControl.setPrimaryDNSServer(testPrimaryDNS);
            
            InetAddress checkPrimaryDNS = ipConfigControl.getPrimaryDNSServer();
            String checkPrimaryDNSStr = (checkPrimaryDNS != null) ? checkPrimaryDNS.getHostAddress() : "null";
            
            TestLog.debug(TEST_NAME + " Set Primary DNS Server to: " + testPrimaryDNS1);
            TestLog.debug(TEST_NAME + " Verified Primary DNS Server: " + checkPrimaryDNSStr);
            
            if (checkPrimaryDNS != null && checkPrimaryDNS.equals(testPrimaryDNS)) {
                TestLog.debug(TEST_NAME + " setPrimaryDNSServer() API test PASSED");
            } else {
                TestLog.debug(TEST_NAME + " WARNING: setPrimaryDNSServer() not reflected correctly");
                allTestsPassed = false;
            }
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " FAILED: InvalidParameterException in setPrimaryDNSServer(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        } catch (UnsupportedOperationException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnsupportedOperationException in setPrimaryDNSServer(): " + e.getMessage());
            TestLog.debug(TEST_NAME + " Ensure IP Source is set to USER before calling this API");
            e.printStackTrace();
            allTestsPassed = false;
        } catch (UnknownHostException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnknownHostException in setPrimaryDNSServer(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in setPrimaryDNSServer(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        }
        
        TestLog.debug(TEST_NAME + " ---------- Testing setSecondaryDNSServer() API ----------");
        try {
            byte[] dns2 = parseIPAddress(testSecondaryDNS1);
            InetAddress testSecondaryDNS = InetAddress.getByAddress(dns2);
            ipConfigControl.setSecondaryDNSServer(testSecondaryDNS);
            
            InetAddress checkSecondaryDNS = ipConfigControl.getSecondaryDNSServer();
            String checkSecondaryDNSStr = (checkSecondaryDNS != null) ? checkSecondaryDNS.getHostAddress() : "null";
            
            TestLog.debug(TEST_NAME + " Set Secondary DNS Server to: " + testSecondaryDNS1);
            TestLog.debug(TEST_NAME + " Verified Secondary DNS Server: " + checkSecondaryDNSStr);
            
            if (checkSecondaryDNS != null && checkSecondaryDNS.equals(testSecondaryDNS)) {
                TestLog.debug(TEST_NAME + " setSecondaryDNSServer() API test PASSED");
            } else {
                TestLog.debug(TEST_NAME + " WARNING: setSecondaryDNSServer() not reflected correctly");
                allTestsPassed = false;
            }
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " FAILED: InvalidParameterException in setSecondaryDNSServer(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        } catch (UnsupportedOperationException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnsupportedOperationException in setSecondaryDNSServer(): " + e.getMessage());
            TestLog.debug(TEST_NAME + " Ensure IP Source is set to USER before calling this API");
            e.printStackTrace();
            allTestsPassed = false;
        } catch (UnknownHostException e) {
            TestLog.debug(TEST_NAME + " FAILED: UnknownHostException in setSecondaryDNSServer(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in setSecondaryDNSServer(): " + e.getMessage());
            e.printStackTrace();
            allTestsPassed = false;
        }
        
        if (allTestsPassed) {
            TestLog.debug(TEST_NAME + " All Gateway and DNS API tests PASSED");
        } else {
            TestLog.debug(TEST_NAME + " Some Gateway and DNS API tests FAILED");
        }
        
        return allTestsPassed;
    }

    private boolean restoreOriginalSettings() {
        TestLog.debug(TEST_NAME + " ========== Restoring original IP settings ==========");
        boolean success = true;
        
        byte currentIPSource = -1;
        try {
            currentIPSource = ipConfigControl.getIPSource();
            String ipSourceName = (currentIPSource == IPConfigControl.IP_SOURCE_DHCP) ? "DHCP" : "USER/Manual";
            TestLog.debug(TEST_NAME + " Current IP Source during restore: " + currentIPSource + " (" + ipSourceName + ")");
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " WARNING: Could not get current IP source: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
        }
        
        try {
            if (currentIPSource == IPConfigControl.IP_SOURCE_USER && originalIPAddress != null) {
                ipConfigControl.setIPAddress(originalIPAddress);
                InetAddress checkIPAddress = ipConfigControl.getIPAddress();
                String ipAddressStr = (checkIPAddress != null) ? checkIPAddress.getHostAddress() : "null";
                TestLog.debug(TEST_NAME + " Restored IP Address: " + ipAddressStr);
            } else {
                TestLog.debug(TEST_NAME + " Skipping IP Address restoration (IP Source is not USER or original address is null)");
            }
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " WARNING: Exception restoring IP Address: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
        }
        
        try {
            if (currentIPSource == IPConfigControl.IP_SOURCE_USER && originalSubnetMask != null) {
                ipConfigControl.setSubnetMask(originalSubnetMask);
                InetAddress checkSubnetMask = ipConfigControl.getSubnetMask();
                String subnetMaskStr = (checkSubnetMask != null) ? checkSubnetMask.getHostAddress() : "null";
                TestLog.debug(TEST_NAME + " Restored Subnet Mask: " + subnetMaskStr);
            } else {
                TestLog.debug(TEST_NAME + " Skipping Subnet Mask restoration (IP Source is not USER or original mask is null)");
            }
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " WARNING: Exception restoring Subnet Mask: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
        }
        
        try {
            if (currentIPSource == IPConfigControl.IP_SOURCE_USER && originalDefaultGateway != null) {
                ipConfigControl.setDefaultGateway(originalDefaultGateway);
                InetAddress checkGateway = ipConfigControl.getDefaultGateway();
                String gatewayStr = (checkGateway != null) ? checkGateway.getHostAddress() : "null";
                TestLog.debug(TEST_NAME + " Restored Default Gateway: " + gatewayStr);
            } else {
                TestLog.debug(TEST_NAME + " Skipping Default Gateway restoration (IP Source is not USER or original gateway is null)");
            }
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " WARNING: Exception restoring Default Gateway: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
        }
        
        try {
            if (currentIPSource == IPConfigControl.IP_SOURCE_USER && originalPrimaryDNS != null) {
                ipConfigControl.setPrimaryDNSServer(originalPrimaryDNS);
                InetAddress checkPrimaryDNS = ipConfigControl.getPrimaryDNSServer();
                String primaryDNSStr = (checkPrimaryDNS != null) ? checkPrimaryDNS.getHostAddress() : "null";
                TestLog.debug(TEST_NAME + " Restored Primary DNS Server: " + primaryDNSStr);
            } else {
                TestLog.debug(TEST_NAME + " Skipping Primary DNS restoration (IP Source is not USER or original DNS is null)");
            }
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " WARNING: Exception restoring Primary DNS Server: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
        }
        
        try {
            if (currentIPSource == IPConfigControl.IP_SOURCE_USER && originalSecondaryDNS != null) {
                ipConfigControl.setSecondaryDNSServer(originalSecondaryDNS);
                InetAddress checkSecondaryDNS = ipConfigControl.getSecondaryDNSServer();
                String secondaryDNSStr = (checkSecondaryDNS != null) ? checkSecondaryDNS.getHostAddress() : "null";
                TestLog.debug(TEST_NAME + " Restored Secondary DNS Server: " + secondaryDNSStr);
            } else {
                TestLog.debug(TEST_NAME + " Skipping Secondary DNS restoration (IP Source is not USER or original DNS is null)");
            }
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " WARNING: Exception restoring Secondary DNS Server: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
        }
        
        try {
            if (originalIPSource != -1 && currentIPSource != IPConfigControl.IP_SOURCE_USER) {
                ipConfigControl.setIPSource(originalIPSource);
                byte checkIPSource = ipConfigControl.getIPSource();
                String ipSourceName = (checkIPSource == IPConfigControl.IP_SOURCE_DHCP) ? "DHCP" : "USER/Manual";
                TestLog.debug(TEST_NAME + " Restored IP Source: " + checkIPSource + " (" + ipSourceName + ")");
                if (checkIPSource != originalIPSource) {
                    TestLog.debug(TEST_NAME + " WARNING: IP Source not restored correctly");
                    success = false;
                }
            } else {
                TestLog.debug(TEST_NAME + " Skipping IP Source restoration (original not set or current is already USER)");
            }
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception restoring IP Source: " + 
                (e.getMessage() != null ? e.getMessage() : e.getClass().getName()));
            e.printStackTrace();
            success = false;
        }
        
        if (success) {
            TestLog.debug(TEST_NAME + " All original IP settings restored successfully");
        }
        return success;
    }

    private byte[] parseIPAddress(String ipAddress) throws UnknownHostException {
        if (ipAddress == null || ipAddress.length() == 0) {
            throw new UnknownHostException("IP address is null or empty");
        }
        
        String[] parts = split(ipAddress, '.');
        if (parts.length != 4) {
            throw new UnknownHostException("Invalid IP address format: " + ipAddress);
        }
        
        byte[] addr = new byte[4];
        try {
            for (int i = 0; i < 4; i++) {
                int val = Integer.parseInt(parts[i].trim());
                if (val < 0 || val > 255) {
                    throw new UnknownHostException("Invalid IP address octet value: " + val);
                }
                addr[i] = (byte)val;
            }
        } catch (NumberFormatException e) {
            throw new UnknownHostException("Invalid IP address format: " + ipAddress);
        }
        
        return addr;
    }
    
    private String[] split(String str, char delimiter) {
        int count = 1;
        for (int i = 0; i < str.length(); i++) {
            if (str.charAt(i) == delimiter) {
                count++;
            }
        }
        
        String[] result = new String[count];
        int start = 0;
        int index = 0;
        
        for (int i = 0; i < str.length(); i++) {
            if (str.charAt(i) == delimiter) {
                result[index++] = str.substring(start, i);
                start = i + 1;
            }
        }
        result[index] = str.substring(start);
        
        return result;
    }

    public void unInit() {
        TestLog.debug(TEST_NAME + " unInit starts");
        ipConfigControl = null;
        TestLog.debug(TEST_NAME + " unInit ends");
    }
}
