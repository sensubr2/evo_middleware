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
 *  Task/Module Name    :  com.nds.epg.GPRS
 *  File Name           :  GPRSStatusListener.java
 *  Author              :  
 *  Originated          :
 *  Description         :  GPRS event status listener interface
 *
 ******************************************************************************/
package com.nds.epg.gprs;

/**
 * <p>
 * <code>GPRSStatusListener</code> listener interface for event from GPRS
 * Manager Module .
 * </p>
 * <code>GPRSStatusListener</code> needs to be implemented by application to
 * capture GPRS related events.<br>
 * Application should register for GPRS status related listener by calling
 * {@link GPRSManager#addGPRSStatusListener}.<br>
 * GPRSStatusListener call-back provides below mentioned GPRS status to
 * application. <li>Provides scan status for Base Station about scan failure or
 * success.</li> <li>Provides other status of GPRS like Invalid GPRSM ID,
 * BSID,GPRS Active,inactive...</li> Provide the Commit Status for Base Station
 * List Committed
 * <p>
 * {@link GPRSManager#removeGPRSStatusListener(GPRSStatusListener)} for removal
 * of listener once application does not need this notification anymore.
 */
public interface GPRSStatusListener {

	/**
	 * This method will be invoked to notify application GPRS Scan Status,GPRS
	 * Status,Commit Status.<br>
	 * Application will receive {@link GPRSStatusEvent}as a Pay-load.<br>
	 * Methods of <code>GPRSStatusEvent</code><li>
	 * {@link GPRSStatusEvent#getStatus()} :</li> can be used to get the GPRS
	 * Status<br>
	 * 
	 * Possible Status from GPRS :<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_SCAN_SUCCESS}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_SCAN_FAILED}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_INACTIVE}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_ACTIVE}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_NO_RESPONSE_IN_K_SECONDS}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_NO_SYNC_WORD_RSP}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_SENT_SUCCESSFULLY}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_SENT_FAILED}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_GSMID_MISMATCH}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_MISMATCH}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_EMPTY}<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_BAD_SIGNATURE}
	 * 
	 * @param event
	 *            <code>GPRSStatusEvent</code> object
	 */
	public void notifyGPRSStatus(GPRSStatusEvent event);
}