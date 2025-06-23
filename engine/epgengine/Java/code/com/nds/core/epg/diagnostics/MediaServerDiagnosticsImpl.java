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
 *  Task/Module Name    :  com.nds.core.epg.diagnostics							*
 *  File Name           :  MediaServerDiagnosticsImpl							*
 *  Author              :  Ajith J		                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  This files contains the API's related to media Server*
 *							diagnostics like, is server streaming content to 	*
 *							client, number of clients streaming etc				*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]// || //[FEATURE_MR_DVR_SERVER_START]//
package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.MediaServerDiagnostics;

/**
 * <code> MediaServerDiagnosticsImpl </code> Interface to get the diagnostic
 * information of the Media Server. </p>
 */
public class MediaServerDiagnosticsImpl implements MediaServerDiagnostics {

	public String[] getStreamingClientIdentifiers() {
		String[] ipList = null;
		int listSize = 0;

		listSize = natGetNumberOfStreamingClients();

		if (listSize != 0){
			ipList = new String[listSize];

			if(natGetStreamingClientList(ipList) != JNI.OK)
			{
				ipList = null;
			}
		}
		return ipList;
	}

	/* native functions */
	private static native int natGetNumberOfStreamingClients();

	private static native int natGetStreamingClientList(String [] ipList);
}
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]// || //[FEATURE_MR_DVR_SERVER_END]//