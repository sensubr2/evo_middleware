/* ***************************************************************************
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
 *  Task/Module Name    :  Satcr Setup
 *  File Name           :  TestCase4.java
 *  Author              :  Sindhu Raj .G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SatcrSetup;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.UserBandConfig;
import com.nds.epg.system.transportstream.UserBandConfigList;

/* TestCase to set to an invalid userband Frequency,then verify */

public class TestCase4 extends TestCase {

	TransportStreamManager transportStreamManager = null;

	UserBandConfig userBandConfig = null;

	UserBandConfigList userBandConfigList = null;

	TestCaseParam tcp = null;

	int userbandFrequency = -1;

	int userbandFrequencyToset = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		tcp = param;

		return true;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		transportStreamManager = TransportStreamManager.getInstance();

		try {
			userBandConfigList = transportStreamManager.getUserBandConfigList();
			TestLog
					.debug("Size of userconfiglist:"
							+ userBandConfigList.size());

			if (userBandConfigList.size() > 0) {

				userBandConfig = (UserBandConfig) userBandConfigList
						.getCurrentElement();
				userbandFrequency = userBandConfig.getUserbandFrequency();
				TestLog.debug("current userband frequency is:"
						+ userbandFrequency);

				userbandFrequencyToset = ParameterExtractor.getIntParamValue(
						tcp, "userbandFrequency");
				TestLog.debug("userband frequency to be set is:"
						+ userbandFrequencyToset);
				userBandConfig.setUserbandFrequency(userbandFrequencyToset);

			} else {

				TestLog.debug("userbandConfigList is Empty so TestCase Failed");
				setResult(FAIL);
			}

		} catch (PersistentStoreException e) {

			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (InvalidParameterException e) {

			TestLog.debug("got InvalidParameterException so TestCase Passed");
			e.printStackTrace();
			setResult(PASS);

		} catch (Exception e) {

			TestLog.debug("General Exception");
			e.printStackTrace();
			setResult(FAIL);

		}

	}

	public void unInit() {

		TestLog.debug("Inside uninit");

		transportStreamManager = null;

		userBandConfig = null;

		userBandConfigList = null;

	}

}
