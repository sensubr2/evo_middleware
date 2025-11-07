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
 *  Task/Module Name    :  Booking
 *  File Name           :  Bookingsuite.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.booking;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
//[FEATURE_XTV_TWO_STEP_INIT_START]//
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.droid.app.helper.TwoStepPVRInitHelper;
//[FEATURE_XTV_TWO_STEP_INIT_END]//

public class bookingSuite extends Suite {

	ServiceSelector serviceSelector = null;

	public void init(TestCaseParam param) {

		TestLog.debug("inside suite init:");
		serviceSelector = new ServiceSelector();
		try {
//[FEATURE_XTV_TWO_STEP_INIT_START]//
			int systemState = SystemManager.getInstance().getSystemState();
			TestLog.debug("[bookingSuite][init()] systemState = " + systemState);
			if (systemState != SystemState.PVR_MODE)
			{
				TestLog.debug("[bookingSuite][init()] Calling enableTwoStepPVRInit()");
				TwoStepPVRInitHelper.enableTwoStepPVRInit();
			}
//[FEATURE_XTV_TWO_STEP_INIT_END]//
			TestLog.debug("tunning to channel:");
			serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
					param, "CHANNEL_NUMBER"));
			stall(180000);

		} catch (IllegalArgumentException e) {
			TestLog.debug("Got IllegalArgumentException:");
		} catch (ServiceNotFoundException e) {
			TestLog.debug("Got ServiceNotFoundException:");
		} catch (InvalidLocatorException e) {
			TestLog.debug("Got InvalidLocatorException:");
		} catch (StreamException e) {
			TestLog.debug("Got StreamException:");
		}
//[FEATURE_XTV_TWO_STEP_INIT_START]//
		 catch (PVRException e) {
			TestLog.info("SUITE->PVRException ::" + e.getExceptionID());
		}
//[FEATURE_XTV_TWO_STEP_INIT_END]//

	}

	public void unInit() {
		TestLog.debug("inside suite uninit:");

	}

}
