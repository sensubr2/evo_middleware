/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.videoguard                               *
 *  File Name           :  VideoGuardMessage.java                               *
 *  Author              :  Bharathi S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with various VideoGuardMessage     *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *******************************************************************************/

package com.nds.epg.videoguard;

/**
 * The interface <code>VideoGuardMessage</code> provides various possible values
 * of the conditional access messages. These messages could be related to event
 * viewing problems, purchase problems, card problems, sac problems or other
 * user restriction problems. Whenever there is any change in the conditional
 * access configuration or update in subscriber attributes related to
 * conditional access, the corresponding VideoGuardMessage is updated.
 * <p>
 * Application can access the VideoGuardMessage from
 * {@link com.nds.epg.videoguard.VideoGuardStatusEvent#getMessage()}
 * {@link com.nds.epg.playercontext.CADRMStatusEvent#getMessage()}
 * </p>
 *
 */
public interface VideoGuardMessage {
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
	 * Final expiration date has passed for the event.
	 */
	public static final int FINAL_EXPIRATION_PASSED = 36;

	/**
	 * Message related to HDCP copy protection.
	 */
	public static final int HDCP = 38;
	/**
	 * VGS OSD - viewing unavailable due to VEMM.
	 */
	public static final int VGS_NO_MATCHING_VEMM = 50;
	/**
	 * VGS OSD - viewing unavailable due to DNS.
	 */
	public static final int VGS_DNS_ERROR = 53;
	/**
	 * VGS OSD - viewing unavailable due to DHCP.
	 */
	public static final int VGS_DHCP_ERROR = 54;
	/**
	 * VGS OSD - viewing unavailable due to Hardware.
	 */
	public static final int VGS_HW_ERROR = 55;
	/**
	 * VGS OSD - viewing unavailable due to registration.
	 */
	public static final int VGS_FIRST_REG_ERROR = 56;
	/**
	 * VGS OSD - viewing unavailable due to registration.
	 */
	public static final int VGS_SECOND_REG_ERROR = 57;
	/**
	 * VGS OSD - viewing unavailable due to data.
	 */
	public static final int VGS_SENDING_DATA_ERROR = 58;
	/**
	 * VGS OSD - viewing unavailable due to STB.
	 */
	public static final int VGS_UNKNOWN_STB_ERROR = 59;
	/**
	 * VGS OSD - viewing unavailable due to unknown reasons.
	 */
	public static final int VGS_UNKNOWN_ERROR = 60;
	/**
	 * VGS OSD - viewing unavailable due to headend.
	 */
	public static final int VGS_FROM_HEADEND_ERROR = 61;
	/**
	 * VGS OSD - viewing unavailable due to inactive public ID
	 */
	public static final int VGS_PUBID_NOT_ACTIVE_IN_EMMG = 62;
	/**
	 * VGS OSD - viewing unavailable due to invalid dnonce
	 */
	public static final int VGS_INVALID_DNONCE = 63;
	/**
	 * VGS OSD - viewing unavailable due to communication error
	 */
	public static final int VGS_EMMG_COMM_ERROR = 64;
	/**
	 * VGS OSD - viewing unavailable due to no vgs server
	 */
	public static final int VGS_NO_VGS_SERVER = 65;
	/**
	 * VGS OSD - viewing unavailable due to VGS server
	 */
	public static final int VGS_ERROR_IN_VGS_SERVER = 66;
	/**
	 * VGS OSD - viewing unavailable due to invalid request form
	 */
	public static final int VGS_INVALID_REQUEST_FORM = 67;
	/**
	 * VGS OSD - viewing unavailable due to bad signature
	 */
	public static final int VGS_BAD_SIGNATURE = 68;
	/**
	 * VGS OSD - viewing unavailable due to non existence of public ID
	 */
	public static final int VGS_PUBID_NOT_EXIST_IN_VGS = 69;
	/**
	 * VGS OSD - viewing unavailable due to VECM
	 */
	public static final int VGS_NO_MATCHING_VECM = 71;
	/**
	 * VGS OSD - viewing unavailable due to heartbeat problems.
	 */
	public static final int VGS_NO_HEARTBEAT = 72;
	/**
	 * VGS OSD - viewing unavailable due to heartbeat problems.
	 */
	public static final int VGS_NO_DATA = 73;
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
	 * Over air message sent by broadcaster. Could be used to send some
	 * emergency messages or for other purpose.
	 */
	 public static final int SCROLLING_TEXT_OSD = 252;

