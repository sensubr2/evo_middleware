/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  CableScan
 *  File Name               :  CableScanSuite.java
 *  Author                  :  GururajKheni
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;

public class CableScanSuite extends Suite{

    /** Wait before starting execution of any test cases */
    public static int DEFAULT_INITIAL_WAIT;

    /** Wait untill scanning completes */
    public static int CABLE_SCAN_WAIT;

    /** End the wait time after getting the call back */
    public static int END_WAIT = 100;

    public void init(TestCaseParam param) {
        initializeParameters(param);

    }

    public void unInit() {

    }

    /**
     * The method initializes the constants with the values read from the
     * CableScanSuite.xml.The constants will be used by the test cases
     * 
     * @param param
     *            TestCaseParam object to extract the initial parameters
     */
    private void initializeParameters(TestCaseParam param) {

        DEFAULT_INITIAL_WAIT = ParameterExtractor.getIntParamValue(param,
                "initial_wait");

        CABLE_SCAN_WAIT = ParameterExtractor.getIntParamValue(
                param, "cable_scan_wait");
    }

}
