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
 *  File Name           :  PurchaseStatus.java 		     						*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:36:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * An interface defining the purchase status of events.
 * 
 * @see CAStatusListener
 */
public interface PurchaseStatus {
	/**
	 * Indicates that the notification is for not purchase or the event is not
	 * purchasable.
	 */
	public static final int NONE = 0;

	/**
	 * Indicates that the purchase information is not available.
	 */
	public static final int INFO_NOT_AVAILABLE = 1;

	/**
	 * Indicates that the purchase information is available.
	 */
	public static final int PURCHASE_INFO_AVAILABLE = 2;

	/** Purchase is successful. */
	public static final int STATUS_SUCCESS = 0x00;

	/** Failed to purchase. */
	public static final int STATUS_FAILURE = 0x01;

	/** The purchase success reason is success. */
	public static final int REASON_PURCHASE_SUCCESS = 0x00;

	/** The purchase fail reason is already purchased. */
	public static final int REASON_ALREADY_PURCHASED = 0x01;

	/** The Purchase fail reason is communication error. */
	public static final int REASON_COMMUNICATION_ERROR = 0x10;

	/** The purchase fail reason is invalid packet. */
	public static final int REASON_INVALID_PACKET = 0x11;

	/** The purchase fail reason is bad offer. */
	public static final int REASON_BAD_OFFER = 0x12;

	/** The purchase fail reason is register error. */
	public static final int REASON_REGISTER_ERROR = 0x13;

	/** The purchase fail reason is domain not authorised. */
	public static final int REASON_DOMAIN_NOT_AUTHORISED = 0x14;

	/** The purchase fail reason is insufficient credit. */
	public static final int REASON_INSUFFICIENT_CREDIT = 0x15;

	/** The purchase fail reason is system busy. */
	public static final int REASON_SYSTEM_BUSY = 0x16;

	/** The purchase fail reason is time out. */
	public static final int REASON_TIME_OUT = 0x17;

	/** The purchase fail reason is no card. */
	public static final int REASON_NO_CARD = 0x18;

	/** The purchase fail reason is no EMM. */
	public static final int REASON_NO_EMM = 0x19;

	/** The purchase fail reason is not enough balance */
	public static final int REASON_NOT_ENOUGH_BALANCE = 0x1B;

	/** The purchase fail reason is Credit card expired */
	public static final int REASON_CREDIT_CARD_EXPIRED = 0x1C;

	/** The purchase fail reason is No Cash Balance */
	public static final int REASON_CASH_NO_BALANCE = 0x1D;

	/** The purchase fail reason is Unable to find main product */
	public static final int REASON_UNABLE_TO_FIND_MAIN_PRODUCT = 0x1E;

	/** The purchase fail reason is Unable to find asset in ICC */
	public static final int REASON_ASSET_NOT_FOUND_IN_ICC = 0x1F;

	/** The purchase fail reason is Unable to find event pricing detail */
	public static final int REASON_EVENT_PRICING_DETAIL_NOT_FOUND = 0x20;

	/** The purchase fail reason is Invalid request from HEP server */
	public static final int REASON_INVALID_REQUEST_FROM_HEP_SERVER = 0x21;

	/** The purchase fail reason is Unable to find Smart Card in ICC */
	public static final int REASON_SMART_CARD_NOT_FOUND_IN_ICC = 0x22;

	/** The purchase fail reason is Invalid household */
	public static final int REASON_INVALID_HOUSEHOLD = 0x23;

	/** The purchase fail reason is Unable to find device in ICC */
	public static final int REASON_DEVICE_NOT_FOUND_IN_ICC = 0x24;

	/** The purchase fail reason is Unable to find BoxOffice account */
	public static final int REASON_BOXOFFICE_ACCOUNT_NOT_FOUND = 0x25;

	/** The purchase fail reason is Asset already ordered */
	public static final int REASON_ASSET_ALREADY_ORDERED_BY_CUSTOMER = 0x26;

	/** The purchase fail reason is Exception,Customer configuration issue */
	public static final int REASON_EXCEPTION_CUSTOMER_CONFIGURATION_ISSUE = 0x27;

	/**
	 * Gets the Status.
	 * 
	 * @return the status. The status value be one of
	 *         {@link PurchaseStatus#STATUS_SUCCESS} or
	 *         {@link PurchaseStatus#STATUS_FAILURE}
	 */
	public int getStatus();

	/**
	 * Gets the reason code.
	 * 
	 * @return the reason code. reason code value be one of
	 *         {@link PurchaseStatus#REASON_SUCCESS} or
	 *         {@link PurchaseStatus#REASON_ALREADY_PURCHASED}
	 *         {@link PurchaseStatus#REASON_COMMUNICATION_ERROR} or
	 *         {@link PurchaseStatus#REASON_INVALID_PACKET} or
	 *         {@link PurchaseStatus#REASON_BAD_OFFER} or
	 *         {@link PurchaseStatus#REASON_REGISTER_ERROR} or
	 *         {@link PurchaseStatus#REASON_DOMAIN_NOT_AUTHORISED} or
	 *         {@link PurchaseStatus#REASON_INSUFFICIENT_CREDIT} or
	 *         {@link PurchaseStatus#REASON_SYSTEM_BUSY} or
	 *         {@link PurchaseStatus#REASON_TIME_OUT} or
	 *         {@link PurchaseStatus#REASON_NO_CARD} or
	 *         {@link PurchaseStatus#REASON_NO_EMM}
	 */
	public int getReasonCode();
}