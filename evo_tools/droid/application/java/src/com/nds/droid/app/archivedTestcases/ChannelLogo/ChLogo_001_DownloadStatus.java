/* ***************************************************************************
 *  Copyright (c) 2014  : CISCO Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  ChannelLogo/Droid
 *  Task/Module Name    :  ChannelLogo
 *  File Name           :  ChLogo_001_DownloadStatus.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ChannelLogo;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.metadata.ImagePropertyID;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataManager;

/**
 * This test-case periodically queries for the channel Logo Feature and waits
 * for the "Download Status" to be "Completed" to set the test-case as PASS.
 * 
 * @author ajayk
 * 
 */
public class ChLogo_001_DownloadStatus extends TestCase implements
		TimerListener {

	private static final String TC = "ChLogo_001_DownloadStatus, ";
	private MetadataManager mManager = null;
	private TimerManager timerManager = null;

	/* Test Variables */
	private boolean validationSuccess = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;

		timerManager = TimerManager.getInstace();
		mManager = MetadataManager.getInstance();
		if ((mManager != null) && (timerManager != null)) {

			try {
				timerManager.registerTimerListener(this);
			} catch (InvalidParameterException e) {
				TestLog.debug(TC
						+ " [init] timerManager InvalidParameterException"
						+ e.getMessageId());
				return false;
			} catch (Exception e) {
				TestLog.debug(TC + " [init] timerManager Exception"
						+ e.getMessage());
				return false;
			}

			TestLog.debug(TC + " [init] TestCase initialized.");
			status = true;
		}

		return status;
	}

	public void execute() {

		validationSuccess = validateChannelLogoDownLoadStatus();
		if (validationSuccess == false) {
			// Periodically validate channel logo until successful
			TestLog.debug(TC
					+ " [execute] channel logo download not complete. Wait and check again. Setting maximum wait time for "
					+ (Constants.WAIT_TIME_15_MIN / (1000 * 60)) + " minutes");
			timerManager.setWaitTime(Constants.WAIT_TIME_5_MIN);
			// Stalling for 15 min - Max time required to download all
			// is(15 min)

			stall(Constants.WAIT_TIME_15_MIN);
		} else {
			// Download validated. Proceed to termination.
			TestLog.debug(TC + " [execute] Channel Logo  validation successful");
		}

	}

	public void unInit() {

		if (timerManager != null) {
			timerManager.deRegisterTimerListener(this);
		}
		timerManager = null;

		// Test-Case passes if Channel logo download is successful
		if (validationSuccess) {
			TestLog.debug(TC + " [unInit] Test case PASS");
			setResult(PASS);
		} else {
			TestLog.debug(TC + " [unInit] Test case FAIL");
			setResult(FAIL);
		}
	}

	private boolean validateChannelLogoDownLoadStatus() {

		int status = 0;
		try {
			TestLog.debug(TC
					+ " validateChannelLogoDownLoadStatus is called at "
					+ EPGTime.getMinute(EPGTime.getUTCCurrentTime()) + " min");
			status = mManager.getDatabaseLoadStatus(
					MetadataManager.CONTENT_TYPE_IMAGE,
					ImagePropertyID.CHANNEL_LOGO);

		} catch (IllegalArgumentException e) {
			TestLog.debug(TC
					+ " [validateChannelLogoDownLoadStatus] IllegalArgumentException "
					+ e.getMessage());
			e.printStackTrace();
		} catch (FeatureNotSupportedException e) {
			TestLog.debug(TC
					+ " [validateChannelLogoDownLoadStatus] FeatureNotSupportedException "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			TestLog.info(TC
					+ " [validateChannelLogoDownLoadStatus] MetadataException "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.debug(TC + " IN validateChannelLogoDownLoadStatus status = "
				+ status);
		if (status == MetadataManager.DATABASE_LOADED) {
			return true;
		} else {
			return false;
		}
	}

	public void waitTimeComplete() {
		TestLog.debug(TC + " waitTimeComplete is called ");
		validationSuccess = validateChannelLogoDownLoadStatus();
		if (!validationSuccess) {
			// Wait for sometime and check again
			TestLog.debug(TC
					+ " [waitTimeComplete] Channel Logo download status Validation failed! Wait and retry again.");
			timerManager.setWaitTime(Constants.WAIT_TIME_5_MIN);
		} else {
			// Execution complete. Proceed to termination
			TestLog.debug(TC
					+ " [waitTimeComplete] Channel Logo download status Validation successful No need to wait again ");
			stall(0);
		}
	}
}
