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
 *  File Name               :   HEPDrmVod_004_PurchaseContentAlreadyPurchased.java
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

public class HEPDrmVod_004_PurchaseContentAlreadyPurchased extends TestCase implements TimerListener
 {
	private String className = "HEPDrmVod_004_PurchaseContentAlreadyPurchased: ";
	private boolean authorizationStatus = false;
	private boolean resultStatus = false;
	private TimerManager timerManager = null;
	private RequestAuthorizationListner listener = new RequestAuthorizationListner();
	private PurchaseAuxiliaryData purchaseAuxiliaryData = null;
	private AuthorizationAuxiliaryData authorizationAuxiliaryData = null;
	private DroidPurchaseListener purchaseListener = new DroidPurchaseListener();
	private Long[] proprtyValue = new Long[1];
	private long requestAuthorizationTag = 0;

	private static final int START_FIRST_PURCHASE_REQ = 1;
	private static final int DO_FIRST_PURCHASE = 2;
	private static final int START_SECOND_PURCHASE_REQ = 3;
	private static final int DO_SECOND_PURCHASE = 4;
	private static final int EXIT = 5;
	private int event = START_FIRST_PURCHASE_REQ;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		TestLog.info(className + "Inside Init()");
		TestLog.info(className + "drmHepOfferID1  : "
				+ OTTDrmVodSuite.drmHepOfferID1);
		TestLog.info(className + "drmHepLocator1  : "
				+ OTTDrmVodSuite.drmHepLocator1);
		TestLog.info(className + "boxChipId 	  : " + OTTDrmVodSuite.boxChipId);

		try {
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered registerTimerListener");

			proprtyValue[0] = new Long(OTTDrmVodSuite.drmHepOfferID1);

			authorizationAuxiliaryData = new AuthorizationAuxiliaryData(
					AuthorizationAuxiliaryData.CONTENT_PROPERTY_TYPE_OFFER_ID,
					proprtyValue, OTTDrmVodSuite.boxChipId);

			stall(20 * 1000);
			timerManager.setWaitTime(5 * 1000);
			status = true;
		} catch (InvalidParameterException e) {
			TestLog.info(className + "!!!!! InvalidParameterException:"
					+ e.getMessageId());
		}

		return status;
	}

	public void waitTimeComplete() {
		switch (event) {
		case START_FIRST_PURCHASE_REQ: {
			doPurchaseRequest();
			event = DO_FIRST_PURCHASE;
		}
			break;

		case DO_FIRST_PURCHASE: {
			VideoGuardManager.getInstance().addPurchaseListener(
					purchaseListener);
			TestLog.info(className + "Registered addPurchaseListener");

			doPurchase(OTTDrmVodSuite.drmHepOfferID1);
			event = START_SECOND_PURCHASE_REQ;
		}
			break;

		case START_SECOND_PURCHASE_REQ: {
			doPurchaseRequest();
			event = DO_SECOND_PURCHASE;
		}
			break;

		case DO_SECOND_PURCHASE: {
			VideoGuardManager.getInstance().addPurchaseListener(
					purchaseListener);
			TestLog.info(className + "Registered addPurchaseListener");

			doPurchase(OTTDrmVodSuite.drmHepOfferID1);
			event = EXIT;
		}
			break;

		case EXIT: {
			resultStatus = true;
			stall(0);
		}
			break;
		}
	}

	private void doPurchaseRequest() {
		try {
			requestAuthorizationTag = VideoGuardManager.getInstance()
					.requestAuthorization(PurchaseActionType.HEP,
							authorizationAuxiliaryData, listener);
			TestLog
					.info(className
							+ "<<< requestAuthorization Done >>> requestAuthorizationTag:"
							+ requestAuthorizationTag);

			stall(30 * 1000);
			TestLog
					.info(className
							+ "Wait max 30 secs for PurchaseAuthorizationStatusUpdateListener....");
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

					if (statusList[i].getAuthorizationStatus() == PurchaseAuthorizationStatusEvent.CONTENT_AUTHORIZATION_STATUS_AUTHORIZED) {
						TestLog
								.info(className
										+ "CONTENT ALREADY AUTHORISED, which is expected");
						authorizationStatus = true;
					}
				}
			} else {
				TestLog.info(className
						+ "!!!! reponseStatus (OR) requestTag FAILED");
				stall(0);
			}
		}
	}

	private void doPurchase(long offerId) {
		purchaseAuxiliaryData = VideoGuardManager.getInstance()
				.getPurchaseAuxiliaryData();
		purchaseAuxiliaryData.setOfferID(offerId);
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
		} catch (VideoGuardException e) {
			TestLog.info(className + "!!!! purchase: VideoGuardException:"
					+ e.getExceptionId());
		}
	}

	public class DroidPurchaseListener implements PurchaseListener {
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
					+ event.getOfferID()
					+ " purchaseAuxiliaryData.getOfferID():"
					+ purchaseAuxiliaryData.getOfferID());
			TestLog.info(className + "PurchaseEvent  -> PurchaseActionType :"
					+ event.getPurchaseActionType());
			TestLog.info(className + "PurchaseEvent  -> isViewed() 		 :"
					+ event.getPurchase().isViewed());
			TestLog.info(className + "PurchaseEvent  -> getLocator() 		 :"
					+ event.getPurchase().getLocator());

			if ((status.getStatus() == PurchaseStatus.STATUS_SUCCESS)
					&& (status.getReasonCode() == PurchaseStatus.REASON_PURCHASE_SUCCESS)
					&& (event.getOfferID() == purchaseAuxiliaryData
							.getOfferID())
					&& (event.getPurchaseActionType() == PurchaseActionType.HEP)) {
				VideoGuardManager.getInstance().removePurchaseListener(
						purchaseListener);
				timerManager.setWaitTime(10 * 1000);
			} else {
				TestLog.info(className + "!!!! PurchaseListener values FAILED");
				stall(0);
			}
		}
	}

	public void execute() {
		TestLog.info(className + "Inside execute()");

		try {
			timerManager.deRegisterTimerListener(this);
			VideoGuardManager.getInstance().cancelAuthorizationRequest(
					requestAuthorizationTag);
			stall(10 * 1000);
		} catch (VideoGuardException e) {
			TestLog.info(className + "!!!! VideoGuardException:"
					+ e.getExceptionId());
		}
	}

	public void unInit() {
		TestLog.info(className + "Inside uninit");

		timerManager = null;
		listener = null;
		purchaseAuxiliaryData = null;
		authorizationAuxiliaryData = null;
		purchaseListener = null;

		if (resultStatus && authorizationStatus) {
			TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
			setResult(PASS);
		} else {
			TestLog.info(className
					+ "<<<<< TESTCASE FAILED >>>>> authorizationStatus:"
					+ authorizationStatus + " resultStatus:" + resultStatus);
			setResult(FAIL);
		}
	}
}

