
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
 *  Project Name       :  DROID
 *  Task/Module Name   :  AspectRatio
 *  File Name          :  AspectRatioTestCase18.java
 *  Description        :  Tuning to the 4:3/16:9 service for HDTV and calling
 *						  all test sequences for HDTV.
 *  Author             :  Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.AspectRatio;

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

/* Tuning to the 4:3/16:9 service for HDTV and calling all test sequences for HDTV */

public class AspectRatioTestCase18 extends TestCase {

    private NativeTestCaseExecutor droidTestExecutor    = new NativeTestCaseExecutor();

    private TestCaseParam           tcp                 = null;

    ServiceSelector                 serviceSelector     = null;

    boolean                         status              = false;

	int 							curr_channel_number = -1;

	static int						prev_channel_number = 0;

    int                             testcase_id;



    public boolean init(String sequenceId, TestCaseParam param) {

	    tcp = param;

	    TestLog.logResult("[AspectRatioTestCase18] [init] - AspectRatioTestCase18 inside init() ");

	    try {

	        serviceSelector = new ServiceSelector();
	        curr_channel_number = ParameterExtractor.getIntParamValue(tcp, "CHANNEL_NUMBER");

			TestLog.logResult("[AspectRatioTestCase18][init] - curr_channel_number: " + curr_channel_number + " prev_channel_number: " + prev_channel_number);

			/* comparing the current service with previous service */
			if(prev_channel_number != curr_channel_number){

				TestLog.logResult("[AspectRatioTestCase18][init] - curr_channel_number: " + curr_channel_number + ", Tuninig to called");

				/* Tuning to the service only if it is vary from the previous service */
	        	serviceSelector.tuneToChannel(curr_channel_number);
				wait(10000);
				prev_channel_number = curr_channel_number;
			}
			else
			{
				TestLog.logResult("[AspectRatioTestCase18][init] - curr_channel_number: " + curr_channel_number + ", prev_channel_number: " + prev_channel_number + " are same");
			}

	        status = true;

	        }catch (ServiceNotFoundException e) {
	                TestLog.info("[AspectRatioTestCase18][init] - ServiceNotFoundException:"+e.getMessage());
	                complete(FAIL);
	        } catch (InvalidLocatorException e) {
	                TestLog.info("[AspectRatioTestCase18][init] - InvalidLocatorException:"+e.getMessage());
	                complete(FAIL);
	        } catch (StreamException e) {
	                TestLog.info("[AspectRatioTestCase18][init] - StreamException:"+e.getMessage());
	                complete(FAIL);
	        } catch (IllegalArgumentException e) {
	                TestLog.info("[AspectRatioTestCase18][init] - IllegalArgumentException:"+e.getMessage());
	                complete(FAIL);
	        }

	        return true;

	   }

    public void execute() {

        TestLog.logResult("[AspectRatioTestCase18] [execute] - AspectRatioTestCase18 Inside execute()");

        int retValue;
		testcase_id = ParameterExtractor.getIntParamValue(tcp, "TESTCASE_ID");

	    try {

	        retValue = droidTestExecutor.executeNativeTestCase(testcase_id);

	        if(retValue == PASS)
	        {
	            complete(PASS);
	            TestLog.logResult("[AspectRatioTestCase18][execute] - TestCase Passed");
	        }
	        else if (retValue == FAIL)
	        {
	            complete(FAIL);
	            TestLog.logResult("[AspectRatioTestCase18][execute] - TestCase Failed");
	        }
	        else
	        {
	            wait(retValue);
	            TestLog.logResult("[AspectRatioTestCase18][execute] - Wait for : XXX");
	        }

	    }
		catch (Exception e) {

            TestLog.logResult("[AspectRatioTestCase18][execute] - ERR: General Exception: "+e.getMessage());
            complete(FAIL);
	    }
    }

    public void unInit() {

    TestLog.logResult("[AspectRatioTestCase18] [unInit] - AspectRatioTestCase18 Inside unInit");

    droidTestExecutor = null;

    }
}

