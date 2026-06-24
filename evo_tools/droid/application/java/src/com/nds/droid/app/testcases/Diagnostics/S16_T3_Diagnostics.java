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
 *  File Name           :  S16_T3_Diagnostics.java
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Diagnostics;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.diagnostics.DiagnosticsManager;

public class S16_T3_Diagnostics extends TestCase {

    DiagnosticsManager diagnosticsManager = null;
    TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("Inside S16_T3_Diagnostics: init()");
        tcp = param;
        return true;
    }

    public void execute() {
//[FEATURE_DEBUG_DIAGNOSTICS_START]//
        try {
            diagnosticsManager = DiagnosticsManager.getInstance();
            String info = diagnosticsManager.getFeatureDiagnosticInfo(
                    DiagnosticsManager.FEATURE_ID_APPSTORE_INFO);
            TestLog.debug("S16_T3_Diagnostics: AppStore diagnostic info: "
                    + info);

            if (info != null
                    && info.indexOf("EPG Transponder List") >= 0
                    && info.indexOf("Ver:-") >= 0
                    && info.indexOf("Last_updated_Time:-") >= 0
                    && info.indexOf("Status:-") >= 0) {
                TestLog.debug("S16_T3_Diagnostics: Primary pass condition met");
                setResult(PASS);
            } else if (info != null
                    && info.indexOf(
                            "EPG Transponder List   Ver:- Not Available")
                            >= 0) {
                TestLog.debug(
                        "S16_T3_Diagnostics: Fallback pass condition met");
                setResult(PASS);
            } else {
                TestLog.debug(
                        "S16_T3_Diagnostics: Neither pass condition satisfied");
                setResult(FAIL);
            }
        } catch (Exception e) {
            TestLog.debug("S16_T3_Diagnostics: General Exception");
            e.printStackTrace();
            setResult(FAIL);
        }
//[FEATURE_DEBUG_DIAGNOSTICS_END]//
    }

    public void unInit() {
        TestLog.debug("Inside S16_T3_Diagnostics: unInit()");
        diagnosticsManager = null;
        tcp = null;
    }
}
