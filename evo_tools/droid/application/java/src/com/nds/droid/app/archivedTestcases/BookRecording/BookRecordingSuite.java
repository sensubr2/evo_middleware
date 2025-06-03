/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  Recording
 *  File Name           :  BookRecordingSuite.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.BookRecording;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.PVRException;
import com.nds.droid.app.helper.TwoStepPVRInitHelper;

public class BookRecordingSuite extends Suite {
	public static int pseudoNumberService1 = 0;
	public static int pseudoNumberService2 = 0;
	public static int pseudoNumberService3 = 0;

	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;

	public void init(TestCaseParam param) {

		try {
			TwoStepPVRInitHelper.enableTwoStepPVRInit();
			} catch (PVRException e) {
			TestLog.info("SUITE->PVRException ::" + e.getExceptionID());
		}

		try {
			/* Get the pseudo channel number or logical channel number from suite param*/
			pseudoNumberService1 = ParameterExtractor.getIntParamValue(param, "Service1");
			pseudoNumberService2 = ParameterExtractor.getIntParamValue(param, "Service2");
			pseudoNumberService3 = ParameterExtractor.getIntParamValue(param, "Service3");

			TestLog.debug("[BookRecordingSuite][init()] pseudoNumberService1 = "
					+pseudoNumberService1);
			TestLog.debug("[BookRecordingSuite][init()] pseudoNumberService2 = "
					+pseudoNumberService2);
			TestLog.debug("[BookRecordingSuite][init()] pseudoNumberService3 = "
					+pseudoNumberService3);

		} catch (IllegalArgumentException e) {
			TestLog.debug("[BookRecordingSuite][init()] Exception Caught:IllegalArgumentException "
					+e.getMessage());
		}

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

		// TODO Auto-generated method stub
		stall(120000);

	}
	public void unInit() {
		// TODO Auto-generated method stub

	}

}

