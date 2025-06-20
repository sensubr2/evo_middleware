/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system.remoteAction						*
 *  File Name           :  RemoteActionManager.java    							*
 *  Author              :  Ashwin N	                                    	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Manager Class for Remote Actions         			*
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.remoteaction;

import com.nds.core.epg.system.remoteaction.RemoteActionManagerImpl;

/**
 * The <code>RemoteActionManager</code> is a singleton class that is the central
 * point for all remote actions related to STB. It provides with an interface to
 * add and remove listeners for set params and set remote actions, which will be
 * initiated by the Panorama agent or Companion device
 *
 */
public abstract class RemoteActionManager {

	/**
	 * Source is Panorama agent
	 */
	public static final int SOURCE_PANORAMA_AGENT = 0x01;

	/**
	 * Source is Companion Device
	 */
	public static final int SOURCE_COMPANION_DEVICE = 0x02;

	/**
	 * Source is EMM generator.
	 */
	public static final int SOURCE_EMMG = 0x04;

	/**
	 * Indicates that the remote action call is successful.<br>
	 *
	 * Remote Action call can return STATUS_SUCESS post processing the remote
	 * action.
	 */
	public static final int STATUS_SUCCESS = 1;

	/**
	 * Indicates the remote action call has been accepted.<br>
	 *
	 * Remote Action call can return STATUS_ACCEPTED before processing the
	 * remote action.
	 */
	public static final int STATUS_ACCEPTED = 2;

	/**
	 * Indicates the remote action processing has Failed or Rejected.
	 */
	public static final int STATUS_FAILURE = 3;

	/**
	 * Indicates the reason for failure is none i.e. there is no error. This
	 * failure reason has to be set when action status is STATUS_SUCCESS.
	 */
	public static final int FAILURE_REASON_NONE = 0;

	/**
	 * Indicates the reason for failure as unknown other than below failure
	 * reasons
	 */
	public static final int FAILURE_REASON_UNKNOWN = 1;
	/**
	 * Indicates the failure reason in case of TS information can't be find from
	 * SI data to proceeding the requested action.
	 */
	public static final int FAILURE_REASON_CONTENT_NOT_FOUND = 2;

	/**
	 * Indicates the failure reason in case of the stream source is locked for
	 * any other purposes like 1. Application not in tunable state, For Example,
	 * the viewer may be in system settings screen 2. HDD busy with any other
	 * functionality like format of HDD
	 */
	public static final int FAILURE_REASON_TRANSPORT_LOCKED = 3;

	/**
	 * Indicates the failure reason in case of the irrelevant input data given
	 * for that action, for example, set volume on video object.
	 */
	public static final int FAILURE_REASON_ACTION_NOT_ALLOWED = 4;

	/**
	 * Indicates the reason for failure as maximum number of sessions are
	 * already available.
	 */
	public static final int FAILURE_REASON_MAX_SESSION_EXCEEDED = 5;

	/**
	 * Indicates the reason for failure as unable to connect OIG server.
	 */
	public static final int FAILURE_REASON_OIG_CONNECTION_FAILED = 6;

	/**
	 * Indicates the reason for failure as the given Locator is invalid.
	 */
	public static final int FAILURE_REASON_INVALID_LOCATOR = 7;

	/**
	 * Indicates the reason for failure as unable to retrieve the data from OIG
	 * server.
	 */
	public static final int FAILURE_REASON_FAILED_IN_DATA_RETRIEVAL = 8;

	/**
	 * Indicates the reason for failure as some CA problem is occurred.
	 */
	public static final int FAILURE_REASON_CA_PROBLEM = 9;

	/**
	 * Indicates the reason for failure as the request is unauthorized. Ex.
	 * Queried PDL event is not authorized to download.
	 */
	public static final int FAILURE_REASON_AUTHORIZATION_PROBLEM = 10;

	/**
	 * Indicates the reason for failure as booking is failed
	 */
	public static final int FAILURE_REASON_BOOKING_FAILED = 11;

	/**
	 * Indicates the reason for failure as error occurred while creating the
	 * session.
	 */
	public static final int FAILURE_REASON_SESSION_ERROR = 12;

	/**
	 * Indicates the reason for failure as the asset is already booked for
	 * download.
	 */
	public static final int FAILURE_REASON_ALREADY_BOOKED = 13;

