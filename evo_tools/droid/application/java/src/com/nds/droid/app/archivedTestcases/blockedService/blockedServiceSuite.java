/* ***************************************************************************
 * Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Droid
 *  Task/Module Name    :  Blocked service
 *  File Name           :  blockedServiceSuite.java
 *  Author              :  ashwinn
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.blockedService;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.VideoGuardManager;

public class blockedServiceSuite extends Suite {
	

	public void init(TestCaseParam param) {
		ServiceSelector serviceselector;
		serviceselector = new ServiceSelector();
		VideoGuardControl videoGuardControl = null;
		boolean passwordVerify = false;
		byte[] defaultPassword = new byte[4];

		try {
			serviceselector.tuneToChannelByIndex(0);

			/* Get the default pin number from suite param */
			defaultPassword[0] = (byte) (48 + ParameterExtractor
					.getIntParamValue(param, "DEFAULT_PASSWORD"));
			defaultPassword[1] = (byte) (48 + ParameterExtractor
					.getIntParamValue(param, "DEFAULT_PASSWORD"));
			defaultPassword[2] = (byte) (48 + ParameterExtractor
					.getIntParamValue(param, "DEFAULT_PASSWORD"));
			defaultPassword[3] = (byte) (48 + ParameterExtractor
					.getIntParamValue(param, "DEFAULT_PASSWORD"));

			TestLog.debug("[blockedServiceSuite][init()] defaultPassword = "
					+ defaultPassword);

			passwordVerify = VideoGuardManager.getInstance().verifyPassword(
					defaultPassword);

			if (passwordVerify) {

				videoGuardControl = SystemManager.getInstance()
						.getVideoGuardControl();

				TestLog.debug("videoGuardControl.getParentalRating ="
						+ videoGuardControl.getParentalRating());

				if (videoGuardControl.getParentalRating() != 0) {
					/*
					 * set the min parental rating. This is just to ensure
					 * parental rating is changed from low to high
					 */
					videoGuardControl.setParentalRating(0);

					TestLog
							.debug("[blockedServiceSuite][init()] Min parental rating is set to zero");

					SystemManager.getInstance().setVideoGuardControl(
							videoGuardControl);
				}
			} else {
				TestLog.debug("[blockedServiceSuite][init()] password verify failed");
			}

			videoGuardControl = null;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException"
					+e.getMessage());
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException"
					+e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException"
					+e.getMessageId());
		} catch (StreamException e) {
			TestLog.debug("StreamException"
					+e.getMessageId());
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException"
					+e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException"
					+e.getMessageId());
		}
		stall(120000);

	}

	public void unInit() {
		// TODO Auto-generated method stub

	}

}

