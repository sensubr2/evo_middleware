/* ***************************************************************************
 *  Created on May 15, 2025
 *  Copyright (c) 2025  : SYNAMEDIA Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SYNAMEDIA Core EPG Engine
 *  Task/Module Name    :  Recording
 *  File Name           :  BookRecordingSuite.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.BookRecording;

import java.io.IOException;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
//[FEATURE_XTV_TWO_STEP_INIT_START]//
import com.nds.epg.system.PVRException;
import com.nds.droid.app.helper.TwoStepPVRInitHelper;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
//[FEATURE_XTV_TWO_STEP_INIT_END]//
import com.nds.epg.droid.DroidConfig;

public class BookRecordingSuite extends Suite {
	public static int pseudoNumberService1 = 0;
	public static int pseudoNumberService2 = 0;
	public static int pseudoNumberService3 = 0;
	public static int pseudoNumberService4 = 0;
	public static int waitTimeInSecsForPVRMode = 0;

	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;

	public void init(TestCaseParam param) {

		/* read booking specific cfg params from droid.cfg file */
		readDroidCfgParam();

//[FEATURE_XTV_TWO_STEP_INIT_START]//
		/* Get the current system Mode and move into PVR mode only if we are not still in PVR mode */
		try {
			int systemState = SystemManager.getInstance().getSystemState();
			TestLog.debug("[BookRecordingSuite][init()] systemState = "
							+systemState);
			if (systemState != SystemState.PVR_MODE)
			{
				TestLog.debug("[BookRecordingSuite][init()] Calling enableTwoStepPVRInit()");
				TwoStepPVRInitHelper.enableTwoStepPVRInit();
				/* Stall to address issue of vSTB slowness of entering into full PVR mode in Windows 11 */
				if (waitTimeInSecsForPVRMode > 0)
				{
					TestLog.debug("[BookRecordingSuite][init()] About to stall for seconds = "
									+waitTimeInSecsForPVRMode);
					stall((waitTimeInSecsForPVRMode * 1000));
				}
			}
		} catch (PVRException e) {
			TestLog.debug("[BookRecordingSuite][init()] PVRException ::" + e.getExceptionID());
		}
//[FEATURE_XTV_TWO_STEP_INIT_END]//

		/* tune to a service to ensure EIT is acquired */
		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		try {
			serviceSelector.tuneToChannel(pseudoNumberService1);

			indexOfService = serList.findService(BookRecordingSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingSuite][init()] Service name = "
					+ service.getServiceName());
		} catch (IllegalArgumentException e) {
			 TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:IllegalArgumentException"
			    		+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			 TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:ServiceNotFoundException"
			    		+ e.getMessage());
		} catch (InvalidLocatorException e) {
			 TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:InvalidLocatorException"
			    		+ e.getMessage());
		} catch (StreamException e) {
			 TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:StreamException"
			    		+ e.getMessage());
		} catch (InvalidServiceException e) {
			 TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:InvalidServiceException"
			    		+ e.getMessage());
		}

		// Stall for 2 Minutes for test result
		stall(120000);

	}
	public void unInit() {
		// TODO Auto-generated method stub

	}


	private void readDroidCfgParam() {
	int status = 0;
	DroidConfig droidCfg = new DroidConfig();

        TestLog.debug(" [BookRecordingSuite][readDroidCfgParam()] start");
        try {
            status = droidCfg.openDroidCfgFile();
            TestLog.debug("[BookRecordingSuite][readDroidCfgParam()] status while file opening is = " + status);

            waitTimeInSecsForPVRMode = droidCfg.getInteger("BOOKING", "PVR_MODE_STALL_TIME_IN_SECS");
            TestLog.debug("[BookRecordingSuite][readDroidCfgParam()] waitTimeInSecsForPVRMode = "
			     +waitTimeInSecsForPVRMode);

            /* Get the pseudo channel number or logical channel number from droid.cfg */
            try {
                pseudoNumberService1 = droidCfg.getInteger("RECORDING_SERVICE_NUMBERS", "REC_SERVICE_NON_SERIES_1");
                pseudoNumberService2 = droidCfg.getInteger("RECORDING_SERVICE_NUMBERS", "REC_SERVICE_NON_SERIES_2");
                pseudoNumberService3 = droidCfg.getInteger("RECORDING_SERVICE_NUMBERS", "REC_SERVICE_SERIES");
                pseudoNumberService4 = droidCfg.getInteger("RECORDING_SERVICE_NUMBERS", "REC_SERVICE_NON_SERIES_FTA");

                TestLog.debug("[BookRecordingSuite][readDroidCfgParam()] pseudoNumberService1 = "
                         +pseudoNumberService1);
                TestLog.debug("[BookRecordingSuite][readDroidCfgParam()] pseudoNumberService2 = "
                         +pseudoNumberService2);
                TestLog.debug("[BookRecordingSuite][readDroidCfgParam()] pseudoNumberService3 = "
                         +pseudoNumberService3);
                TestLog.debug("[BookRecordingSuite][readDroidCfgParam()] pseudoNumberService4 = "
                         +pseudoNumberService4);
            } catch (IllegalArgumentException e) {
                TestLog.debug("[BookRecordingSuite][readDroidCfgParam()] IllegalArgumentException while reading RECORDING_SERVICE_NUMBERS: "
                                + e.getMessage());
                e.printStackTrace();
            }

            status = droidCfg.closeFile();
            TestLog.debug("[BookRecordingSuite][readDroidCfgParam()] status while file closing is = " + status);
        } catch (IOException e) {
            TestLog.debug("[BookRecordingSuite][readDroidCfgParam()] IOException while openDroidCfgFile or closeFile call "
                            + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e1) {
            TestLog.debug("[BookRecordingSuite][readDroidCfgParam()] InvalidParameterException while openDroidCfgFile or closeFile call "
                            + e1.getMessage());
            e1.printStackTrace();
        }
        TestLog.debug(" [BookRecordingSuite][readDroidCfgParam()] end");
    }

}

