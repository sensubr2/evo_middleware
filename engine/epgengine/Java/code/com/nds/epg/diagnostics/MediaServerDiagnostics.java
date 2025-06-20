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
 *  Task/Module Name    :  com.nds.epg.diagnostics								*
 *  File Name           :  MediaserverDiagnostics								*
 *  Author              :  Ajith J		                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  This files contains the API's related to media Server*
 *							diagnostics like, is server streaming content to 	*
 *							client, number of clients streaming etc				*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]// || //[FEATURE_MR_DVR_SERVER_START]//
package com.nds.epg.diagnostics;

/**
 * <code> MediaserverDiagnostics </code> Interface to get the diagnostic
 * information of the Media Server. </p>
 */
public interface MediaServerDiagnostics {

	/**
	 * Provides application with the list of clients streaming from this server.
	 * 
	 * @return String array containing the list of IP address of the client.
	 *         null, if no clients are streaming.
	 */
	public abstract String[] getStreamingClientIdentifiers();
}
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]// || //[FEATURE_MR_DVR_SERVER_END]//