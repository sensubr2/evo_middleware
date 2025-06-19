/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*

 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  ViewReportListener.java								*
 *  Author              :  Enen Lobo                              	            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Listener providing notifications for view report     *
 *						   of PDL assets purchase via HEP. It contains  	    *
 *                         information like view report status & reason code.   * 	
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_HEP_BILL_ON_VIEW_START]//
package com.nds.epg.videoguard;

/**
 * The ViewReportStatusListener interface provides the application with a
 * listener for receiving view report updates, whenever a PPV-PDL asset
 * purchased via HEP is being played out.
 * 
 * <p>
 * As the name suggests, Bill on View means, the customer should be charged only
 * after viewing the asset for a pre-determined offset. <br>
 * For all HEP PDL assets, whenever the stream playout crosses this offset, a
 * view report is generated & sent to the headend. <br>
 * Only if the asset is updated as 'viewed' successfully, the playback
 * continues. If not, playback should be stopped with appropriate reason code.<br>
 * This interface notifies the view report status & the associated reason code.
 * Before starting the playback, application will query whether the asset is
 * purchased via HEP. If true, it will register for this listener. <br>
 * </p>
 * 
 * <p>
 * <b> USAGE: </b><br>
 * If for some reason, view report send fails (STB side), application will be
 * notified with status {@link #VIEW_REPORT_FAILURE} & reason code
 * {@link #REASON_CODE_VIEW_REPORT_SEND_ERROR}.<br>
 * Headend failure cases can be one of the following:<br>
 * {@link #REASON_CODE_VIEW_REPORT_COMMUNICATION_ERROR}<br>
 * {@link #REASON_CODE_VIEW_REPORT_DOMAIN_NOT_AUTHORIZED}<br>
 * {@link #REASON_CODE_VIEW_REPORT_INVALID_PACKET}<br>
 * {@link #REASON_CODE_VIEW_REPORT_REGISTRATION_ERROR}<br>
 * {@link #REASON_CODE_VIEW_REPORT_SYSTEM_BUSY}<br>
 * {@link #REASON_CODE_VIEW_REPORT_TIMEOUT}.<br>
 * Whenever application receives failure notification, the playback should be
 * stopped immediately & the appropriate error code should be displayed to the
 * user.<br>
 * 
 * <br>
 * There is a possibility that after the stream crosses the pre-determined
 * trigger offset, the view report request is sent but it fails due to one of
 * the above mentioned reasons. <br>
 * Then the application will stop the playback immediately. Now, if the user
 * tries to playback the same event from the last viewed position, the play
 * position will be greater than the trigger offset. <br>
 * This is a special case in which Engine will stop AV decoding & notify with
 * status {@link #VIEW_REPORT_VALIDATING_PURCHASE} & reason code
 * {@link #REASON_CODE_VIEW_REPORT_OK}. <br>
 * The application will pause the playback by setting the speed to 0 & display a
 * popup. Engine will internally send the view report. <br>
 * Only when Engine notifies with {@link #VIEW_REPORT_SUCCESS}, application will
 * dismiss the popup & set speed to 1000x. On failure, application will dismiss
 * the popup & stop the playback. <br>
 * Only for this particular case, view report success will be notified to the
 * application with status {@link #VIEW_REPORT_SUCCESS} & reason codes - either
 * {@link #REASON_CODE_VIEW_REPORT_OK} or
 * {@link #REASON_CODE_VIEW_REPORT_ALREADY_REPORTED}. For all other cases,
 * success is not notified.
 * </p>
 */
public interface ViewReportStatusListener {
	/**
	 * Notify success.
	 */
	public static final int VIEW_REPORT_SUCCESS = 0;

	/**
	 * Notify failure.
	 */
	public static final int VIEW_REPORT_FAILURE = 1;

	/**
	 * Notify retry in progress.
	 */
	public static final int VIEW_REPORT_RETRY_IN_PROGRESS = 2;

	/**
	 * This notification indicates that the playback cannot start as the
	 * purchase is yet to be validated. On receiving this notification, EPG
	 * should display a popup to the user, stating that the asset is being
	 * billed. This popup will be dismissed only on receiving a
	 * VIEW_REPORT_SUCCESS or VIEW_REPORT_FAILURE notification.
	 */
	public static final int VIEW_REPORT_VALIDATING_PURCHASE = 3;

	/**
	 * Reason code that the view report was sent successfully.
	 */
	public static final int REASON_CODE_VIEW_REPORT_OK = 0x00;

	/**
	 * Reason code that the view report has already been sent & the asset has
	 * been billed.
	 */
	public static final int REASON_CODE_VIEW_REPORT_ALREADY_REPORTED = 0x01;

	/**
	 * Reason code that view report sending failed (STB side error).
	 */
	public static final int REASON_CODE_VIEW_REPORT_SEND_ERROR = 0x02;

	/**
	 * Reason code that catalog read failed or MDM request failed.
	 */
	public static final int REASON_CODE_VIEW_REPORT_DATA_FETCH_ERROR = 0x03;

	/**
	 * Reason code that asset is not yet reported as viewed..
	 */
	public static final int REASON_CODE_VIEW_REPORT_NOT_REPORTED = 0x04;

	/**
	 * Reason code that the view report processing failed due to a communication
	 * error on the head end server.
	 */
	public static final int REASON_CODE_VIEW_REPORT_COMMUNICATION_ERROR = 0x10;

	/**
	 * Reason code that the view report processing failed due to an invalid
	 * packet error returned by the headend.
	 */
	public static final int REASON_CODE_VIEW_REPORT_INVALID_PACKET = 0x11;

	/**
	 * Reason code that the view report processing failed due to a registration
	 * error returned by the headend.
	 */
	public static final int REASON_CODE_VIEW_REPORT_REGISTRATION_ERROR = 0x13;

	/**
	 * Reason code that the view report processing failed due to an
	 * authorization error returned by the headend.
	 */
	public static final int REASON_CODE_VIEW_REPORT_DOMAIN_NOT_AUTHORIZED = 0x14;

	/**
	 * Reason code that the view report processing failed since the headend
	 * server was too busy to service the view report request.
	 */
	public static final int REASON_CODE_VIEW_REPORT_SYSTEM_BUSY = 0x16;

	/**
	 * Reason code that the view report processing failed as the headend server
	 * timed out when servicing view report request.
	 */
	public static final int REASON_CODE_VIEW_REPORT_TIMEOUT = 0x17;

	/**
	 * Reason code when the server fails with unknown error.
	 */
	public static final int REASON_CODE_VIEW_REPORT_UNKNOWN_ERROR = 0xFF;

	/**
	 * Notify the status & reason code for the view report of the HEP PDL asset
	 * that's being played out.
	 * <p>
	 * This function notifies if the customer has been charged for viewing the
	 * asset or not. In case of failure, EPG shall stop the playback of the
	 * asset & display appropriate message.
	 * </p>
	 * 
	 * @param status
	 *            Status can be VIEW_REPORT_SUCCESS or VIEW_REPORT_FAILURE or
	 *            VIEW_REPORT_RETRY_IN_PROGRESS
	 *            orVIEW_REPORT_VALIDATING_PURCHASE
	 * @param reasonCode
	 *            The reason for the view report status generated.
	 */
	public void notifyViewReportEvent(int status, int reasonCode);
}
//[FEATURE_HEP_BILL_ON_VIEW_END]//
