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
 *  Task/Module Name    :  com.nds.core.epg.si								*
 *  File Name           :  SIQueryListener.java                   						*
 *  Author              :  Amit Goel                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Generic SI Query Listener  for multi purpose stuff      	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   May 03 2007 16:50:14  $
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si;

/**
 * Interface <code>SIQueryListener</code> to be implemented by EPG so as to
 * enable any query notification listener registered wigth engine. Currently,
 * This listener serves purpose for Offer Extended Info and IP Event
 * 
 */
public interface SIQueryListener {
	/**
	 * Notification method to be registered by EPG
	 * 
	 * @param SIQueryStatus
	 *            queryStatus - reponse object is created by Engine and
	 *            returned to Application for further use.
	 */
	public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus);
}
