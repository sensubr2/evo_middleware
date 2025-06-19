/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine 4.0
 *  Task/Module Name    :  com.nds.core.epg.videoguard
 *  File Name           :  PurchaseOptionImpl.java
 *  Author              :  Latish Gianchandani
 *  Originated          :  16 June 2006.
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.4  $$Author:   latishg  $$Date:   Oct 16 2006 20:13:06  $
 *
 ******************************************************************************/

package com.nds.core.epg.videoguard;

import com.nds.core.daVinci.Canvas;

//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
import com.nds.core.util.QRCodeEvent;
import com.nds.core.util.QRCodeException;
import com.nds.core.util.QRCodeResponseListener;
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAProblem;
import com.nds.epg.videoguard.EntitlementStatus;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * <code>PurchasOptionImpl</code> represents the class used to enquire about
 * the specific details of a purchase option.
 */

public class PurchaseOptionImpl implements PurchaseOption {

	private Locator locator;

	private int[] purchaseProblem;

	private String price;

	private long endOfBlackout;

	private long rentDuration;

	private long expirationDate;

	private long finalExpirationDate;

	private long purchaseDate;

	private int index;

	private int entitlementType;

	private int entitlementStatus;

	private int componentTypes;

	private int optionID;

	private int CAServiceID;

	private int accountTag;

	private int entitlementSlotNumber;

	private int entitlementLocation;

	private int purchaseType;

	private int thresholdExceeded;

	private int ppvSlotsAlmostFull;

	private int overridden;

	private int purchaseSlotNumber = Purchase.INVALID_SLOT_NUMBER;

	private static final byte CA_MAX_PURCHASE_PROBLEM_LENGTH = 0x0004;
	
	public PurchaseOptionImpl() {
		purchaseProblem = new int[CA_MAX_PURCHASE_PROBLEM_LENGTH];
	}

	public PurchaseOptionImpl(final Locator locator, final int index)
			throws VideoGuardException, InvalidParameterException {
		if (locator == null) {
			throw new InvalidParameterException(0);
		}

		int ret = JNI.ERROR;
		this.locator = locator;
		this.index = index;
		purchaseProblem = new int[CA_MAX_PURCHASE_PROBLEM_LENGTH];

		ret = natGetPurchaseOption(this);

		if (ret != JNI.OK) {
			throw new VideoGuardException(
					VideoGuardException.PURCHASE_OPTION_UNAVAILABLE);
		}

	}

	public int getPurchaseProblem() {
		return this.purchaseProblem[0];
	}

	public int[] getPurchaseProblemArray() {
		return this.purchaseProblem;
	}

	public boolean isPurchasable() {
		if ((entitlementStatus & EntitlementStatus.PURCHASE_POSSIBLE_MASK) == EntitlementStatus.PURCHASE_POSSIBLE_MASK) {
			return true;
		}

		return false;
	}

	public boolean isAuthorised() {
		if ((entitlementStatus & EntitlementStatus.AUTHORISED_MASK) == EntitlementStatus.AUTHORISED_MASK) {
			return true;
		}

		return false;
	}

	public boolean isAlreadyPurchased() {
		if (((entitlementStatus & EntitlementStatus.AUTHORISED_MASK) == EntitlementStatus.AUTHORISED_MASK)
				&& (((entitlementStatus & EntitlementStatus.PURCHASED_FOR_VIEWING_MASK) == EntitlementStatus.PURCHASED_FOR_VIEWING_MASK) || ((entitlementStatus & EntitlementStatus.PURCHASED_FOR_TAPING_MASK) == EntitlementStatus.PURCHASED_FOR_TAPING_MASK))) {
			return true;
		}

		return false;
	}

	public String getPriceString() {
		return this.price;
	}

	public int getEntitlementType() {
		return this.entitlementType;
	}

	public int getEntitlmentStatus() {
		return this.entitlementStatus;
	}

	public long getRegionBlackoutEndTime() {
		return this.endOfBlackout;
	}

	public long getRentalDuration() {
		return this.rentDuration;
	}

	public int getAvailableStreamComponentTypeMask() {
		return this.componentTypes;
	}

	public EventLocator getEventLocator() {
		return (EventLocator)this.locator;
	}

