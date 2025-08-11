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
 *  File Name           :  S16_T2_Diagnostics.java
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Diagnostics;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.*;
import com.nds.epg.si.event.*;
import com.nds.epg.si.service.*;
import com.nds.epg.system.transportstream.TransportStreamManager;

public class S16_T2_Diagnostics extends TestCase {

    DiagnosticsManager diagnosticsManager = null;
    TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("Inside S16_T2_Diagnostics: init()");
        tcp = param;
        return true;
    }

    public void execute() {
        boolean anyPassed = false;

        // Invalid STB property
        try {
            TestLog.debug("Trying to get Hardware Diagnostics with invalid property");
            int property = ParameterExtractor.getIntParamValue(tcp, "property");
            HardwareDiagnostics hardwareDiagnostics = DiagnosticsManager.getInstance().getHardwareDiagnostics();
            if (hardwareDiagnostics != null) {
                TestLog.debug("getting the input value from Xml file:");
                hardwareDiagnostics.getSTBProperty((byte) property);
                TestLog.debug("did not throw Exception so Testcase Failed ");
            } else {
                TestLog.debug("returns null object so testcase Failed");
            }
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Testcase Failed");
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("got InvalidParameterException so Testcase Passed");
            e.printStackTrace();
            anyPassed = true;
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Invalid TableType (number of TS in Table)
        try {
            TestLog.debug("Trying to get SIDiagnostics with invalid TableType for numberOfTSinTable");
            int tableType = ParameterExtractor.getIntParamValue(tcp, "tableType");
            SIDiagnostics siDiagnostics = DiagnosticsManager.getInstance().getSIDiagnostics();
            if (siDiagnostics != null) {
                TestLog.debug("getting the input value from Xml file:");
                siDiagnostics.getNumberOfTSinTable((byte) tableType);
                TestLog.debug("did not throw Exception so Testcase Failed ");
            } else {
                TestLog.debug("returns null object so testcase Failed");
            }
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Testcase Failed");
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("got InvalidParameterException so Testcase Passed");
            e.printStackTrace();
            anyPassed = true;
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Invalid TableType (Tableversion)
        try {
            TestLog.debug("Trying to get SIDiagnostics with invalid TableType for Tableversion");
            int tableType = ParameterExtractor.getIntParamValue(tcp, "tableType");
            SIDiagnostics siDiagnostics = DiagnosticsManager.getInstance().getSIDiagnostics();
            ServiceSelector serviceSelector = new ServiceSelector();
            ServiceList serviceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);
            Service service = (Service) serviceList.getCurrentElement();
            EventFilter eventFilter = DVBEventFilter.getDVBEventFilter();
            EventList eventList = service.getServiceEventList(eventFilter);
            Event event = (Event) eventList.getCurrentElement();
            EventLocator eventLocator = event.getEventLocator();
            siDiagnostics.getTableVersion((byte) tableType, eventLocator);
            TestLog.debug("did not throw Exception so Testcase Failed ");
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Testcase Failed");
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("got InvalidParameterException so Testcase Passed");
            e.printStackTrace();
            anyPassed = true;
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Invalid software component
        try {
            TestLog.debug("Trying to get SoftwareDiagnostics with invalid component");
            int component = ParameterExtractor.getIntParamValue(tcp, "component");
            SoftwareDiagnostics softwareDiagnostics = DiagnosticsManager.getInstance().getSoftwareDiagnostics((byte) component);
            TestLog.debug("did not throw Exception so Testcase Failed ");
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Testcase Failed");
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("got InvalidParameterException so Testcase Passed");
            e.printStackTrace();
            anyPassed = true;
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Invalid callback info type (infoType default -1)
        try {
            TestLog.debug("Trying to get StatusDiagnostics with invalid callbackinfoType");
            StatusDiagnostics statusDiagnostics = DiagnosticsManager.getInstance().getStatusDiagnostics();
            if (statusDiagnostics != null) {
                statusDiagnostics.getCallbackInfo((byte) -1);
                TestLog.debug("did not throw Exception so Testcase Failed ");
            } else {
                TestLog.debug("returns null object so testcase Failed");
            }
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Testcase Failed");
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("got InvalidParameterException so Testcase Passed");
            e.printStackTrace();
            anyPassed = true;
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Invalid tunerId
        try {
            TestLog.debug("Trying to get StatusDiagnostics with invalid tunerId");
            int tunerId = ParameterExtractor.getIntParamValue(tcp, "tunerId");
            StatusDiagnostics statusDiagnostics = DiagnosticsManager.getInstance().getStatusDiagnostics();
            statusDiagnostics.getTuningStatus((byte) tunerId);
            TestLog.debug("did not throw Exception so Testcase Failed ");
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Testcase Failed");
            e.printStackTrace();
        } catch (IllegalArgumentException e) {
            TestLog.debug("got IllegalArgumentException so Testcase Passed");
            e.printStackTrace();
            anyPassed = true;
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Invalid frontEndType
        try {
            TestLog.debug("Trying to get StatusDiagnostics with invalid frontEndType");
            int frontEndType = ParameterExtractor.getIntParamValue(tcp, "frontEndType");
            StatusDiagnostics statusDiagnostics = DiagnosticsManager.getInstance().getStatusDiagnostics();
            statusDiagnostics.getTuningStatus((byte) frontEndType, TransportStreamManager.TUNER_1);
            TestLog.debug("did not throw Exception so Testcase Failed ");
        } catch (DiagnosticsException e) {
            TestLog.info("got DiagnosticsException so Testcase Failed");
            e.printStackTrace();
        } catch (IllegalArgumentException e) {
            TestLog.debug("got IllegalArgumentException so Testcase Passed");
            e.printStackTrace();
            anyPassed = true;
        } catch (Exception e) {
            TestLog.debug("General Exception");
            e.printStackTrace();
        }

        // Final result
        if (anyPassed) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug("Inside S16_T2_Diagnostics: unInit()");
        diagnosticsManager = null;
        tcp = null;
    }
}