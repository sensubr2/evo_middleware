package com.nds.droid.app.testcases.PPM;

import java.io.IOException;

import com.nds.droid.app.helper.TwoStepPVRInitHelper;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.PVRException;

/**
 * <strong>nPVR Suite </strong>
 * */
public class PPMSuite extends Suite {

	private static int twoStepPVRInit;

	public static Locator groupLocator;

	public void init(TestCaseParam param) {
		TestLog.info("Suite INIT");

		readDroidCfgParam();

		if (twoStepPVRInit == 1) {
			try {
				TwoStepPVRInitHelper.enableTwoStepPVRInit();
			} catch (PVRException e) {
				TestLog.info("PVRException ::" + e.getExceptionID());
			}
		}
		stall(PPMContantFields.WAIT_FOR_EVENT_LIST_ACQUIRE);
	}

	private static void readDroidCfgParam() {
		DroidConfig droidConfig = new DroidConfig();
		try {
			droidConfig.openDroidCfgFile();

			twoStepPVRInit = droidConfig.getInteger("TWO_STEP_PVR_INIT",
					"TWO_STEP_PVR_INIT");
			TestLog.info("twoStepPVRInit :: " + twoStepPVRInit);
		} catch (IOException e) {
			TestLog.info("IOException ::" + e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException ::" + e.getMessageId());
		} finally {
			try {
				droidConfig.closeFile();
			} catch (IOException e) {
				TestLog.info("finally.IOException ::" + e.getMessage());
			}
		}
	}

	public void unInit() {

		TestLog.info("Suite UNINIT");

	}

}
