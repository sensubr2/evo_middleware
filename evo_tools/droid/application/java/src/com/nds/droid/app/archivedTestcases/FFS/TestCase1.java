/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name    :  FFS
 *  File Name               :  TestCase1.java
 *  Description             :  File creation in O_RDWR mode
 *  Author                  :  Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.FFS;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.NativeTestCaseExecutor;
import com.nds.epg.droid.NativeTestCaseStatusListener;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;


public class TestCase1 extends TestCase {

    private NativeTestCaseExecutor droidTestExecutor = new NativeTestCaseExecutor();
   
    boolean status  =   false;

    public boolean init(String sequenceId, TestCaseParam param) {

    TestLog.logResult("Inside init test case1");

    return true;
    
   }

    public void execute() {

        TestLog.logResult("Inside execute test case1");

        int retValue;

    try {
                
        retValue = droidTestExecutor.executeNativeTestCase(20101);

        if(retValue == PASS)
        {
            complete(PASS);
            TestLog.logResult("TestCase Passed");
        }
        else if (retValue == FAIL)
        {
            complete(FAIL);
            TestLog.logResult("TestCase Failed");
        }
        else 
        {
            wait(retValue);
            TestLog.logResult("Wait for : XXX");
        }
        
    }catch (Exception e) {
            
                TestLog.logResult("ERR: General Exception: "+e.getMessage());
                complete(FAIL);
            }

    }

    public void unInit() {

    TestLog.logResult("Inside unInit test case1");

    droidTestExecutor = null;

    }

}