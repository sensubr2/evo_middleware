/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  GPRS support on  STB 
 *  Task/Module Name    :  com.nds.epg.gprs
 *  File Name           :  GPRSStatusEvent.java
 *  Author              :  
 *  Originated          :
 *  Description         :  Contains GPRS device event information
 ******************************************************************************/
package com.nds.epg.gprs;

/**
 * <code>GPRSStatusEvent</code> provide information for all kind of GPRS status
 * events.
 * 
 */
public interface GPRSStatusEvent {

	/**
	 * Constant indicates Scan Completed Successfully.<br>
	 * Scan has to be initiated by application using
	 * {@link GPRSManager#startScan()}.EPG can get Scan Sucess notification but
	 * Empty station list may be returned.
	 */
	public static final int GPRS_STATUS_SCAN_SUCCESS = 0;

	/**
	 * Constant indicates Scan status failed if the GPRS device is not found.
	 */
	public static final int GPRS_STATUS_SCAN_FAILED = 1;

	/**
	 * Constant indicates GPRS device is not responsive, EPG can treat this as
	 * not alive
	 */
	public static final int GPRS_STATUS_INACTIVE = 11;

	/**
	 * Constant indicates GPRS device is active,<br>
	 * EPG should wait for this event to start scanning or any other GPRS
	 * related activities.
	 */
	public static final int GPRS_STATUS_ACTIVE = 12;

	/**
	 * Nothing is returned in K seconds after trying to get the location lock
	 * informantion.
	 */
	public static final int GPRS_STATUS_NO_RESPONSE_IN_K_SECONDS = 13;

	/**
	 * SYNC_WORD_RSP is not returned. CORE/GPRS Manager sends sync word to the
	 * GPRSM device to trigger download. If sync word response is not received
	 * after 3 retries this Event will be posted to EPG.
	 */
	public static final int GPRS_STATUS_NO_SYNC_WORD_RSP = 14;

	/**
	 * After Commit EPG will receive this Notification if the data to the
	 * Authentication Server is Sent Successfully.
	 */
	public static final int GPRS_STATUS_STATION_LIST_SENT_SUCCESSFULLY = 15;

	/**
	 * After Commit EPG will receive this Notification if the data to the
	 * Authentication Server is Not Sent Successfully.
	 */
	public static final int GPRS_STATUS_STATION_LIST_SENT_FAILED = 16;

	/**
	 * Constant indicates invalid GPRSM Id/IMEI Number.
	 */
	public static final int GPRS_STATUS_GSMID_MISMATCH = 41;

	/**
	 * Constant indicates Station list received from the GPRS Devcie does not
	 * match with the one Stored in SC.
	 */
	public static final int GPRS_STATUS_STATION_LIST_MISMATCH = 42;

	/**
	 * Constant indicates Station List Received from GPRS Device is Empty.when
	 * there is no Station information received from GPRS Device.
	 */
	public static final int GPRS_STATUS_STATION_LIST_EMPTY = 43;

	/**
	 * Constant indicates Reply Packets from GPRS Module is not Valid.<br>
	 * Verifier reports the Signature from GPRSM packet is not Valid.
	 */
	public static final int GPRS_STATUS_BAD_SIGNATURE = 44;

	/**
	 * 1.Scan Status from GPRS Module<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_SCAN_SUCCESS}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_SCAN_FAILED}<br>
	 * 2.Status from GPRS Module.<br> {@link GPRSStatusEvent#GPRS_STATUS_INACTIVE}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_ACTIVE}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_NO_RESPONSE_IN_K_SECONDS}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_NO_SYNC_WORD_RSP}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_SENT_SUCCESSFULLY}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_SENT_FAILED}.<br>
	 * 3.GPRS Status from CASM<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_GSMID_MISMATCH}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_MISMATCH}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_EMPTY}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_BAD_SIGNATURE}<br>
	 * 
	 * @return GPRSStatus
	 */
	public int getStatus();
}
