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
 *  Project Name            :  Core-Droid Audio testsuite
 *  Task/Module Name        :  Audio
 *  File Name               :  AUDIO_TESTCASE_151.java
 *  Description             :  Testcase to Tune to the service & to call the
 *                             CORE testcase
 *
 *  Author                  :  Manjunath
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Audio;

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

public class AUDIO_TESTCASE_151 extends TestCase {
    private NativeTestCaseExecutor droidTestExecutor = new NativeTestCaseExecutor();
    private TestCaseParam          tcp               = null;
    ServiceSelector                serviceSelector   = null;
    int                            channel_number    = 0;
    int                            testcase_id       = 0;

    public boolean init(String sequenceId, TestCaseParam param)
    {
        tcp = param;
        TestLog.debug("INSIDE init()");

        try
		{
			serviceSelector = new ServiceSelector();
			testcase_id = ParameterExtractor.getIntParamValue(tcp, "TESTCASE_ID");

			channel_number = ParameterExtractor.getIntParamValue(tcp, "CHANNEL_NUMBER");
			serviceSelector.tuneToChannel(channel_number);
			stall(10000);

		}catch (ServiceNotFoundException e) {
				TestLog.info("[init] - ServiceNotFoundException:"+e.getMessage());
				setResult(FAIL);
		} catch (InvalidLocatorException e) {
				TestLog.info("[init] - InvalidLocatorException:"+e.getMessage());
				setResult(FAIL);
		} catch (StreamException e) {
				TestLog.info("[init] - StreamException:"+e.getMessage());
				setResult(FAIL);
		} catch (IllegalArgumentException e) {
				TestLog.info("[init] - IllegalArgumentException:"+e.getMessage());
				setResult(FAIL);
		}

        return true;
    }

    public void execute()
    {
        TestLog.debug("INSIDE execute()");
        int retValue;

        try
        {
            retValue = droidTestExecutor.executeNativeTestCase(testcase_id);

            if(retValue == PASS)
            {
                setResult(PASS);
                TestLog.debug("[execute] - TestCase Passed");
            }
            else if (retValue == FAIL)
            {
                setResult(FAIL);
                TestLog.debug("[execute] - TestCase Failed");
            }
            else
            {
                stall(retValue);
                TestLog.debug("[execute] - Wait for : XXX");
            }

        }catch (Exception e) {
            TestLog.debug("[execute] - ERR: General Exception" +e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit()
    {
        TestLog.debug("INSIDE unInit()");
        droidTestExecutor = null;
    }

}