/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTTDrmVod
 *  File Name               :   HEPDrmVod_013_RequestAuthoInvalidParams.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.videoguard.AuthorizationAuxiliaryData;
import com.nds.epg.videoguard.PurchaseAuthorizationStatusEvent;
import com.nds.epg.videoguard.PurchaseAuthorizationStatusUpdateListener;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * 
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 */

public class HEPDrmVod_013_RequestAuthoInvalidParams extends TestCase {
	private String className = "HEPDrmVod_013_RequestAuthoInvalidParams: ";
	private boolean streamStarted = false;
	private boolean resultStatus = false;
	public RequestAuthorizationListner listener = null;
	private AuthorizationAuxiliaryData authorizationAuxiliaryData = null;
	private Long[] proprtyValue = new Long[1];
	private long requestAuthorizationTag = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		TestLog.info(className + "Inside Init()");

		try {
			proprtyValue[0] = new Long(OTTDrmVodSuite.drmHepOfferID1);

			TestLog
					.info(className
							+ "AuthorizationAuxiliaryData() calling for invalid Property Type");

			authorizationAuxiliaryData = new AuthorizationAuxiliaryData(
					OTTDrmVodSuite.INVALID_VALUE, proprtyValue,
					OTTDrmVodSuite.boxChipId);
		} catch (IllegalArgumentException e) {
			TestLog.info(className + "!!!!! IllegalArgumentException:");
			status = true;
		}

		return status;
	}

	public void execute() {
		TestLog.info(className + "Inside execute()");

		try {
			proprtyValue[0] = new Long(OTTDrmVodSuite.drmHepOfferID1);

			authorizationAuxiliaryData = new AuthorizationAuxiliaryData(
					AuthorizationAuxiliaryData.CONTENT_PROPERTY_TYPE_OFFER_ID,
					proprtyValue, OTTDrmVodSuite.boxChipId);

			TestLog
					.info(className
							+ "requestAuthorization() calling for invalid Purchase Action Type");

			requestAuthorizationTag = VideoGuardManager.getInstance()
					.requestAuthorization(OTTDrmVodSuite.INVALID_VALUE,
							authorizationAuxiliaryData,
							listener = new RequestAuthorizationListner());

			TestLog
					.info(className
							+ "<<< requestAuthorization Done >>> requestAuthorizationTag:"
							+ requestAuthorizationTag);
		} catch (IllegalArgumentException e) {
			TestLog.info(className + "!!!!! IllegalArgumentException:");
			resultStatus = true;
		} catch (VideoGuardException e) {
			TestLog.info(className + "!!!! purchase: VideoGuardException:"
					+ e.getExceptionId());
		}
	}

	public class RequestAuthorizationListner implements
			PurchaseAuthorizationStatusUpdateListener {
		public void notifyUpdate(long requestTag, int reponseStatus,
				PurchaseAuthorizationStatusEvent[] statusList) {
			TestLog
					.info(className
							+ "***** GOT PurchaseAuthorizationStatusUpdateListener *****");

			TestLog.info(className + "requestTag	  : " + requestTag);
			TestLog.info(className + "reponseStatus : " + reponseStatus);
		}
	}

	public void unInit() {
		TestLog.info(className + "Inside uninit");

		try {
			VideoGuardManager.getInstance().cancelAuthorizationRequest(
					requestAuthorizationTag);
		} catch (VideoGuardException e) {
			TestLog.info(className + "!!!! VideoGuardException:"
					+ e.getExceptionId());
		}

		listener = null;
		authorizationAuxiliaryData = null;

		if (resultStatus) {
			TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
			setResult(PASS);
		} else {
			TestLog.info(className
					+ "<<<<< TESTCASE FAILED >>>>> streamStarted:"
					+ streamStarted + " resultStatus:" + resultStatus);
			setResult(FAIL);
		}
	}
}
