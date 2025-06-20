/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  PurchaseOption.java	   								*
 *  Author              :  Latish Gianchandani                                 	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:36:04  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

import com.nds.core.util.QRCodeProcessor;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventLocator;

/**
 * <code>PurchaseOption</code> represents the interface used to enquire about
 * the specific details of a purchase option.
 * <p>
 * A broadcaster can offer various type of purchases for the same event
 * according to different scenarios for example: <br>
 * Purchasing the current program only</br> <br>
 * Purchasing a series of episodes</br> <br>
 * Choice of viewing or recording a program, or both</br>
 * </p>
 * The <code>PurchaseOption</code> indicates the price, error code (purchase
 * problem), authorization status, rental duration and other information.
 * <p>
 * This object is obtained from the <code>PurchaseOptionList</code> interface.
 * </p>
 *
 *
 */

public interface PurchaseOption extends QRCodeProcessor {
	
//[FEATURE_ENABLE_QR_CODE_SUPPORT_START]//
	/*
	 * QR code request type for ippv purchase history. This request requires
	 * PurchaseOption object to be passed in Hashtable object. The Hash key should
	 * used is {@link #QR_CODE_REQ_TYPE_PURCHASE_HISTORY_OPPV}
	 */
	public static final int QR_CODE_REQ_TYPE_PURCHASE_HISTORY_IPPV = 0x01;

	/*
	 * QR code request type for oppv purchase history. This request requires
	 * PurchaseOption object to be passed in Hashtable object. The Hash key should
	 * used is {@link #QR_CODE_REQ_TYPE_PURCHASE_HISTORY_OPPV}
	 * {@link com.nds.core.util.QRCodeProcessor#requestQRCode()}
	 */
        public static final int QR_CODE_REQ_TYPE_PURCHASE_HISTORY_OPPV = 0x02;
//[FEATURE_ENABLE_QR_CODE_SUPPORT_END]//
	/**
	 * Get the purchase problem related to this purchase option.
	 *
	 * @deprecated please use new method {@link #getPurchaseProblemArray()}
	 * @see CAProblem
	 * @return int representing the problem associated with the purchase. This
	 *         value can be mapped to problem using CAProblem interface.
	 */
	public int getPurchaseProblem();

	/**
	 * Get the purchase problem Array related to this purchase option.
	 *
	 * @see CAProblem
	 * @return integer representing the CAProblem associated with the purchase.
	 */
	public int[] getPurchaseProblemArray();

	/**
	 * Determine whether the program (Event) associated with this option is
	 * Purchasable.
	 *
	 * @return true if purchasable, false otherwise.
	 */
	public boolean isPurchasable();

	/**
	 * Determine whether the subscriber is authorized to purchase the event.
	 *
	 * @return true if authorized.
	 */
	public boolean isAuthorised();

	/**
	 * Determine whether the event associated with this option is already
	 * purchased
	 *
	 * @return true if purchased, false otherwise.
	 */
	public boolean isAlreadyPurchased();

	/**
	 * Get a string representing the price of the PPV event.
	 *
	 * @return String denoting the price of the event corresponding to the
	 *         Purchase Option.
	 */
	public String getPriceString();

	/**
	 * Get the entitlement type associated with this purchase option. The
	 * entitlement types denote the types associated with the purchase like PPV,
	 * Subscription, XTV rent and others.
	 *
	 * @return integer representing the entitlement type.
	 *
	 * @see com.nds.epg.videoguard.EntitlementType
	 */
	public int getEntitlementType();

	/**
	 * Get the entitlement status associated with this purchase option. The
	 * status denoted the status of the purchase option like viewed, canceled
	 * and others.
	 *
	 * @return integer representing the entitlement status.
	 * @see com.nds.epg.videoguard.EntitlementStatus
	 */
	public int getEntitlmentStatus();

	/**
	 * The blackout feature is used to prevent people from purchasing or
	 * watching events related to their area, for example, a football game in
	 * Manchester might be blacked out for the subscribers living in Manchester
	 * until the game starts, in order to induce them to purchase tickets for
	 * the game.
	 *
	 * This method gets the time of the end of the black out period for the
	 * event.
	 *
	 * @return long representing the time of end of blackout in seconds from
	 *         UTC(January 1 1970) time out.
	 */
	public long getRegionBlackoutEndTime();

	/**
	 * Get the Rent duration for the event associated with this purchase option
	 *
	 * @return long representing the rental duration in milliseconds.
	 */
	public long getRentalDuration();

	/**
	 * Get the component type mask associated with the purchase option.
	 *
	 * @return integer representing the component types associated with purchase
	 *         option.
	 */
	public int getAvailableStreamComponentTypeMask();

	/**
	 * @deprecated this, since this API cannot return Locator, so make use of
	 *             {@link #getLocator()} Get the event locator associated with
	 *             this purchase option
	 *
	 * @return EventLocator of this purchase option.
	 */
	public EventLocator getEventLocator();

	/**
	 * Get the locator associated with this purchase option
	 *
	 * @return <code>Locator</code> of this purchase option.
	 */
	public Locator getLocator();

	/**
	 * Get the CAMessage associated with the purchase problem of this purchase
	 * option
	 *
	 * @return CAMessage
	 * @throws VideoGuardException
	 *             if unable to get the CAMessage
	 * @see CAMessage
	 */
	public CAMessage getPurchaseMessage() throws VideoGuardException;

	/**
	 * To purchase an event associated with this purchase option, the CA
	 * restrictions may be need to be overridden. This API, overrides the CA
	 * restrictions only for this purchase option (and not the entire event).
	 * Only {@link UserRestriction#PARENTAL_SPENDING_LIMIT_MASK} is supported.
	 *
	 * @param userRestrictionsMask
	 *            PARENTAL_SPENDING_LIMIT_MASK
	 * @throws InvalidParameterException
	 *             if the restriction mask is not valid.
	 * @see UserRestrictions
	 */
	public void overrideUserRestrictions(int userRestrictionsMask)
			throws InvalidParameterException;

	/**
	 * This method gets the CA service ID for the purchase event associated with
	 * this purchase option. This info is available only if the PPV type is
	 * MPPV.
	 *
	 * @return CA Service ID.
	 */
	public int getCAServiceID();

	/**
	 * Get the Account ID of the CA subscriber account for the purchase event
	 * associated with this purchase option.
	 *
	 * @return Account Tag
	 * @see com.nds.epg.videoguard.CASubscriberAccountId
	 */
	public abstract int getCASubscriberAccountId();

	/**
	 * Determine if the PPV threshold is exceeded for the purchase event
	 * associated with this purchase option. This can used to give a warning to
	 * the viewer about the threshold being exceeded for purchase.
	 *
	 * @return whether the purchase threshold exceeded.
	 */
	public boolean isThresholdExceeded();

	/**
	 * Determine if the PPV Slots in the smart card, related to maximum number
	 * of events that can be purchased, are almost full with this purchase
	 * option. This can be used to give a warning to the user about the slot
	 * being almost full.
	 *
	 * @return whether the PPV slots are almost full.
	 */
	public boolean isPPVSlotsAlmostFull();

	/**
	 * Get the Expiration date of the PPV event
	 *
	 * @return long expiration date of the PPV event.
	 */
	public long getExpirationDate();

	/**
	 * Get the Entitlement Location for the given PPV Event.
	 *
	 * @return integer indicating Entitlement Location.
	 */
	public abstract int getEntitlementLocation();

	/**
	 * Get final expiration date for the event.
	 *
	 * @return long final expiration date.
	 */
	public long getFinalExpirationDate();

}
