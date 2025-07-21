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
 *  File Name               :   HEPDrmVod_007_ZapHepNFreeContents.java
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
import com.nds.epg.appbase.Locator;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.videoguard.AuthorizationAuxiliaryData;
import com.nds.epg.videoguard.ContentEncryptionScheme;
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

public class HEPDrmVod_007_ZapHepNFreeContents extends TestCase implements StreamStateListener, TimerListener
{
	private String className = "HEPDrmVod_007_ZapHepNFreeContents: ";
	private boolean resultStatus = false;
	private PlaybackConfig playBackConfig = null;
	private TimerManager timerManager = null;
	public RequestAuthorizationListner listener = null;
	private PurchaseAuxiliaryData purchaseAuxiliaryData = null;
	private AuthorizationAuxiliaryData authorizationAuxiliaryData = null;
	private DroidPurchaseListener2 purchaseListener = new DroidPurchaseListener2();
	private Long[] proprtyValue = new Long[2];
	private long requestAuthorizationTag = 0;

	private static final int DO_PURCHASE1 = 1;
	private static final int DO_PURCHASE2 = 2;
	private static final int PLAY_HEPDRM_VOD1 = 3;
	private static final int PLAY_HEPDRM_VOD2 = 4;
	private static final int PLAY_HEPDRM_VOD3 = 5;
	private static final int PLAY_HEPDRM_VOD4 = 6;
	private static final int PLAY_FREEDRM_VOD = 7;
	private static final int PLAY_NONDRM_VOD = 8;
	private static final int EXIT = 9;
	private int event = DO_PURCHASE1;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		TestLog.info(className + "Inside Init()");
		TestLog.info(className + "boxChipId 		: " + OTTDrmVodSuite.boxChipId);
		TestLog.info(className + "drmHepOfferID1  : "
				+ OTTDrmVodSuite.drmHepOfferID1);
		TestLog.info(className + "drmHepLocator1  : "
				+ OTTDrmVodSuite.drmHepLocator1);
		TestLog.info(className + "drmHepOfferID2  : "
				+ OTTDrmVodSuite.drmHepOfferID2);
		TestLog.info(className + "drmHepLocator2  : "
				+ OTTDrmVodSuite.drmHepLocator2);
		TestLog.info(className + "drmfreeOfferID1 : "
				+ OTTDrmVodSuite.drmfreeOfferID1);
		TestLog.info(className + "drmfreeLocator1 : "
				+ OTTDrmVodSuite.drmfreeLocator1);
		TestLog.info(className + "nonDrmOfferID1  : "
				+ OTTDrmVodSuite.nonDrmOfferID1);
		TestLog.info(className + "nonDrmLocator1  : "
				+ OTTDrmVodSuite.nonDrmLocator1);