	/**
	 * Indicates the reason for failure as the EPG is unable to handle the
	 * notification
	 */
	public static final int FAILURE_REASON_EPG_BUSY = 14;

	/**
	 * Indicates the reason for failure as some purchase problem occurred Ex.
	 * credit check failed, ppv slot is full.
	 */
	public static final int FAILURE_REASON_PURCHASE_PROBLEM = 15;

	/**
	 * Indicates the reason for failure as error occurred while validating FECM
	 * object which is received in request.
	 */
	public static final int FAILURE_REASON_FECM_VALIDATION_ERROR = 16;

	/**
	 * Indicates the reason for failure as a purchase is already in progress.
	 * Ex. a purchase request from one companion device is in progress and
	 * another companion device sends a request for same or other PDL asset
	 * purchase.
	 */
	public static final int FAILURE_REASON_PURCHASE_IN_PROGRESS = 17;

	/**
	 * Indicates the reason for failure as FTA scan is in progress. Ex. system
	 * is scanning FTA services and a remote request comes to book, purchase or
	 * to cancel an asset.
	 */
	public static final int FAILURE_REASON_FTA_SCAN_IN_PROGRESS = 18;

	/**
	 * Indicates the reason for failure as the purchase confirm/cancel request
	 * has come after the timeout period of that session. <strong>NOTE:</strong>
	 * As of now the this timeout period is set as 1 min.
	 */
	public static final int FAILURE_REASON_SESSION_EXPIRED = 19;

	/**
	 * Indicates the reason for failure as asset is purchasable and purchase is
	 * required before download the asset.
	 */
	public static final int FAILURE_REASON_PURCHASE_REQUIRED = 20;

	/**
	 * Indicates the reason for failure as asset is purchasable. A temporary
	 * booking has been made for the asset and will be downloaded only on
	 * confirmation of user. If user doesn't confirm booking then temporary
	 * booking will be deleted after certain period(Application defined time
	 * period).
	 */
	public static final int FAILURE_REASON_TEMP_BOOKING_FOR_PURCHASE = 21;

	/**
	 * Indicates the reason for failure as card is not inserted in STB.
	 */
	public static final int FAILURE_REASON_CARD_NOT_INSERTED = 22;

	/**
	 * Indicates the reason for failure as subscription is not valid.
	 */
	public static final int FAILURE_REASON_INVALID_SUBSCRIPTION = 23;

	/**
	 * Indicates the reason for failure as some error occurred with network.
	 */
	public static final int FAILURE_REASON_NETWORK_ERROR = 24;

	/**
	 * Indicates the reason for failure as download has been failed.
	 */
	public static final int FAILURE_REASON_DOWNLOAD_FAILED = 25;

	/**
	 * Indicates the reason for failure as PDL subscription is not available.
	 */
	public static final int FAILURE_REASON_NO_PDL_SUBSCRIPTION = 26;

	/**
	 * Indicates the reason for failure as input is not valid.
	 */
	public static final int FAILURE_REASON_INVALID_INPUT = 27;

	/**
	 * Indicates the reason for failure as some conflict exist in system.
	 */
	public static final int FAILURE_REASON_CONFLICT_EXISTS = 28;

	/**
	 * Indicates the reason for failure as disk is not connected.
	 */
	public static final int FAILURE_REASON_NO_DISK_CONNECTED = 29;

	/**
	 * Indicates the reason for failure as hard disk is FULL.
	 */
	public static final int FAILURE_REASON_DISK_FULL = 30;

	/**
	 * Indicates the reason for failure as some error occurred with disk, like -
	 * disk is not ready or it's not in PVR mode etc.
	 */
	public static final int FAILURE_REASON_DISK_ERROR = 31;
	
	/**
	 * Indicates the reason for failure as currently the same item is playing
	 * back.
	 */
	public static final int FAILURE_REASON_ITEM_CURRENTLY_PLAYING = 32;

	/**
	 * Indicates the reason for failure of PDL purchase due to insufficient
	 * credit.
	 */
	public static final int FAILURE_REASON_PURCHASE_FAILED_INSUFFICIENT_CREDIT = 33;

	/**
	 * Indicates the reason for failure as some card error occurred while PDL
	 * purchase.
	 */
	public static final int FAILURE_REASON_PURCHASE_FAILED_CARD_ERROR = 34;

	/**
	 * Indicates the reason for failure as some card error occurred while
	 * processing the offer.
	 */
	public static final int FAILURE_REASON_CANNOT_PROCESS_OFFER_CARD_ERROR = 35;