	/**
	 * Over air message sent by broadcaster. Could be used to send some
	 * emergency messages or for other purpose.
	 */
	public static final int OVER_AIR_OSD = 253;
	/**
	 * License Error: Localization is not allowed because security device is not
	 * present
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED = 301;
	/**
	 * License Error: Service unauthorized
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED = 302;
	/**
	 * License Error: Content entitlement has expired
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED = 303;
	/**
	 * License Error: Secure VG DRM server communication is required in order to
	 * perform this operation. But the session object is either not set or not
	 * properly set up for this.
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED = 304;
	/**
	 * License Error: Server communication can't be performed, due to connection
	 * problem.
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_COM_ERROR = 305;
	/**
	 * License Error: Server can't respond to request, due to internal error.
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_SERVER_ERROR = 306;
	/**
	 * License Error: CA system used for protection of the input content does
	 * not allow content descrambling (apparently due to lack of the
	 * entitlement).
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_CA_ERROR = 307;
	/**
	 * License Error: Playback is not allowed.
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED = 308;
	/**
	 * License Error: Domain restrictions prevent exporting the content to the
	 * required device (i.e., this device is not in the domain).
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR = 309;
	/**
	 * License Error: Encryption scheme is not valid or not supported.
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME = 310;
	/**
	 * License Error: Requested a sublicense that does not (yet) exist in the
	 * license.
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE = 311;
	/**
	 * License Error: License business rules are invalid.
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE = 312;
	/**
	 * License Error: Client is not authorized for this specific event. Used in
	 * live viewing of OTT multi-event stream.
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL = 313;
	/**
	 * DRM Error: DRM failed to get CDN token.
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_CDN_ERROR = 314;
	/**
	 * DRM Error: Maximum number of concurrent sessions reached
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT = 315;
	/**
	 * License Error: The specific template required to create a license for
	 * this event is not available. DRM will try to refresh its template list to
	 * solve this.
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE = 316;

	/**
	 * License Error: security device error
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR = 317;

	/**
	 * License Error: DRM launch SDLL failed
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL = 318;

	/**
	 * License Error: DRM missing activation data
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA = 319;

	/**
	 * License Error: DRM no device error
	 */
	public static final int VGDRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR = 320;

	/**
	 * DRM CA Error: DRM parental rating exceed
	 */
	public static final int VGDRM_CA_PARENTAL_EXCEED = 500;

	/**
	 * DRM CA  Error: Service not authorized notified by CAL
	 */
	public static final int VGDRM_CA_SERVICE_NOT_AUTHORISED = 501;

	/**
	 * User credentials are not setup in the head-end
	 */
	public static final int VGDRM_SAC_USER_CREDENTIALS_ERROR = 401;
	/**
	 * STB isn't able to connect to secure gateway
	 */
	public static final int VGDRM_SAC_COMMUNICATION_ERROR = 402;
	/**
	 * STB chipId not understood by head-end
	 */
	public static final int VGDRM_SAC_INVALID_CREDENTIALS_ERROR = 403;
	/**
	 * Head-end doesn't understand the STB identity
	 */
	public static final int VGDRM_SAC_SECURITY_ERROR = 404;
	/**
	 * There is an internal device problem
	 */
	public static final int VGDRM_SAC_DEVICE_PROBLEM_ERROR = 405;
	/**
	 * The limit for the maximum number of devices associated within a domain
	 * has been reached
	 */
	public static final int VGDRM_SAC_NUM_OF_DEVICES_EXCEED_ERROR = 406;
	/**
	 * DRM can't get it's information from server because of server error
	 */
	public static final int VGDRM_SAC_SERVER_ERROR = 407;
	/**
	 * Session can't be established without the security device, which is not
	 * found or malfunctioning
	 */
	public static final int VGDRM_SAC_SEC_DEVICE_ERROR = 408;
	/**
	 * Response wasn't received in the required time
	 */
	public static final int VGDRM_SAC_TIMEOUT_ERROR = 409;
	/**
	 * Not enough resources for this session to function properly
	 */
	public static final int VGDRM_SAC_OUT_OF_RESOURCES = 410;
	/**
	 * DRM can't get it's information from server because server is busy
	 */
	public static final int VGDRM_SAC_SERVER_BUSY = 411;
	/**
	 * SAC is not activated
	 */
	public static final int VGDRM_SAC_CHECK_ACTIVATION = 412;
	/**
	 * SAC is down because of network connection
	 */
	public static final int VGDRM_SAC_DOWN = 413;
	/**
	 * Other error types which application is not interested in
	 */
	public static final int VGDRM_SAC_UNKNOWN_ERROR = 414;
	/**
	 * Unknown message.
	 */
	public static final int UNKNOWN = 65535;

	/**
	 * Gets the VideoGuardMessage number
	 *
	 * @return one of the various VideoGuardMessage values specified above.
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
	 * @return integer specifying the character set of the VideoGuardMessage
	 *         text.
	 * @throws VideoGuardException
	 *             if message number is invalid or unable to get the text
	 *
	 */
	public abstract int getTextLanguageType() throws VideoGuardException;

}
