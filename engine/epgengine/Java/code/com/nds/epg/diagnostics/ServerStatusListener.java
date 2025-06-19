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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.diagnostics								*
 *  File Name           :  ServerStatusListener.java    							*
 *  Author              :  Vijay Prakash 								*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to provide CMDC Server status response   		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.epg.diagnostics;

/**
 * <code>ServerStatusListener</code> provide interface to JEPG for Server Status
 * Response.
 */
public interface ServerStatusListener {

	/**
	 * Callback method that notifies JEPG with the Server status.
	 * 
	 * @param serverStatus
	 *            Server Status object i.e.
	 *            {@link com.nds.epg.diagnostics.ServerStatus}
	 */
	public void notifyServerStatus(ServerStatus serverStatus);

}