	/**
	 * Indicates the reason for failure of PDL purchase due to unavailability of
	 * PPV slots.
	 */
	public static final int FAILURE_REASON_PURCHASE_FAILED_PPV_SLOTS_FULL = 36;

	/**
	 * Indicates the reason for failure as currently the same item is getting
	 * downloaded.
	 */
	public static final int FAILURE_REASON_ACTIVE_RECORD_TASK = 37;
	
	/**
	 * Indicates the reason for failure of invalid seek target.
	 */
	public static final int FAILURE_REASON_INVALID_SEEK_TARGET = 38;

	/**
	* Indicates the reason for failure as there is no ui dialog shown
	*/
	public static final int FAILURE_REASON_UIDIALOG_NOT_SHOWN = 40;

	/**
	* Indicates the reason for content details metadata query failure
	*/
	public static final int FAILURE_REASON_METADATA_QUERY_FAILURE = 41;

	/**
	* Indicates the reason for failure as the selected server is not available to browse/playback.
	*/
	public static final int FAILURE_REASON_SERVER_NOT_AVAILABLE = 42;

	/**
	* Indicates the reason for failure as a mandatory property is missing.
	*/
	public static final int FAILURE_REASON_REQUIRED_PROPERTY = 43;

	/**
	 * List of constant values for pin related status and application status
	 * Application can send the these status to engine through
	 * @link RemoteActionManager.updateApplicationStatus
	 */

	/**
	 * Indicates the reason for failure as user needs to enter PIN
	 * because the service is blocked.
	 */
	public static final int FAILURE_REASON_USER_PIN_REQUIRED_SERVICE_BLOCKED = 1;

	/**
	 * Indicates the reason for failure as user needs to enter PIN
	 * because parental rating of event is exceeded.
	 */
	public static final int FAILURE_REASON_USER_PIN_REQUIRED_FOR_EVENT_RATING = 2;

	/**
	 * Indicates the reason for failure as user needs to enter PIN
	 * because the event is locked.
	 */
	public static final int FAILURE_REASON_USER_PIN_REQUIRED_EVENT_IS_LOCKED = 3;

    /**
	 * Indicates the reason for failure as user entered PIN is incorrect.
	 */
	public static final int FAILURE_REASON_USER_PIN_INCORRECT = 4;

    /**
	 * Indicates the reason for failure as PIN is blocked because of exceeding
	 * maximum retires.
	 */
	public static final int FAILURE_REASON_USER_PIN_BLOCKED = 5;

	/**
	 * Indicates that the success reason as the PIN entered was correct.
	 */
	public static final int SUCCESS_REASON_USER_PIN_CORRECT = 6;

	/**
	 * Indicates that the PIN is not required or Hiding the pin popup
	 */
	public static final int SUCCESS_REASON_CLEAR_USER_PIN = 7;

	/**
	 * Instance of RemoteActionManager class
	 */
	private static RemoteActionManager instance = null;

	/**
	 * This method creates an instance of RemoteActionManager.
	 *
	 * @return An Instance of the RemoteActionManager - subsequent calls to this
	 *         method will return the same instance
	 */
	public static RemoteActionManager getInstance() {
		if (instance == null) {
			instance = new RemoteActionManagerImpl();
		}
		return instance;
	}

	/**
	 * Add a listener for getting remote action notifications. <br>
	 * The source for remote action can be {@link #SOURCE_PANORAMA_AGENT} or
	 * {@link #SOURCE_COMPANION_DEVICE} or {@link #SOURCE_EMMG}. <br>
	 * Through this API, application can listen for selected remote action
	 * notifications from Panorama agent or Companion device sources.
	 *
	 * @param listener
	 *            The listener to add to the list
	 *
	 * @param mask
	 *            Mask value to add the listener to receive notifications from
	 *            Panorama agent or Companion device or EMMG for remote actions.
	 *            Mask value can be {@link #SOURCE_PANORAMA_AGENT} or
	 *            {@link #SOURCE_COMPANION_DEVICE} or {@link #SOURCE_EMMG}.
	 *            These three mask values can also be ORed to listen for
	 *            Panorama, Companion and EMMG device notifications. A listener
	 *            object can be added only once. If the same listener object is
	 *            added twice, IllegalArgumentException will be thrown.
	 *
	 * @throws NullPointerException
	 *             If null parameter is passed
	 *
	 * @throws IllegalArgumentException
	 *             If invalid parameter is passed or if the same listener object
	 *             is added the second time.
	 */
	public abstract void addRemoteActionListener(RemoteActionListener listener,
			int mask) throws NullPointerException, IllegalArgumentException;

