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
 *  File Name           :  CAMessage.java 		     								*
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
 *  $Revision:   1.3  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:35:22  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;


/**
 * The interface <code>CAMessage</code> provides various possible values of the
 * conditional access messages. These messages could be related to event viewing
 * problems, purchase problems, card problems or other user restriction
 * problems. Whenever there is any change in the conditional access
 * configuration or update in subscriber attributes related to conditional
 * access, the corresponding CAMessage is updated.
 * <p>
 * Application can access the CAMessage from
 * {@link com.nds.epg.videoguard.CAStatus#getCAMessage()}
 * </p>
 * 
 */
public interface CAMessage {
	/**
	 * OSD numbers for various OSD (based on N3 along with N2 CA verifier
	 * backward capability)
	 */

	/**
	 * Message to clear the screen.
	 */

	public static final int CLEAR = 0;
	/**
	 * Message to insert the card.
	 */
	public static final int INSERT_CARD = 1;
	/**
	 * Card communication failure.
	 */
	public static final int CARD_INVALID = 2;
	/**
	 * Message indicating service is not authorized.
	 */
	public static final int SERVICE_BLOCKED = 4;
	/**
	 * Invalid packet has been received.
	 */
	public static final int INVALID_VIEWING_CA_PACKET = 5;

	/**
	 * This card is not authorized for viewing.
	 */
	public static final int CARD_NOT_AUTHORISED = 6;
	/**
	 * Indicates hardware failure in conditional access system.
	 */
	public static final int HARDWARE_FAILURE = 7;
	/**
	 * Indicates viewing is not allowed.
	 */
	public static final int VIEWING_NOT_ALLOWED = 8;
	/**
	 * Indicates this service is blacked out.
	 */
	public static final int SERVICE_BLACKED_OUT = 9;
	/**
	 * Indicates this service has expired.
	 */
	public static final int SERVICE_EXPIRED = 10;
	/**
	 * Message indicating security problem (Please call customer service)
	 */
	public static final int SECURITY_PROBLEM = 11;
	/**
	 * There are no empty slots for purchasing PPV events.
	 */
	public static final int NO_ACCOUNT_SLOTS = 12;
	/**
	 * There is not enough credit in the smart card to do a purchase.
	 */
	public static final int INSUFFICIENT_CREDIT = 13;
	/**
	 * This is the wrong card for this STB (Pairing error).
	 */
	public static final int WRONG_VIEWING_CARD = 14;
	/**
	 * Purchase is not permitted as there is no way to call back the Subscriber
	 * Management System.
	 */
	public static final int NO_CALLBACK_ABILITY = 15;
	/**
	 * Old card is chained to new card.
	 */
	public static final int USE_NEW_CARD = 16;
	/**
	 * Event is no longer purchaseable.
	 */
	public static final int END_OF_PURCHASE_WINDOW = 17;
	/**
	 * Pay Per View is not available.
	 */
	public static final int NO_PPV_CAPABILITY = 18;
	/**
	 * non specific.
	 */
	public static final int STANDARD_OSD_19 = 19;
	/**
	 * non specific.
	 */
	public static final int STANDARD_OSD_20 = 20;
	/**
	 * Purchase has failed due to bad IPPV packet.
	 */
	public static final int BAD_IPPV_PACKET = 21;
	/**
	 * "Special" reason bit set in the card.
	 */
	public static final int SPECIAL = 22;
	/**
	 * non specific.
	 */
	public static final int STANDARD_OSD_23 = 23;
	/**
	 * non specific.
	 */
	public static final int STANDARD_OSD_24 = 24;
	/**
	 * Inserted card is not a TV viewing card.
	 */
	public static final int WRONG_CARD_TYPE = 25;
	/**
	 * Preparation of new card in progress. Please wait message.
	 */
	public static final int CHAINING_IN_PROGRESS = 26;
	/**
	 * non specific.
	 */
	public static final int STANDARD_OSD_27 = 27;
	/**
	 * Please wait message. Card is being initialized.
	 */
	public static final int CARD_INITIALISING = 28;
	/**
	 * Unviewable service. Waiting for approval.
	 */
	public static final int WAITING_FOR_APROVAL = 29;
	/**
	 * Token Pay Per View feature is not authorised to be used.
	 */
	public static final int TPPV_NOT_AUTHORISED = 31;
	/**
	 * This is a old viewing card.
	 */
	public static final int OLD_VIEWING_CARD = 32;
	/**
	 * Deep Freeze message from Verifier. So no PPV viewing or purchase is allowed
	 */
	public static final int NO_IPPV_PURCHASE_ALLOWED = 33;
	/**
	 * Final expiration date has passed for the event.
	 */
	public static final int FINAL_EXPIRATION_PASSED = 36;
	
