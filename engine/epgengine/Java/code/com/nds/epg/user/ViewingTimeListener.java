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
 *  Project Name        :  EpgEngine                                           	*
 *  Task/Module Name    :  com.nds.epg.user										*
 *  File Name           :  ViewingTimeListener.java              				*
 *  Author              :  Vivekanand Bollapinni                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Profile Viewing Time        	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.user;

public interface ViewingTimeListener {
	/**
	 * Method to notify viewing time status event. Engine shall send
	 * notification 1. on changing in active user. 2. on boot up.3. timer
	 * expires.
	 * 
	 * Note:Application shall wait for viewing time status event along with
	 * service list update notification and shall tune to service based in
	 * status.
	 * 
	 * @param event
	 * 
	 */
	public void notifyViewingTimeStatus(ViewingTimeStatusEvent event);
}
