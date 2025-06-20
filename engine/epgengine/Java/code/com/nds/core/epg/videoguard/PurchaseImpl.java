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
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.epg.videoguard
 *  File Name           :  PurchaseImpl.java
 *  Author              :  Latish Gianchandani
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.3  $$Author:   latishg  $$Date:   Oct 16 2006 20:16:14  $
 *
 ******************************************************************************/

package com.nds.core.epg.videoguard;
import com.nds.core.epg.appbase.LocatorImpl;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.EntitlementStatus;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseMode;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.videoguard.VideoGuardException;

/**
 * The object of this type is created at the time purchasing a PPV event. This
 * object can be used to get information about the purchase.
 */
public class PurchaseImpl implements Purchase {

	private EventLocator xtvEventLocator = null;

	private Locator locator = null;

	private String price = null;

	private byte[] exPurchaseData = null;

	private long expirationDate;

	private long purchaseDate;

	private long rentDuration;
	
	private long finalExpirationDate;

	private int slotNumber;

	private int CAServiceID;
       
        private int seriesID ;

	private int purchaseType;

	private int viewed;

	private int cancelled;

	private int reported;

	private int xtvLocatorValid;

	private int nvramSlotNumber = INVALID_SLOT_NUMBER;

	private int entitlementType;

	private int entitlementStatus;

	public PurchaseImpl() {
		/* Default Constructor */
	}

	public PurchaseImpl(final int purchaseMode, final PurchaseOption option)
			throws VideoGuardException, InvalidParameterException {

		int jRet = JNI.ERROR;
		if ((option == null)
				|| ((purchaseMode != PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT)
						&& (purchaseMode != PurchaseMode.PURCHASE_FROM_CREDIT_CARD) && (purchaseMode != PurchaseMode.PURCHASE_FROM_BONUS_ACCOUNT))) {
			throw new InvalidParameterException(0);
		}

		this.xtvLocatorValid = JNI.FALSE;
		if (option.getLocator().getType() == Locator.LOCATOR_TYPE_IP_EVENT) {
			this.locator = new IPEventLocatorImpl();
		} else if (option.getLocator().getType() == Locator.LOCATOR_TYPE_GROUP_CONTENT) {
			this.locator = new LocatorImpl();
		} else {
			this.locator = new DVBEventLocatorImpl();
		}
		this.xtvEventLocator = new XTVEventLocatorImpl();
		this.entitlementType = option.getEntitlementType();
		this.entitlementStatus = option.getEntitlmentStatus();
		this.purchaseDate = ((PurchaseOptionImpl) option).getPurchaseDate();
		jRet = natPurchase(purchaseMode, (PurchaseOptionImpl) option, this);
		if (jRet != JNI.OK) {
			throw new VideoGuardException(VideoGuardException.PURCHASING_FAILED);
		}
	}

	public PurchaseImpl(final Locator xtvLocator) throws VideoGuardException,
			InvalidParameterException {
		int ret = JNI.ERROR;
		if (xtvLocator == null) {
			throw new InvalidParameterException(0);
		}
		xtvLocatorValid = JNI.TRUE;
		this.locator = new DVBEventLocatorImpl();
		try {
			this.xtvEventLocator = new XTVEventLocatorImpl(
					(EventLocator) xtvLocator);
		} catch (InvalidLocatorException e) {
			throw new InvalidParameterException(0);
		}
		ret = natGetPurchaseInfo(this);
		if (ret != JNI.OK) {
			throw new VideoGuardException(VideoGuardException.PURCHASING_FAILED);
		}

	}

	public void setPurchaseInfo(final EventLocator xtvLocator)
			throws VideoGuardException {
		this.xtvEventLocator = xtvLocator;
		final int ret = natSetPurchaseInfo(this);
		if (ret != JNI.OK) {
			throw new VideoGuardException(VideoGuardException.PURCHASING_FAILED);
		}
		xtvLocatorValid = JNI.TRUE;
	}

	public int getSlotNumber() {
		return slotNumber;
	}

	public int getNvramSlotNumber() {
		return nvramSlotNumber;
	}

	public String getPriceString() {
		return price;
	}

	public int getCAServiceID() {
		return CAServiceID;
	}

	public long getExpirationDate() {
		return expirationDate;
	}

	public long getPurchaseDate() {
		return purchaseDate;
	}

	public boolean isViewed() {
		return (viewed != 0);
	}

	public boolean isCancelled() {
		return (cancelled != 0);
	}

	public boolean isReported() {
		return (reported != 0);
	}

	public void setPrice(final String price) {
		this.price = price;
	}

	public long getRentDuration() {
		return rentDuration;
	}

	public int getPPVType() {
		return purchaseType;
	}

	public Locator getLocator() {
		if (xtvLocatorValid == JNI.TRUE) {
			return (Locator)this.xtvEventLocator;
		} else {
			return this.locator;
		}
	}

	public EventLocator getEventLocator() {
		if (xtvLocatorValid == JNI.TRUE) {
			return this.xtvEventLocator;
		} else {
			return (EventLocator)this.locator;
		}
	}

	public void setPPVInfoFromPurchaseOption(final int purchaseType,
			final PurchaseOption purchaseOption) {
		this.purchaseType = purchaseType;
		if (purchaseOption != null) {
			final int entitlementStatus = purchaseOption.getEntitlmentStatus();
			if ((entitlementStatus & EntitlementStatus.VIEWED_MASK) == EntitlementStatus.VIEWED_MASK) {
				this.viewed = 1;
			} else {
				this.viewed = 0;
			}
			this.slotNumber = ((PurchaseOptionImpl) purchaseOption)
					.getSlotNumber();
			this.CAServiceID = purchaseOption.getCAServiceID();
			this.price = purchaseOption.getPriceString();
			this.expirationDate = purchaseOption.getExpirationDate();
			this.entitlementType = purchaseOption.getEntitlementType();
			this.entitlementStatus = purchaseOption.getEntitlmentStatus();
			this.purchaseDate = ((PurchaseOptionImpl) purchaseOption).getPurchaseDate();			
			this.finalExpirationDate = purchaseOption.getFinalExpirationDate();
			this.rentDuration = purchaseOption.getRentalDuration();
		} else {
			this.slotNumber = INVALID_SLOT_NUMBER;
		}
	}

	/**
	 * Below method will add the data [that contains Extended purchase Info] in
	 * the ex_purchase_data field of PPV History structure in NVRAM.
	 */
	public void setExPurchaseData(final byte[] data) throws InvalidParameterException {
		if (data != null) {
			this.exPurchaseData = data;
		} else {
			throw new InvalidParameterException(0, "Invalid Ex Purchase Data");
		}
	}
	
	public long getFinalExpirationDate() {
		return finalExpirationDate;
	}

	 private static native int natGetPurchaseInfo(Purchase purchase);

	 private static native int natSetPurchaseInfo(Purchase purchase);

	 private static native int natPurchase(int purchaseMethod,
			PurchaseOptionImpl purchaseOption, PurchaseImpl purchase);

}