	/**
	 * Message related to HDCP copy protection.
	 */
	public static final int HDCP = 38;
	/**
	 * Message related to Master Slave STB configuration.
	 */
	public static final int NO_MASTER_STB_AUTH = 80;
	/**
	 * Message related to Master Slave STB configuration.
	 */
	public static final int MASTER_STB_NOT_DEFINED = 81;
	/**
	 * The CAS ID of the service is unknown.
	 */
	public static final int UNKNOWN_CA_SYSTEM_ID = 100;
	/**
	 * Parental limit exceeded for the event being viewed. Display Pin Entry
	 * screen.
	 * 
	 * @see com.nds.epg.videoguard.CAProblem#PARENTAL_LIMIT_EXCEED_MASK
	 */
	public static final int PARENTAL_RATING_EXCEEDED = 201;
	/**
	 * Purchase cannot be made as spending limit is exceeded.
	 */
	public static final int SPENDING_LIMIT_EXCEEDED = 202;
	/**
	 * This channel belongs to blocked list and is blocked for viewing unless
	 * pin is entered.
	 */
	public static final int CHANNEL_BLOCKED = 203;
	/**
	 * Message offering purchase for the event.
	 */
	public static final int OFFER_PPV = 204;
	/**
	 * Message offering purchase when event is in free preview state.
	 */
	public static final int OFFER_FREE_PREVIEW = 205;
	/**
	 * Message offering Impulse Subscription Upgrade, of adding more services to
	 * the current subscription.
	 */
	public static final int OFFER_ISU = 206;
	/**
	 * Purchase related details are not available.
	 */
	public static final int NO_PURCHASE_INFO = 207;
	/**
	 * Purchase not possible as cumulative spending limit is exceeded.
	 */
	public static final int CUM_SPENDING_LIMIT_EXCEEDED = 208;
	/**
	 * The final expiry date is the final date after which content entitlement
	 * expires. The date is not valid, i.e., could be already expired.
	 */
	public static final int INVALID_FINAL_EXPIRY_DATE = 209;

	/**
	 * Message indicating Time based AV block.
	 */
	public static final int TIME_BASED_BLOCKED = 210;

	/**
	 * The process of transferring data form old smart card to new one is called
	 * chaining. This message indicates card chaining has been initiated (Please
	 * wait)
	 */
	public static final int CARD_CHAIN_INITIATING = 215;
	/**
	 * Message indicates card chaining in progress (Please wait)
	 */
	public static final int CARD_CHAIN_ONE_MOMENT = 216;
	/**
	 * Message asking to insert the new smart card.
	 */
	public static final int CARD_CHAIN_NEED_NEW_CARD = 217;
	/**
	 * Message asking to insert the old smart card.
	 */
	public static final int CARD_CHAIN_NEED_OLD_CARD = 218;
	/**
	 * Message indicating wrong card is inserted (Please insert new card).
	 */
	public static final int CARD_CHAIN_WRONG_CARD_NEED_NEW = 219;
	/**
	 * Message indicating wrong card is inserted. (Please insert old card).
	 */
	public static final int CARD_CHAIN_WRONG_CARD_NEED_OLD = 220;
	/**
	 * Message indicating card chaining has failed (Please contact customer
	 * service).
	 */
	public static final int CARD_CHAIN_FAILED = 221;
	/**
	 * Message indicating card chaining is successfully completed.
	 */
	public static final int CARD_CHAIN_COMPLETED = 222;
	/**
	 * Message sent by broadcaster for scrolling text OSD.
	 */
	
	public static final int SCROLLING_TEXT_OSD = 252;
	/**
	 * Over air message sent by broadcaster. Could be used to send some
	 * emergency messages or for other purpose.
	 */
	public static final int OVER_AIR_OSD = 253;
	
	

	/**
	 * Unknown message.
	 */
	public static final int UNKNOWN = 255;
	/**
	 * @deprecated Application should look for
	 *             CASystemListener.CA_PERSONAL_BIT_MODIFIED instead of
	 *             CAMessage#CA_PERSONAL_BIT_MODIFIED. Event for Conditional
	 *             Access(CA) modification of personal bit
	 * 
	 * @see com.nds.epg.videoguard.CAMessage#CA_PERSONAL_BIT_MODIFIED
	 **/
	public static final int CA_PERSONAL_BIT_MODIFIED = CASystemListener.CA_PERSONAL_BIT_MODIFIED;

	/**
	 * Gets the CA message number
	 * 
	 * @return one of the various CA message values specified above.
	 */
	public abstract int getNumber();

	/**
	 * Method returns the OSD Text. This is mainly useful if OVER_AIR_OSD is
	 * received : it will read from the verifier system. For others this returns
	 * default text from the Middleware (UI should not use these Texts)
	 * 
	 * @return OSD text message
	 * @throws VideoGuardException
	 *             if unable to retrieve the text or if message number is
	 *             invalid.
	 */
	public abstract String getText() throws VideoGuardException;

	/**
	 * Returns Language Type (character set) of OVER AIR OSD. To see the
	 * Language type please refer {@link com.nds.epg.appbase.DVBString}
	 * 
	 * @return integer specifying the character set of the CA Message text.
	 * @throws VideoGuardException
	 *             if message number is invalid or unable to get the text
	 * 
	 */
	public abstract int getTextLanguageType() throws VideoGuardException;

}
