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
 *  File Name               :   HEPDrmVod_015_PurchseForInvalidParams.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.videoguard.AuthorizationAuxiliaryData;
import com.nds.epg.videoguard.PurchaseActionType;
import com.nds.epg.videoguard.PurchaseAuthorizationStatusEvent;
import com.nds.epg.videoguard.PurchaseAuthorizationStatusUpdateListener;
import com.nds.epg.videoguard.PurchaseAuxiliaryData;
import com.nds.epg.videoguard.PurchaseEvent;
import com.nds.epg.videoguard.PurchaseListener;
import com.nds.epg.videoguard.PurchaseMode;
import com.nds.epg.videoguard.PurchaseStatus;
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

public class HEPDrmVod_015_PurchseForInvalidParams extends TestCase implements
		TimerListener {
	private String className = "HEPDrmVod_015_PurchseForInvalidParams: ";
	private boolean resultStatus = false;
	private TimerManager timerManager = null;
	public RequestAuthorizationListner listener = null;
	private PurchaseAuxiliaryData purchaseAuxiliaryData = null;
	private AuthorizationAuxiliaryData authorizationAuxiliaryData = null;
	private DroidPurchaseListener1 purchaseListener = new DroidPurchaseListener1();
	private Long[] proprtyValue = new Long[1];
	private long requestAuthorizationTag = 0;

	private static final int INVALID_OFFER_ID = 1;
	private static final int INVALID_PURCHASE_MODE = 2;
	private static int nextEvent = INVALID_OFFER_ID;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		TestLog.info(className + "Inside Init()");
		TestLog
				.info(className + "OfferId   : "
						+ OTTDrmVodSuite.drmHepOfferID1);
		TestLog
				.info(className + "Locator   : "
						+ OTTDrmVodSuite.drmHepLocator1);
		TestLog.info(className + "boxChipId : " + OTTDrmVodSuite.boxChipId);

		try {
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered registerTimerListener");

			proprtyValue[0] = new Long(OTTDrmVodSuite.drmHepOfferID1);

			authorizationAuxiliaryData = new AuthorizationAuxiliaryData(
					AuthorizationAuxiliaryData.CONTENT_PROPERTY_TYPE_OFFER_ID,
					proprtyValue, OTTDrmVodSuite.boxChipId);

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
		} catch (InvalidParameterException e) {
			TestLog.info(className + "!!!!! InvalidParameterException:"
					+ e.getMessageId());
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

			if ((reponseStatus == PurchaseAuthorizationStatusUpdateListener.SUCCESS)
					&& (requestAuthorizationTag == requestTag)) {
				int i = 0;
				TestLog.info(className + "reponseStatus : SUCCESS");
				TestLog.info(className
						+ "PurchaseAuthorizationStatusEvent: size:"
						+ statusList.length);

				if (statusList.length > 0) {
					/* Wait for 5 secs before purchase */
					timerManager.setWaitTime(5 * 1000);
				} else
					TestLog.info(className + "!!!!! statusList : "
							+ statusList.length);

				for (i = 0; i < statusList.length; i++) {
					TestLog.info(className
							+ "PurchaseAuthorizationStatusEvent: getId					: "
							+ ((Long) statusList[i].getId()).longValue());
					TestLog
							.info(className
									+ "PurchaseAuthorizationStatusEvent: getAuthorizationStatus: "
									+ statusList[i].getAuthorizationStatus());
					TestLog
							.info(className
									+ "PurchaseAuthorizationStatusEvent: getExpiryDate			: "
									+ statusList[i].getExpiryDate());
				}
			} else {
				TestLog.info(className
						+ "!!!! reponseStatus (OR) requestTag FAILED");
				stall(0);
			}
		}
	}

	public void waitTimeComplete() {
		switch (nextEvent) {
		case INVALID_OFFER_ID: {
			VideoGuardManager.getInstance().addPurchaseListener(
					purchaseListener);
			TestLog.info(className + "Registered addPurchaseListener");

			TestLog.info(className + "inside INVALID_OFFER_ID");
			purchaseAuxiliaryData = VideoGuardManager.getInstance()
					.getPurchaseAuxiliaryData();
			purchaseAuxiliaryData.setOfferID(0);
			purchaseAuxiliaryData.setPurchaseActionType(PurchaseActionType.HEP);
			purchaseAuxiliaryData
					.setPurchaseType(PurchaseAuxiliaryData.PURCHASE_TYPE_DOMAIN);
			purchaseAuxiliaryData
					.setPurchaseEntityType(PurchaseAuxiliaryData.PURCHASE_ENTITY_TYPE_PPV);

			try {
				VideoGuardManager.getInstance().purchase(
						PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT, null,
						purchaseAuxiliaryData, false);

				TestLog
						.info(className
								+ "purchase() API called, Wait max 30 secs for PurchaseListener....");

				stall(30 * 1000);
				nextEvent = INVALID_PURCHASE_MODE;
			} catch (VideoGuardException e) {
				TestLog.info(className + "!!!! purchase: VideoGuardException:"
						+ e.getExceptionId());
			} catch (IllegalArgumentException e) {
				TestLog.info(className + "!!!!! IllegalArgumentException:");
			}
		}
			break;

		case INVALID_PURCHASE_MODE: {
			TestLog.info(className + "inside INVALID_PURCHASE_MODE");

			purchaseAuxiliaryData.setOfferID(OTTDrmVodSuite.drmHepOfferID1);
			purchaseAuxiliaryData.setPurchaseActionType(PurchaseActionType.HEP);
			purchaseAuxiliaryData
					.setPurchaseType(PurchaseAuxiliaryData.PURCHASE_TYPE_DOMAIN);
			purchaseAuxiliaryData
					.setPurchaseEntityType(PurchaseAuxiliaryData.PURCHASE_ENTITY_TYPE_PPV);

			try {
				VideoGuardManager.getInstance().purchase(10, null,
						purchaseAuxiliaryData, false);
			} catch (VideoGuardException e) {
				TestLog.info(className + "!!!! purchase: VideoGuardException:"
						+ e.getExceptionId());
			} catch (IllegalArgumentException e) {
				resultStatus = true;
				stall(0);
				TestLog
						.info(className
								+ "<<< IllegalArgumentException: Which is expected >>>");
			}
		}
			break;
		}
	}

	public class DroidPurchaseListener1 implements PurchaseListener {
		public void notifyPurchaseEvent(PurchaseStatus status,
				PurchaseEvent event) {
			TestLog
					.info(className
							+ "***** GOT PurchaseListener -> notifyPurchaseEvent *****");

			TestLog.info(className + "PurchaseStatus -> getStatus() 		 :"
					+ status.getStatus());
			TestLog.info(className + "PurchaseStatus -> getReasonCode() 	 :"
					+ status.getReasonCode());
			TestLog.info(className + "PurchaseEvent  -> getOfferID() 		 :"
					+ event.getOfferID());
			TestLog.info(className + "PurchaseEvent  -> PurchaseActionType :"
					+ event.getPurchaseActionType());
			TestLog.info(className + "PurchaseEvent  -> isViewed() 		 :"
					+ event.getPurchase().isViewed());
			TestLog.info(className + "PurchaseEvent  -> getLocator() 		 :"
					+ event.getPurchase().getLocator());

			if ((status.getStatus() == PurchaseStatus.STATUS_FAILURE)
					&& (status.getReasonCode() != PurchaseStatus.REASON_PURCHASE_SUCCESS)) {
				TestLog
						.info(className
								+ "<<< PurchaseStatus.STATUS_FAILURE : Which is expected >>>");
				timerManager.setWaitTime(1000);
			} else {
				TestLog.info(className + "!!!! PurchaseListener values FAILED");
				stall(0);
			}
		}
	}

	public void execute() {
		TestLog.info(className + "Inside execute()");
		VideoGuardManager.getInstance()
				.removePurchaseListener(purchaseListener);
		stall(10 * 1000);
	}

	public void unInit() {
		TestLog.info(className + "Inside uninit");

		try {
			timerManager.deRegisterTimerListener(this);
			VideoGuardManager.getInstance().cancelAuthorizationRequest(
					requestAuthorizationTag);
		} catch (VideoGuardException e) {
			TestLog.info(className + "!!!! VideoGuardException:"
					+ e.getExceptionId());
		}

		timerManager = null;
		listener = null;
		purchaseAuxiliaryData = null;
		authorizationAuxiliaryData = null;
		purchaseListener = null;

		if (resultStatus) {
			TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
			setResult(PASS);
		} else {
			TestLog.info(className
					+ "<<<<< TESTCASE FAILED >>>>> resultStatus:"
					+ resultStatus);
			setResult(FAIL);
		}
	}
}