		try {
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered registerTimerListener");

			StreamManager.getInstance().registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			proprtyValue[0] = new Long(OTTDrmVodSuite.drmHepOfferID1);
			proprtyValue[1] = new Long(OTTDrmVodSuite.drmHepOfferID2);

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
		switch (event) {
		case DO_PURCHASE1: {
			VideoGuardManager.getInstance().addPurchaseListener(
					purchaseListener);
			TestLog.info(className + "Registered addPurchaseListener");

			doPurchase(OTTDrmVodSuite.drmHepOfferID1);
			event = DO_PURCHASE2;
		}
			break;

		case DO_PURCHASE2: {
			doPurchase(OTTDrmVodSuite.drmHepOfferID2);
			event = PLAY_HEPDRM_VOD1;
		}
			break;

		case PLAY_HEPDRM_VOD1: {
			playPurchasedVodAsset(OTTDrmVodSuite.drmHepOfferID1,
					OTTDrmVodSuite.drmHepLocator1,
					ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_DRM);
			event = PLAY_FREEDRM_VOD;
		}
			break;

		case PLAY_FREEDRM_VOD: {
			playPurchasedVodAsset(OTTDrmVodSuite.drmfreeOfferID1,
					OTTDrmVodSuite.drmfreeLocator1,
					ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_DRM);
			event = PLAY_HEPDRM_VOD2;
		}
			break;

		case PLAY_HEPDRM_VOD2: {
			playPurchasedVodAsset(OTTDrmVodSuite.drmHepOfferID2,
					OTTDrmVodSuite.drmHepLocator2,
					ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_DRM);
			event = PLAY_HEPDRM_VOD3;
		}
			break;

		case PLAY_HEPDRM_VOD3: {
			playPurchasedVodAsset(OTTDrmVodSuite.drmHepOfferID1,
					OTTDrmVodSuite.drmHepLocator1,
					ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_DRM);
			event = PLAY_NONDRM_VOD;
		}
			break;

		case PLAY_NONDRM_VOD: {
			playPurchasedVodAsset(OTTDrmVodSuite.nonDrmOfferID1,
					OTTDrmVodSuite.nonDrmLocator1,
					ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE);
			event = PLAY_HEPDRM_VOD4;
		}
			break;

		case PLAY_HEPDRM_VOD4: {
			playPurchasedVodAsset(OTTDrmVodSuite.drmHepOfferID1,
					OTTDrmVodSuite.drmHepLocator1,
					ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_DRM);
			event = EXIT;
		}
			break;

		case EXIT: {
			resultStatus = true;
		}
			break;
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

	public class DroidPurchaseListener2 implements PurchaseListener {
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
				timerManager.setWaitTime(5 * 1000);
			} else {
				TestLog.info(className + "!!!! PurchaseListener values FAILED");
				stall(0);
			}
		}
	}

	private void playPurchasedVodAsset(long offerId, Locator locator,
			int encryptionScheme) {
		playBackConfig = PlaybackConfig.getPlaybackConfig();
		playBackConfig.setOfferId(offerId);
		playBackConfig.setSpeed(100);
		playBackConfig.setContentEncryptionScheme(encryptionScheme);

		try {
			TestLog.info(className + "playback API called");
			StreamManager.getInstance().playback(locator, playBackConfig);
			stall(30 * 1000);
		} catch (InvalidParameterException e) {
			TestLog.info(className + "!!!!! InvalidParameterException:"
					+ e.getMessageId());
		} catch (StreamException e) {
			TestLog.info(className + "!!!!! StreamException:"
					+ e.getMessageId());
		}
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info(className
				+ "***** streamStateChanged notification recieved *****");
		TestLog.info(className + "StreamType:" + streamType + " and NewState:"
				+ newState);

		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.PLAYBACK)) {
			TestLog.info(className + "STREAM_STARTED");
			TestLog.info(className + "Stream is palying for 30 secs ........");

			stall(20 * 1000);
			timerManager.setWaitTime(15 * 1000);
		}

		if (newState == StreamStateListener.STREAM_STOPPED) {
			TestLog.info(className + "STREAM_STOPPED");
		}
	}

	public void execute() {
		TestLog.info(className + "Inside execute()");

		try {
			VideoGuardManager.getInstance().removePurchaseListener(
					purchaseListener);
			StreamManager.getInstance().getStream().stop();
			TestLog.info(className + "stream stop API Called");
		} catch (StreamException e) {
			TestLog.info(className + "!!!!! StreamException:"
					+ e.getMessageId());
		}

		stall(OTTDrmVodSuite.STALL_30_SECS);
	}

	public void unInit() {
		TestLog.info(className + "Inside uninit");

		try {
			StreamManager.getInstance().deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			timerManager.deRegisterTimerListener(this);
			VideoGuardManager.getInstance().cancelAuthorizationRequest(
					requestAuthorizationTag);
		} catch (InvalidParameterException e) {
			TestLog.info(className + "!!!!! InvalidParameterException:"
					+ e.getMessage() + " :" + e.getMessageId());
		} catch (VideoGuardException e) {
			TestLog.info(className + "!!!! VideoGuardException:"
					+ e.getExceptionId());
		}

		playBackConfig = null;
		timerManager = null;
		listener = null;
		purchaseAuxiliaryData = null;
		authorizationAuxiliaryData = null;
		purchaseListener = null;

		if (resultStatus) {
			TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
			setResult(PASS);
		} else {
			TestLog.info(className + "<<<<< TESTCASE FAILED >>>>>");
			setResult(FAIL);
		}
	}
}

