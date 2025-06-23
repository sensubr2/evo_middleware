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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.biss										*
 *  File Name           :  BISSListener.java   									*
 *  Author              :   Baskar. A											*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Listener for BISS status.							*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   baskara  $$Date:   Aug 20 2007 15:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard.biss;

/**
 * Listener for BISS status events. Notified whenever a BISS service is tuned.
 *
 */
public interface BISSStatusListener {
	/**
	 * Notification is to indicate that currently tuned service is a BISS service.
	 */
	public static final int BISS_SERVICE = 0;

	/**
	 * Notification is to indicate that the BISS service is not authourized with any of
	 * the BISS words of the service.
	 */
	public static final int BISS_SERVICE_NOT_AUTHORIZED = 1;

	/**
	 * Notification is to indicate that the BISS service is authourized with one of
	 * the BISS words stored in PersistentStore.
	 */
	public static final int BISS_SERVICE_AUTHORIZED = 2;

	/**
	 * Gets invoked when a new BISS staus is received.
	 *
	 * @param status
	 *            tells the status of the BISS service (BISS_SERVICE to notify
	 *            it is a BISS service, BISS_SERVICE_NOT_AUTHORIZED to notify
	 *            not able to authorize it, BISS_SERVICE_AUTHORIZED to notify
	 *			  it is able to authorise)
	 */
	public void notifyBISSStatus(int status);
}
