/* ***************************************************************************
 *  Copyright (c) Synamedia Limited 2025
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Evo Platform L3 Droid
 *  Task/Module Name    :  Diagnostics
 *  File Name           :  S16_T1_Diagnostics.java
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Diagnostics;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.*;
import com.nds.epg.si.event.*;
import com.nds.epg.si.service.*;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.transportstream.TransportStreamManager;

public class S16_T1_Diagnostics extends TestCase {

    DiagnosticsManager diagnosticsManager = null;
    TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("Inside S16_T1_Diagnostics: init()");
        tcp = param;
        return true;
    }

    public void execute() {
        boolean allPassed = true;

        // AMS version
        try {
            diagnosticsManager = DiagnosticsManager.getInstance();
            String amsversion = diagnosticsManager.getAMSVersion();
            if (amsversion != null) {
                TestLog.debug("AMS version: " + amsversion);
            } else {
                allPassed = false;
            }
        } catch (FeatureNotSupportedException e) {
            TestLog.info("AMS version feature not supported, passing test.");
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
            allPassed = false;
        }

        // Driver Diagnostics
        try {
            DriverDiagnostics driverDiagnostics = diagnosticsManager.getDriverDiagnostics();
            if (driverDiagnostics != null) {
                TestLog.debug("Driver version: " + driverDiagnostics.getDriverVersion());
            } else {
                allPassed = false;
            }
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
            allPassed = false;
        }

        // DU Diagnostics
        try {
            DUDiagnostics duDiagnostics = diagnosticsManager.getDUDiagnostics();
            if (duDiagnostics == null) allPassed = false;
        } catch (FeatureNotSupportedException e) {
            TestLog.info("DU Diagnostics feature not supported, passing test.");
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
            allPassed = false;
        }

        // EDID Diagnostics
        try {
            EDIDDiagnostics ediDDiagnostics = diagnosticsManager.getEDIDDiagnostics();
            if (ediDDiagnostics == null) allPassed = false;
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Scenario Passed");
        } catch (FeatureNotSupportedException e) {
            TestLog.info("got FeatureNotSupportedException so Scenario Passed");
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
            allPassed = false;
        }

        // STB property (valid)
        try {
            int property = ParameterExtractor.getIntParamValue(tcp, "property");
            HardwareDiagnostics hardwareDiagnostics = diagnosticsManager.getHardwareDiagnostics();
            if (hardwareDiagnostics != null) {
                String stbProperty = hardwareDiagnostics.getSTBProperty((byte) property);
                TestLog.debug("STB property: " + stbProperty);
            } else {
                allPassed = false;
            }
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // OriginalRelease number
        try {
            long orginalreleasenumber = diagnosticsManager.getOriginalReleaseNumber();
            TestLog.debug("OriginalReleaseNumber: " + orginalreleasenumber);
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Scenario Passed");
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
            allPassed = false;
        }

        // PersistentStore Diagnostics
        try {
            PersistentStoreDiagnostics persistentStoreDiagnostics = diagnosticsManager.getPersistentStoreDiagnostics();
            if (persistentStoreDiagnostics == null) allPassed = false;
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Scenario Passed");
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
            allPassed = false;
        }

        // Number of TS in Table (valid TableType)
        try {
            int tableType = ParameterExtractor.getIntParamValue(tcp, "tableType");
            SIDiagnostics siDiagnostics = diagnosticsManager.getSIDiagnostics();
            if (siDiagnostics != null) {
                int numberofTSinTable = siDiagnostics.getNumberOfTSinTable((byte) tableType);
                TestLog.debug("Number of TS in Table: " + numberofTSinTable);
            } else {
                allPassed = false;
            }
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Tableversion (valid TableType)
        try {
            int tableType = ParameterExtractor.getIntParamValue(tcp, "tableType");
            SIDiagnostics siDiagnostics = diagnosticsManager.getSIDiagnostics();
            ServiceSelector serviceSelector = new ServiceSelector();
            ServiceList serviceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);
            Service service = (Service) serviceList.getCurrentElement();
            EventFilter eventFilter = DVBEventFilter.getDVBEventFilter();
            EventList eventList = service.getServiceEventList(eventFilter);
            Event event = (Event) eventList.getCurrentElement();
            EventLocator eventLocator = event.getEventLocator();
            int tableversion = siDiagnostics.getTableVersion((byte) tableType, eventLocator);
            TestLog.debug("Tableversion: " + tableversion);
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Software Diagnostics (valid component ID)
        try {
            int component = ParameterExtractor.getIntParamValue(tcp, "component");
            SoftwareDiagnostics softwareDiagnostics = diagnosticsManager.getSoftwareDiagnostics((byte) component);
            if (softwareDiagnostics == null) allPassed = false;
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Software Download Diagnostics
        try {
            SoftwareDownloadDiagnostics softwareDownloadDiagnostics = diagnosticsManager.getSoftwareDownloadDiagnostics();
            if (softwareDownloadDiagnostics == null) allPassed = false;
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Scenario Passed");
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
            allPassed = false;
        }

        // Callback info (valid callbackinfoType)
        try {
            int infoType = ParameterExtractor.getIntParamValue(tcp, "infoType");
            StatusDiagnostics statusDiagnostics = diagnosticsManager.getStatusDiagnostics();
            int callbackinfo = statusDiagnostics.getCallbackInfo((byte) infoType);
            TestLog.debug("CallbackInfo: " + callbackinfo);
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Tuning status (valid tunerId)
        try {
            int tunerId = ParameterExtractor.getIntParamValue(tcp, "tunerId");
            StatusDiagnostics statusDiagnostics = diagnosticsManager.getStatusDiagnostics();
            int tuningStatus = statusDiagnostics.getTuningStatus((byte) tunerId);
            TestLog.debug("TuningStatus: " + tuningStatus);
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Tuning status (valid frontEndType)
        try {
            int frontEndType = ParameterExtractor.getIntParamValue(tcp, "frontEndType");
            StatusDiagnostics statusDiagnostics = diagnosticsManager.getStatusDiagnostics();
            int tuningStatus = statusDiagnostics.getTuningStatus((byte) frontEndType, TransportStreamManager.TUNER_1);
            TestLog.debug("TuningStatus: " + tuningStatus);
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // VideoGuard Diagnostics
        try {
            VideoGuardDiagnostics videoGuardDiagnostics = diagnosticsManager.getVideoGuardDiagnostics();
            if (videoGuardDiagnostics == null) allPassed = false;
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Scenario Passed");
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
            allPassed = false;
        }

        // Final result
        if (allPassed) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug("Inside S16_T1_Diagnostics: unInit()");
        diagnosticsManager = null;
        tcp = null;
    }
}