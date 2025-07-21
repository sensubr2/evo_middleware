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
 *  File Name               :   HEPDrmVod_011_PurchaseForWrongStbId.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.AuthorizationAuxiliaryData;
import com.nds.epg.videoguard.PurchaseActionType;
import com.nds.epg.videoguard.PurchaseAuthorizationStatusUpdateListener;
import com.nds.epg.videoguard.PurchaseAuthorizationStatusEvent;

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

public class HEPDrmVod_011_PurchaseForWrongStbId extends TestCase
 {
	private String className = "HEPDrmVod_011_PurchaseForWrongStbId: ";
	private boolean requestStatus = false;
	public RequestAuthorizationListner listener = null;
	private AuthorizationAuxiliaryData authorizationAuxiliaryData = null;
	private Long[] proprtyValue = new Long[1];
	private Long boxChipId = new Long(0);
	private long requestAuthorizationTag = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		TestLog.info(className + "Inside Init()");
		TestLog
				.info(className + "OfferId   : "
						+ OTTDrmVodSuite.drmHepOfferID1);
		TestLog
				.info(className + "Locator   : "
						+ OTTDrmVodSuite.drmHepLocator1);
		TestLog.info(className + "boxChipId : " + boxChipId);

		try {
			proprtyValue[0] = new Long(OTTDrmVodSuite.drmHepOfferID1);

			authorizationAuxiliaryData = new AuthorizationAuxiliaryData(
					AuthorizationAuxiliaryData.CONTENT_PROPERTY_TYPE_OFFER_ID,
					proprtyValue, boxChipId);

			requestAuthorizationTag = VideoGuardManager.getInstance()
					.requestAuthorization(PurchaseActionType.HEP,
							authorizationAuxiliaryData,
							listener = new RequestAuthorizationListner());
			TestLog
					.info(className
							+ "<<< requestAuthorization Done >>> requestAuthorizationTag:"
							+ requestAuthorizationTag);

			stall(30 * 1000);
			TestLog
					.info(className
							+ "Wait max 30 secs for PurchaseAuthorizationStatusUpdateListener....");

			status = true;
		} catch (VideoGuardException e) {
			TestLog.info(className + "!!!! purchase: VideoGuardException:"
					+ e.getExceptionId());
		}

		return status;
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

			if ((reponseStatus == PurchaseAuthorizationStatusUpdateListener.FAILURE)
					&& (requestAuthorizationTag == requestTag)) {
				TestLog.info(className
						+ "<<< reponseStatus is FAILED, which is expected >>>");
				requestStatus = true;
				stall(0);
			}
		}
	}

	public void execute() {
		try {
			VideoGuardManager.getInstance().cancelAuthorizationRequest(
					requestAuthorizationTag);
		} catch (VideoGuardException e) {
			// requestStatus = false;
			TestLog.info(className + "!!!! VideoGuardException:"
					+ e.getExceptionId());
		}
	}

	public void unInit() {
		TestLog.info(className + "Inside uninit");

		listener = null;
		authorizationAuxiliaryData = null;

		if (requestStatus) {
			TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
			setResult(PASS);
		} else {
			TestLog.info(className
					+ "<<<<< TESTCASE FAILED >>>>> requestStatus:"
					+ requestStatus);
			setResult(FAIL);
		}
	}
}
