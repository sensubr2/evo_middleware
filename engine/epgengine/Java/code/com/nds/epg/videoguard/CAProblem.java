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
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  CAProblem.java 	     								*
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
 *  $Revision:   1.2  $$Author:   ramarajb  $$Date:   May 16 2006 12:31:50  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.videoguard;

/**
 * The Conditional access system regularly sends CAStatus notifications for the
 * currently being watched program or programs that are scheduled for future. If
 * there is some kind of error related to the viewing or purchase of the
 * program, then this information is sent as error code along with the
 * notification. These error codes are defined in the <code>CAProblem</code>
 * interface. The various error codes or CA problems include user restriction
 * problems, smart card problems, viewing problems and others. It is possible
 * that more than one problem could occur simultaneously for the same event.
 * 
 * <p>
 * The OSD message corresponding to a CAProblem can be retrieved from
 * {@link com.nds.epg.videoguard.VideoGuardManager#getCAMessage(int)}
 * </p>
 * 
 * @see com.nds.epg.videoguard.PurchaseOption#getPurchaseProblem()
 */
public interface CAProblem {

	/**
	 * Constant indicates that the program exceeds the parental rating limit set
	 * by the user.
	 */
	public static final int PARENTAL_LIMIT_EXCEED_MASK = 0x00000001;
	/**
	 * Indicates problem in master slave STB configuration.
	 */
	public static final int NO_AUTH_FROM_MASTER_STB_MASK = 0x00000002;
	/**
	 * Indicates unable to find Master Set top box.
	 */
	public static final int MASTER_STB_NOT_DEFINED_MASK = 0x00000004;
	/**
	 * Indicates purchase failure due to card not being authorized.
	 */
	public static final int CARD_NOT_AUTHORISED_MASK = 0x00000008;
	/**
	 * Indicates card is already chained to a new one, so can no longer be used.
	 */
	public static final int CARD_ALREADY_CHAINED_MASK = 0x00000010;
	/**
	 * Indicates event cannot be viewed due to service being blacked out.
	 */
	public static final int BLACKOUT_ACTIVE_MASK = 0x00000020;
	/**
	 * Indicates card is not paired to STB.
	 */
	public static final int CARD_NOT_PAIRED_MASK = 0x00000040;
	/**
	 * Purchase is not permitted, possibly as there is no call back ability.
	 */
	public static final int NO_IPPV_PURCHASE_ALLOWED_MASK = 0x00000080;
	/**
	 * This is a confirmation warning given to user before the purchased event
	 * starts. This is an optional feature and dependent on the underlying CA
	 * system configuration.
	 */
	public static final int CONSUMMATION_WARNING_MASK = 0x00000100;
	/**
	 * This service is not authorized to be viewed.
	 */
	public static final int SERVICE_NOT_AUTHORISED_MASK = 0x00000200;
	/**
	 * No viewing of this event is allowed, also known as deep freeze.
	 */
	public static final int DEEP_FREEZE_MASK = 0x00000400;
	/**
	 * Indicates event cannot be de-scrambled and hence viewed as power up call
	 * back was not performed.
	 */
	public static final int POWER_UP_CALLBACK_MASK = 0x00000800;
	/**
	 * The price of the purchased event is less than the minimum price.
	 */
	public static final int BELOW_MINIMUM_PRICE_MASK = 0x00001000;
	/**
	 * Event is currently not viewable (waiting for approval).
	 */
	public static final int NOT_VIEWABLE_WAIT_APPROVAL_MASK = 0x00002000;
	/**
	 * Indicates price could not be found.
	 */
	public static final int BAD_PRICING_TABLE_INDEX_MASK = 0x00004000;
	/**
	 * Indicates event is no longer purchaseable.
	 */
	public static final int PURCHASE_WINDOW_CLOSED = 0x00008000;
	/**
	 * Total number of purchases exceeds cumulative spending limit defined for
	 * the card.
	 */
	public static final int CUM_SPEND_LIMIT_EXCEED_MASK = 0x00010000;
	/**
	 * The purchase price exceeds maximum permitted price for a single purchase.
	 */
	public static final int IND_SPEND_LIMIT_EXCEED_MASK = 0x00020000;
	/**
	 * Event cannot be viewed as CA packet is invalid.
	 */
	public static final int INVALID_VIEWING_CA_PACKET_MASK = 0x00040000;

	/**
	 * Indicates there is not enough credit in the smart card to do a purchase.
	 * This mask should be used with purchase problem only to get the purchase problem number.
	 */
	public static final int CREDIT_LIMIT_EXCEEDED_MASK = 0x00080000;

       /**
	 * Indicates final expiration has passed for the event.
	 * This mask should be used with viewing problem only to get the viewing problem number.
	 */
	public static final int FINAL_EXPIRATION_PASSED_MASK = 0x00080000;

	/**
	 * Token Pay Per View feature is not authorised to be used.
	 */
	public static final int TPPV_NOT_AUTHORISED_MASK = 0x00100000;
	/**
	 * Indicates this event cannot be purchased as there are no empty slots for
	 * purchasing PPV events.
	 */
	public static final int ALL_ACCOUNT_SLOTS_FULL_MASK = 0x00200000;
	/**
	 * This is not a relevant purchase option for this event.
	 */
	public static final int NOT_RELEVANT_OPTION_MASK = 0x00400000;
	/**
	 * This customer is not subscribed for Pay-Per-View.
	 */
	public static final int NON_IPPV_SUBSCRIBER_MASK = 0x00800000;
	/**
	 * The subscriber is defined in the SMS but not connected to CSS.
	 */
	public static final int NO_CSS_CONNECTION_MASK = 0x01000000;
	/**
	 * Purchase is not permitted as there is no way to call back the Subscriber
	 * Management System.
	 */
	public static final int NO_CALL_BACK_ABILITY_MASK = 0x02000000;
	/**
	 * Event cannot be viewed or purchased due to invalid ca packet received.
	 */
	public static final int INVALID_CA_PACKET_MASK = 0x04000000;
	/**
	 * Event cannot be purchased as the number of transactions on the card has
	 * exceeded the permissible limit.
	 */
	public static final int PASS_MAX_TRANSACTION_ID = 0x08000000;
	/**
	 * Recording this event is not allowed.
	 */
	public static final int XTV_RECORD_NOT_ALLOWED = 0x10000000;
	/**
	 * Event cannot be purchased as currency information is not currently
	 * available.
	 */
	public static final int CURRENCY_INFO_UNAVAILABLE = 0x20000000;
	/**
	 * Unspecified problem related to credit limit.
	 */
	public static final int UNSPECIFIED_LIMIT_MASK = 0x40000000;
	/**
	 * Unspecified.
	 */
	public static final int UNSPECIFIED_MASK = 0x80000000;

	/**
	 * The final date after which content entitlement expires is not valid.
	 */

	public static final int INVALID_FINAL_EXPIRY_DATE_MASK = 0x00000001;
}