	/**
	 * This is the de-registration API to stop receiving remote action
	 * notifications from Panorama agent or Companion device sources.
	 *
	 * @param listener
	 *            The listener to be removed
	 *
	 * @throws NullPointerException
	 *             If null parameter is passed
	 * @throws IllegalArgumentException
	 *             If invalid parameter is passed
	 */
	public abstract void removeRemoteActionListener(
			RemoteActionListener listener) throws NullPointerException,
			IllegalArgumentException;

/**
	 * API to be used by application to set the status of a remote action
	 * requested by the Panorama agent or Companion device.<br>
	 *
	 * The status can be success if remote action has been done. Staus can be
	 * accepted if the remote action has been accepted by the application and
	 * will be processed. <br>
	 * Otherwise failure has to be the status.
	 *
	 * @deprecated Use new API {@link #updateRemoteActionStatusEx(RemoteActionResponseEvent)
	 *
	 * @param remoteActionDataEvent
	 *            {@link RemoteActionDataEvent} object, which application has
	 *            got when receiving the Panorama or Companion Device remote
	 *            action notification
	 *
	 * @param status
	 *            Status of the remote action call, either
	 *            {@link #STATUS_SUCCESS} or {@link #STATUS_ACCEPTED} or
	 *            {@link #STATUS_FAILURE}
	 *
	 * @param reason
	 *            Reason for the failure of the remote action. This is
	 *            applicable only if the remote action status is
	 *            {@link #STATUS_FAILURE}
	 *
	 * @throws NullPointerException
	 *             If null parameter is passed
	 *
	 * @throws IllegalArgumentException
	 *             If wrong parameter is passed
	 */
	public abstract void updateRemoteActionStatus(
			RemoteActionDataEvent remoteActionDataEvent, int status, int reason)
			throws NullPointerException, IllegalArgumentException;

	/**
	 * API to set the status/response of a remote action requested by the
	 * Panorama agent or Companion device.
	 * 
	 * @param remoteActionResponceEvent
	 *            {@link RemoteActionResponseEvent} object.
	 * 
	 * @throws IllegalArgumentException
	 *             If null parameter is passed
	 */
	public abstract void updateRemoteActionStatusEx(
			RemoteActionResponseEvent remoteActionResponseEvent);
    /**
     * API to be used by application to set the current success/failure reason for the current
     * status of the application <br>
     *
     * @param reason Reason for the success/failure pin status or application status
     *               values can be from {@link #FAILURE_REASON_USER_PIN_REQUIRED_SERVICE_BLOCKED}
     *               to {@link #SUCCESS_REASON_CLEAR_USER_PIN}
     *
     * @return
     * @throws IllegalArgumentException If wrong parameter is passed
     */
    public abstract void updateApplicationStatus(int reason);

    /**
     * API to be used by application to set the current success/failure reason with reason info
     * for the current status of application <br>
     *
     * @param   reason  Reason for the success/failure pin status or application status
     *                  values can be from {@link #FAILURE_REASON_USER_PIN_REQUIRED_SERVICE_BLOCKED}
     *                  to {@link #SUCCESS_REASON_CLEAR_USER_PIN}
     * @param Object-  Object for application reason info (ex: menu context info  etc..)
     * @return
     * @throws  IllegalArgumentException If wrong parameter is passed
     */
    public abstract void updateApplicationStatus(int reason, Object appReasonInfo);
    
    /**
	 * API to get the <code>RemoteActionDataEvent</code> object using which
	 * application can send notification to companion device
	 * RemoteActionDataEvent Object is created with default Source 
	 * (RemoteActionManager.SOURCE_COMPANION_DEVICE)and Type(RemoteActionType.GET_UI_DIALOG) 
	 * 
	 * This API is invoked only for UIAction feature - Companion Device.
	 * This API is used to send the RemoteActionData object to Middleware
	 * and is not involved in any behavior change functionalities.
	 *
	 * @return the {@link RemoteActionDataEvent} object.
	 */
    public abstract RemoteActionDataEvent getUIRemoteActionData();

}