	public CAMessage getPurchaseMessage() throws VideoGuardException {
		final CAMessage message = VideoGuardManager.getInstance().getCAMessage(
				this.purchaseProblem);
		return message;
	}

	public void overrideUserRestrictions(final int restrictions)
			throws InvalidParameterException {

		if ((restrictions & UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK) == UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK) {
			this.overridden = (byte) JNI.TRUE;

			purchaseProblem[0] &= ~(CAProblem.PARENTAL_LIMIT_EXCEED_MASK
							| CAProblem.IND_SPEND_LIMIT_EXCEED_MASK | CAProblem.CUM_SPEND_LIMIT_EXCEED_MASK);
		} else {
			throw new InvalidParameterException(0);
		}
	}

	public boolean allUserCARestrictionsOverridden() {
		if (this.overridden == JNI.TRUE) {
			return true;
		}
		return false;
	}

	public int getCAServiceID() {
		return this.CAServiceID;
	}

	public int getCASubscriberAccountId() {
		return this.accountTag;
	}

	public boolean isThresholdExceeded() {
		if (this.thresholdExceeded == JNI.TRUE) {
			return true;
		}
		return false;
	}

	public boolean isPPVSlotsAlmostFull() {
		if (this.ppvSlotsAlmostFull == JNI.TRUE) {
			return true;
		}
		return false;
	}

	public long getExpirationDate() {
		return this.expirationDate;
	}

	public int getEntitlementLocation() {
		return this.entitlementLocation;
	}

	public int getPPVType() throws VideoGuardException {
		return this.purchaseType;
	}

	public int getSlotNumber() {
		return this.purchaseSlotNumber;
	}

	protected long getPurchaseDate() {
		return this.purchaseDate;
	}

    public long getFinalExpirationDate() {
        return this.finalExpirationDate;
    }
    
	private static native int natGetPurchaseOption(
			PurchaseOptionImpl optionImpl);

	public Locator getLocator() {
		return this.locator;
	}



	//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
	public void requestQRCode(final int requestType, final Object userData,
			final QRCodeResponseListener listener) throws QRCodeException {

		if ((listener == null)
				|| ((requestType != PurchaseOption.QR_CODE_REQ_TYPE_PURCHASE_HISTORY_IPPV)
				&& (requestType != PurchaseOption.QR_CODE_REQ_TYPE_PURCHASE_HISTORY_OPPV))) {
                    throw new IllegalArgumentException();
		}
		if (JNI.ERROR == natRequestQRCode(requestType, this)) {
			throw new QRCodeException(QRCodeException.REQUEST_FAILED);
		}
		new PrivateQRCodeResponseHandler(listener);
	}

	private class PrivateQRCodeResponseHandler {
		private QRCodeResponseListener responseListener;

		/*
		 * QRCodeResponse() should be first method of this class.
		 */
		private void qrCodeResponse(final int status, final int requestType) {
			QRCodeEvent event = null;
			Canvas qrCodeCanvas = null;
			final int dummyCoordinate = 0;
			final int dummyHightWidth = 10;

			if (status == QRCodeEvent.SUCCESS) {
				qrCodeCanvas = new Canvas("DYNAMIC_MEMORY", dummyCoordinate,
						dummyCoordinate, dummyHightWidth, dummyHightWidth);

				if (JNI.OK == natGetNativeCanvasReference(qrCodeCanvas)) {
					event = new QRCodeEventImpl(status, requestType,
							qrCodeCanvas);
				} else {
					event = new QRCodeEventImpl(QRCodeEvent.FAILURE,
							requestType);
				}
			} else {
				event = new QRCodeEventImpl(status, requestType);
			}

			responseListener.onQRCodeResponse(event);
		}

		protected PrivateQRCodeResponseHandler(final QRCodeResponseListener listener) {
			responseListener = listener;
			natAddQRCodeListener(this);
		}
	}

	private static native int natRequestQRCode(int requestType, PurchaseOptionImpl purchaseOption);

	private static native void natAddQRCodeListener(
			PrivateQRCodeResponseHandler listener);

	private static native int natGetNativeCanvasReference(Canvas qrCodeCanvas);

//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//
	
}
