/* ***************************************************************************
 *  Copyright (c) 2025  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   LNB SetUp
 *  File Name               :   S9_T1_LnbSetup.java
 *  Author                  :   GitHub Copilot (merged)
 *****************************************************************************
 */

package com.nds.droid.app.testcases.LnbSetup;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.*;

/**
 * Merged Test Case: Combines the logic of TestCase1,2,3,5,6,7,8,9,10,11,12.
 * Executes a sequence of LNB/Diseqc/network configuration validations.
 */
public class S9_T1_LnbSetup extends TestCase {
    // Fields for all merged test cases
    private SatelliteNetworkInformation satelliteNetworkInformation = null;
    private DiSeqcConfig diSeqcConfig = null;
    private LNBConfig lnbConfig = null;
    private NetworkConfig networkConfig = null;
    private SatelliteDeliveryDescriptor satelliteDeliveryDescriptor = null;
    private TransportStreamManager transportStreamManager = null;
    private NetworkInformationList networkInformationList = null;
    private TransportStreamList transportStreamList = null;
    private TransportStream transportStream = null;
    private TestCaseParam tcp = null;
    private Listener signalLockStatusListener = null;
    private int diseqcModeToCheck = -1;
    private int diseqcMode = -1;
    private int transportStreamNumber = -1;
    private int orbitalPositionXml = -1;
    private int weastEastFlagXml = -1;
    private boolean isTestCase8 = false;

