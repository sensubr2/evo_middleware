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
 *  File Name           :  TestCase6.java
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
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TunerStatus;
import com.nds.epg.system.transportstream.UserBandConfig;
import com.nds.epg.system.transportstream.UserBandConfigList;

/* TestCase to set to an active userband with invalid LnbMode(other than satcr) and check for signallock */

public class TestCase6 extends TestCase {

	TransportStreamManager transportStreamManager = null;

	UserBandConfig userBandConfig = null;

	UserBandConfig userBandConfig1 = null;

	UserBandConfigList userBandConfigList = null;

	TestCaseParam tcp = null;

	TransportStreamList transportStreamList = null;

	signalLockListener signalLockStatusListener = null;

	TransportStream transportStream = null;

	int userBandNumber = -1;

	int userBandFrequency = -1;

	int lnbModeToReset = -1;

	int LnbMode = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		tcp = param;

		return true;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		transportStreamManager = TransportStreamManager.getInstance();

		try {
			lnbModeToReset = transportStreamManager.getLNBMode();
			TestLog.debug("current LnbMode is:" + lnbModeToReset);
			LnbMode = ParameterExtractor.getIntParamValue(tcp, "LnbMode");
			TestLog.debug("LnbMode to be set is:" + LnbMode);
			transportStreamManager.setLNBMode(LnbMode);
			TestLog.debug("Now,LnbMode is:" + LnbMode);

			userBandConfigList = transportStreamManager.getUserBandConfigList();
			TestLog
					.debug("Size of userconfiglist:"
							+ userBandConfigList.size());

			if (userBandConfigList.size() > 0) {

				userBandConfig = (UserBandConfig) userBandConfigList
						.getCurrentElement();
				userBandNumber = userBandConfig.getuserbandNumber();
				userBandFrequency = userBandConfig.getUserbandFrequency();
				TestLog
						.debug("current active  userband number and frequency are:");
				TestLog.debug("userband number:" + userBandNumber);
				TestLog.debug("userband Frequency:" + userBandFrequency);

				TestLog.debug("now setting userbandconfig to Active mode");
				transportStreamManager.setActiveUserband(
						TransportStreamManager.TUNER_1, userBandConfig);

				TestLog.debug("RegisterSignalListener");
				transportStreamManager.registerSignalListener(
						TransportStreamManager.TUNER_1,
						signalLockStatusListener = new signalLockListener());

				transportStreamList = transportStreamManager
						.getTransportStreamList();
				transportStream = (TransportStream) transportStreamList
						.getCurrentElement();
				transportStreamManager.selectTransportStream(
						TransportStreamManager.TUNER_1, transportStream);
				stall(40000);

			} else {
				TestLog.debug("Userbandconfiglist is Empty");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {

			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (PersistentStoreException e) {

			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (Exception e) {

			TestLog.debug("General Exception");
			e.printStackTrace();
			setResult(FAIL);
		}

	}

	public class signalLockListener implements SignalLockStatusListener {

		public void signalLockStatus(int tunerID, int lockStatus) {

			if (lockStatus != TunerStatus.LOCKED) {
				TestLog.debug("TestCase Passed");
				setResult(PASS);
				stall(0);
			} else {
				TestLog.debug("TestCase failed");
				setResult(FAIL);
			}
		}
	}

	public void unInit() {

		TestLog.debug("Inside Uninit");

		try {
			TestLog.debug("setting LnbMode back to SAtcr setup");
			transportStreamManager.setLNBMode(lnbModeToReset);

			transportStreamManager.deRegisterSignalListener(
					TransportStreamManager.TUNER_1, signalLockStatusListener);
		} catch (Exception e) {
			TestLog.debug("General Exception");
			e.printStackTrace();
		}

		transportStreamManager = null;

		userBandConfig = null;

		userBandConfig1 = null;

		userBandConfigList = null;

		tcp = null;

		transportStreamList = null;

		signalLockStatusListener = null;

		transportStream = null;

	}

}
