/* ***************************************************************************
 *  Copyright (c) 2026  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.app.testcases.Iris.IrisSuite
 *  File Name           :  IrisSuite.java
 *  Author              :  IRIS SDK Testing
 *
 *  Description         :  IRIS Ad Substitution Test Suite
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Iris;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * The Class IrisSuite.
 * Suite for testing IRIS ad substitution functionality.
 * 
 * @author IRIS SDK Testing
 */
public class IrisSuite extends Suite {

    /**
     * Inits the IRIS test suite.
     * Initializes suite-level resources for IRIS testing.
     * Individual test cases read their own config from droid.cfg.
     * 
     * @param param the test case parameters
     */
    public void init(TestCaseParam param) {
        TestLog.fwLog("IrisSuite.init() - Starting IRIS Ad Substitution Test Suite");
        
        showMessage("IRIS Test Suite initialized");
        TestLog.fwLog("IrisSuite.init() - Completed successfully");
    }

    /**
     * Uninitializes the IRIS test suite.
     * Cleans up suite-level resources.
     */
    public void unInit() {
        TestLog.fwLog("IrisSuite.unInit() - Cleaning up IRIS Test Suite");
        
        // Clean up resources used during suite execution
        // e.g., close connections, free memory, cleanup listeners
        
        showMessage("IRIS Test Suite - Cleanup completed");
        TestLog.fwLog("IrisSuite.unInit() - Completed");
    }
}