    // Declare all variables at the start only
    private int diseqcMode1 = -1;
    private int diseqcMode2 = -1;
    private int diseqcMode3 = -1;
    private int diseqcModeInvalid = -1;
    private int lowerOsFrequency_valid1 = -1;
    private int upperOsFrequency_valid1 = -1;
    private int lowerOsFrequency_invalid = -1;
    private int upperOsFrequency_invalid = -1;
    private int lowerOsFrequency_valid2 = -1;
    private int upperOsFrequency_valid2 = -1;
    private int lowerOsFrequency_valid3 = -1;
    private int upperOsFrequency_valid3 = -1;
    private int orbitalPosition_valid = -1;
    private int westEastflag_valid = -1;
    private int orbitalPosition_invalid = -1;
    private int westEastflag_invalid = -1;
    private int lowerOscillatorFrequency = -1;
    private int upperOscillatorFrequency = -1;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("S9_T1_LnbSetup: Inside Init");
        transportStreamManager = TransportStreamManager.getInstance();
        tcp = param;
        signalLockStatusListener = new Listener();
        return true;
    }

    public void execute() {
        TestLog.debug("S9_T1_LnbSetup: Inside execute");
        try {
            // Load all parameters at the start
            diseqcMode1 = ParameterExtractor.getIntParamValue(tcp, "DiseqcMode1");
            diseqcMode2 = ParameterExtractor.getIntParamValue(tcp, "DiseqcMode2");
            diseqcMode3 = ParameterExtractor.getIntParamValue(tcp, "DiseqcMode3");
            diseqcModeInvalid = ParameterExtractor.getIntParamValue(tcp, "DiseqcMode_invalid");
            lowerOsFrequency_valid1 = ParameterExtractor.getIntParamValue(tcp, "lowerOsFrequency_valid1");
            upperOsFrequency_valid1 = ParameterExtractor.getIntParamValue(tcp, "upperOsFrequency_valid1");
            lowerOsFrequency_invalid = ParameterExtractor.getIntParamValue(tcp, "lowerOsFrequency_invalid");
            upperOsFrequency_invalid = ParameterExtractor.getIntParamValue(tcp, "upperOsFrequency_invalid");
            lowerOsFrequency_valid2 = ParameterExtractor.getIntParamValue(tcp, "lowerOsFrequency_valid2");
            upperOsFrequency_valid2 = ParameterExtractor.getIntParamValue(tcp, "upperOsFrequency_valid2");
            lowerOsFrequency_valid3 = ParameterExtractor.getIntParamValue(tcp, "lowerOsFrequency_valid3");
            upperOsFrequency_valid3 = ParameterExtractor.getIntParamValue(tcp, "upperOsFrequency_valid3");
            orbitalPosition_valid = ParameterExtractor.getIntParamValue(tcp, "orbitalPosition_valid");
            westEastflag_valid = ParameterExtractor.getIntParamValue(tcp, "westEastflag_valid");
            orbitalPosition_invalid = ParameterExtractor.getIntParamValue(tcp, "orbitalPosition_invalid");
            westEastflag_invalid = ParameterExtractor.getIntParamValue(tcp, "westEastflag_invalid");
            orbitalPositionXml = ParameterExtractor.getIntParamValue(tcp, "orbitalPositionXml");
            weastEastFlagXml = ParameterExtractor.getIntParamValue(tcp, "weastEastFlagXml");
            // --- TestCase1/2/3: Diseqc Mode Valid/Invalid/Signal Lock ---
            networkInformationList = transportStreamManager.getNetworkInformationList(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);
            if (!networkInformationList.isEmpty()) {
                satelliteNetworkInformation = (SatelliteNetworkInformation) networkInformationList.get(0);
                diSeqcConfig = satelliteNetworkInformation.getDiseqcConfig();
                diseqcModeToCheck = diSeqcConfig.getDiseqcMode();
                // TestCase1: Set valid Diseqc mode
                diseqcMode = (diseqcMode1 == diseqcModeToCheck) ? diseqcMode2 : diseqcMode1;
                diSeqcConfig.setDisecqMode(diseqcMode);
                satelliteNetworkInformation.setDiseqcConfig(diSeqcConfig);
                transportStreamManager.commit(0, satelliteNetworkInformation);
                // Validate if Diseqc mode is set correctly (TestCase1 logic)
                networkInformationList = transportStreamManager.getNetworkInformationList(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);
                if (!networkInformationList.isEmpty()) {
                    satelliteNetworkInformation = (SatelliteNetworkInformation) networkInformationList.get(0);
                    diSeqcConfig = satelliteNetworkInformation.getDiseqcConfig();
                    diseqcModeToCheck = diSeqcConfig.getDiseqcMode();
                } else {
                    TestLog.debug("after commit networkInformationList is empty");
                    diseqcModeToCheck = -1;
                }
                if (diseqcModeToCheck == diseqcMode) {
                    TestLog.debug("TestCase1: Passed");
                } else {
                    TestLog.debug("TestCase1: Failed");
                    setResult(FAIL);
                    return;
                }
                // TestCase2: Set invalid Diseqc mode
                try {
                    diSeqcConfig.setDisecqMode(diseqcModeInvalid);
                    satelliteNetworkInformation.setDiseqcConfig(diSeqcConfig);
                    transportStreamManager.commit(0, satelliteNetworkInformation);
                    // If no exception, this is a failure for invalid mode
                    TestLog.debug("TestCase2: Failed (no exception for invalid mode)");
                    setResult(FAIL);
                    return;
                } catch (InvalidParameterException e) {
                    TestLog.debug("TestCase2: Passed (caught InvalidParameterException)");
                }
                // TestCase3: Signal lock after Diseqc mode
                diSeqcConfig.setDisecqMode(diseqcMode3);
                satelliteNetworkInformation.setDiseqcConfig(diSeqcConfig);
                transportStreamManager.commit(0, satelliteNetworkInformation);
                transportStreamManager.registerSignalListener(TransportStreamManager.TUNER_1, signalLockStatusListener);
                transportStreamList = transportStreamManager.getTransportStreamList();
                transportStream = (TransportStream) transportStreamList.getCurrentElement();
                transportStreamManager.selectTransportStream(TransportStreamManager.TUNER_1, transportStream);
                stall(10000);
                // Validate signal lock for TestCase3
                // If signal lock fails, Listener will setResult(FAIL) and return immediately
                transportStreamManager.deRegisterSignalListener(TransportStreamManager.TUNER_1, signalLockStatusListener);
                if (getResult() == FAIL) {
                    TestLog.debug("TestCase3: Failed (signal lock)");
                    return;
                }
                // --- TestCase5/6/7/8: LNB Frequency Valid/Invalid/Signal Lock ---
                lnbConfig = satelliteNetworkInformation.getLNBConfig();
                lowerOscillatorFrequency = lnbConfig.getLowerOscillatorFrequency();
                upperOscillatorFrequency = lnbConfig.getUpperOscillatorFrequency();
                TestLog.debug("current lower and upper oscillatorFrequencies are:");
                TestLog.debug("LoweroscilatorFrequency:"+ lowerOscillatorFrequency);
                TestLog.debug("upperoscillatorFrequency:"+ upperOscillatorFrequency);
                lnbConfig.setLowerOscillatorFrequency(lowerOsFrequency_valid1);
                lnbConfig.setUpperOscillatorFrequency(upperOsFrequency_valid1);
                satelliteNetworkInformation.setLNBConfig(lnbConfig);
                transportStreamManager.commit(0, satelliteNetworkInformation);
                // Validate if LNB frequencies are set correctly (TestCase5 logic)
                networkInformationList = transportStreamManager.getNetworkInformationList(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);
                if (!networkInformationList.isEmpty()) {
                    satelliteNetworkInformation = (SatelliteNetworkInformation) networkInformationList.get(0);
                    lnbConfig = satelliteNetworkInformation.getLNBConfig();
                    int lowerOscSet = lnbConfig.getLowerOscillatorFrequency();
                    int upperOscSet = lnbConfig.getUpperOscillatorFrequency();
                    if (lowerOsFrequency_valid1 == lowerOscSet && upperOsFrequency_valid1 == upperOscSet) {
                        TestLog.debug("TestCase5: Passed");
                    } else {
                        TestLog.debug("TestCase5: Failed");
                        setResult(FAIL);
                        return;
                    }
                } else {
                    TestLog.debug("after commit networkInformationList is empty");
                    setResult(FAIL);
                    return;
                }
                // TestCase6: Set invalid LNB frequencies
                try {
                    lnbConfig.setLowerOscillatorFrequency(lowerOsFrequency_invalid);
                    lnbConfig.setUpperOscillatorFrequency(upperOsFrequency_invalid);
                    satelliteNetworkInformation.setLNBConfig(lnbConfig);
                    transportStreamManager.commit(0, satelliteNetworkInformation);
                    // If no exception, this is a failure for invalid frequencies
                    TestLog.debug("TestCase6: Failed (no exception for invalid frequencies)");
                    setResult(FAIL);
                    return;
                } catch (InvalidParameterException e) {
                    TestLog.debug("TestCase6: Passed (caught InvalidParameterException)");
                }
                // TestCase7: Set another valid LNB frequency and check signal lock
                lnbConfig.setLowerOscillatorFrequency(lowerOsFrequency_valid2);
                lnbConfig.setUpperOscillatorFrequency(upperOsFrequency_valid2);
                satelliteNetworkInformation.setLNBConfig(lnbConfig);
                transportStreamManager.commit(0, satelliteNetworkInformation);
                transportStreamManager.registerSignalListener(TransportStreamManager.TUNER_1, signalLockStatusListener);
                transportStreamList = transportStreamManager.getTransportStreamList();
                transportStream = (TransportStream) transportStreamList.getCurrentElement();
                transportStreamManager.selectTransportStream(TransportStreamManager.TUNER_1, transportStream);
                stall(10000);
                transportStreamManager.deRegisterSignalListener(TransportStreamManager.TUNER_1, signalLockStatusListener);
                if (getResult() == FAIL) {
                    TestLog.debug("TestCase7: Failed (signal lock)");
                    return;
                }
                // TestCase8: Select transport stream for signal lock and validate
                lnbConfig.setLowerOscillatorFrequency(lowerOsFrequency_valid3);
                lnbConfig.setUpperOscillatorFrequency(upperOsFrequency_valid3);
                satelliteNetworkInformation.setLNBConfig(lnbConfig);
                transportStreamManager.commit(0, satelliteNetworkInformation);
                transportStreamNumber = ParameterExtractor.getIntParamValue(tcp, "transportStreamNumber");
                transportStreamList = transportStreamManager.getTransportStreamList();
                if (transportStreamList != null && transportStreamNumber >= 0 && transportStreamNumber < transportStreamList.size()) {
                    transportStream = (TransportStream) transportStreamList.elementAt(transportStreamNumber);
                    transportStreamManager.selectTransportStream(TransportStreamManager.TUNER_1, transportStream);
                }
                isTestCase8 = true;
                transportStreamManager.registerSignalListener(TransportStreamManager.TUNER_1, signalLockStatusListener);
                stall(60000);
                transportStreamManager.deRegisterSignalListener(TransportStreamManager.TUNER_1, signalLockStatusListener);
                isTestCase8 = false;
                if (getResult() == FAIL) {
                    TestLog.debug("TestCase8: Failed (signal lock)");
                    return;
                }
                // --- TestCase9/10/11/12: Network Config/Orbital Position/WestEastFlag ---
                networkConfig = satelliteNetworkInformation.getNetworkConfig();
                transportStream = networkConfig.getTransportStream();
                satelliteDeliveryDescriptor = (SatelliteDeliveryDescriptor) transportStream.getDeliveryDescriptorEx();
                satelliteDeliveryDescriptor.setOrbitalPosition(orbitalPosition_valid);
                satelliteDeliveryDescriptor.setWestEastFlag(westEastflag_valid);
                transportStream.setDeliveryDescriptorEx(satelliteDeliveryDescriptor);
                networkConfig.setTransportStream(transportStream);
                satelliteNetworkInformation.setNetworkConfig(networkConfig);
                transportStreamManager.commit(0, satelliteNetworkInformation);
                // Validate if orbital position and westEastFlag are set correctly (TestCase9 logic)
                networkInformationList = transportStreamManager.getNetworkInformationList(NetworkInformation.NETWORK_INFO_TYPE_SATELLITE);
                if (!networkInformationList.isEmpty()) {
                    satelliteNetworkInformation = (SatelliteNetworkInformation) networkInformationList.get(0);
                    networkConfig = satelliteNetworkInformation.getNetworkConfig();
                    transportStream = networkConfig.getTransportStream();
                    satelliteDeliveryDescriptor = (SatelliteDeliveryDescriptor) transportStream.getDeliveryDescriptorEx();
                    int orbitalSet = satelliteDeliveryDescriptor.getOrbitalPosition();
                    int westEastSet = satelliteDeliveryDescriptor.getWestEastFlag();
                    if (orbitalSet == orbitalPosition_valid && westEastSet == westEastflag_valid) {
                        TestLog.debug("TestCase9: Passed");
                    } else {
                        TestLog.debug("TestCase9: Failed");
                        setResult(FAIL);
                        return;
                    }
                } else {
                    TestLog.debug("after commit networkInformationList is empty");
                    setResult(FAIL);
                    return;
                }
                // TestCase10: Set invalid orbital position
                try {
                    satelliteDeliveryDescriptor.setOrbitalPosition(orbitalPosition_invalid);
                    transportStream.setDeliveryDescriptorEx(satelliteDeliveryDescriptor);
                    networkConfig.setTransportStream(transportStream);
                    satelliteNetworkInformation.setNetworkConfig(networkConfig);
                    transportStreamManager.commit(0, satelliteNetworkInformation);
                    TestLog.debug("TestCase10: Failed (no exception for invalid orbital position)");
                    setResult(FAIL);
                    return;
                } catch (InvalidParameterException e) {
                    TestLog.debug("TestCase10: Passed (caught InvalidParameterException)");
                }
                // TestCase11: Set invalid westEast flag
                try {
                    satelliteDeliveryDescriptor.setWestEastFlag(westEastflag_invalid);
                    transportStream.setDeliveryDescriptorEx(satelliteDeliveryDescriptor);
                    networkConfig.setTransportStream(transportStream);
                    satelliteNetworkInformation.setNetworkConfig(networkConfig);
                    transportStreamManager.commit(0, satelliteNetworkInformation);
                    TestLog.debug("TestCase11: Failed (no exception for invalid westEast flag)");
                    setResult(FAIL);
                    return;
                } catch (InvalidParameterException e) {
                    TestLog.debug("TestCase11: Passed (caught InvalidParameterException)");
                }
                // TestCase12: valid OrbitalPositionXml and valid WeastEastFlag
                satelliteDeliveryDescriptor.setOrbitalPosition(orbitalPositionXml);
                satelliteDeliveryDescriptor.setWestEastFlag(weastEastFlagXml);
                transportStream.setDeliveryDescriptorEx(satelliteDeliveryDescriptor);
                networkConfig.setTransportStream(transportStream);
                satelliteNetworkInformation.setNetworkConfig(networkConfig);
                transportStreamManager.commit(0, satelliteNetworkInformation);
                TestLog.debug("TestCase12: Completed");
                // If all steps pass
                setResult(PASS);
            } else {
                TestLog.debug("networkInformationList is empty");
                setResult(FAIL);
            }
        } catch (PersistentStoreException e) {
            TestLog.debug("PersistentStoreException: " + e.getMessage());
            setResult(FAIL);
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException: " + e.getMessage());
            setResult(FAIL);
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug("S9_T1_LnbSetup: Inside unInit");
        // Removed deRegisterSignalListener as it is now handled inline after each stall()
        satelliteNetworkInformation = null;
        diSeqcConfig = null;
        lnbConfig = null;
        networkConfig = null;
        satelliteDeliveryDescriptor = null;
        transportStreamManager = null;
        networkInformationList = null;
        transportStreamList = null;
        transportStream = null;
        tcp = null;
        signalLockStatusListener = null;
    }

    // Listener for signal lock status (used in TestCase3,7,8,12)
    public class Listener implements SignalLockStatusListener {
        public void signalLockStatus(int tunerID, int lockStatus) {
            if (isTestCase8) {
                if (lockStatus != TunerStatus.LOCKED) {
                    TestLog.debug("TestCase8: Passed (signal not locked as expected)");
                    setResult(PASS);
                } else {
                    TestLog.debug("TestCase8: Failed (signal locked, should not be)");
                    setResult(FAIL);
                }
            } else {
                if (lockStatus == TunerStatus.LOCKED) {
                    TestLog.debug("TestCase Passed");
                    setResult(PASS);
                    stall(0);
                } else {
                    TestLog.debug("TestCase Failed");
                    setResult(FAIL);
                }
            }
        }
    }
}
