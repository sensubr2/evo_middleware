//[FEATURE_MEDIA_GATEWAY_START]//
/* *******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	 *
 *                                                                             	 *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	 *
 *********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	 *
 * without whose prior written permission its contents must not be published,  	 *
 * adapted or reproduced in any form or disclosed or issued to any third party.	 *
 *********************************************************************************
 *                                                                             	 *
 *  Project Name        :  EPGEngine                                             *
 *  Task/Module Name    :  com.nds.core.epg.diagnostics							 *
 *  File Name           :  MediaGatewayDiagnostics							     *
 *  Author              :  Kunal Kishor		                                     *
 *  Originated          :									                  	 *
 *                                                                             	 *
 *  Description         :  This files contains the API's related to media gateway*
 *							diagnostics like, media gateway discoverability  etc *
 *                                                                             	 *
 *********************************************************************************/
package com.nds.core.epg.diagnostics;


import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.MediaGatewayDiagnostics;
import com.nds.epg.diagnostics.MediaGatewayClientInfo;

public class MediaGatewayDiagnosticsImpl implements MediaGatewayDiagnostics {

	private int hostingStatus;

	public MediaGatewayDiagnosticsImpl() throws DiagnosticsException {

		if (JNI.ERROR == natGetMediaGatewayDiagnosticsImpl()) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
	}

	public int getHostingStatus() {
		return hostingStatus;
	}

    public MediaGatewayClientInfo[] getRemoteClientInfo(int type) {
        	MediaGatewayClientInfo[] clientInfo = null;
        	int listSize = 0;
        	
		listSize = natGetNumberOfRemoteClients(type);


		if (listSize > 0 ){
			clientInfo = new MediaGatewayClientInfo[listSize];

			for(int index =0 ;index < listSize; index++){
				clientInfo[index] = new MediaGatewayClientInfoImpl();
			}
			
			if(natGetRemoteClientList(type,clientInfo) != JNI.OK)
			{
				clientInfo = null;
			}
		}
		return clientInfo;
	}

	/* native functions */
	private native int natGetMediaGatewayDiagnosticsImpl();

	private static native int natGetNumberOfRemoteClients(int type);

	private static native int natGetRemoteClientList(int type,MediaGatewayClientInfo[] clientInfo);

}

//[FEATURE_MEDIA_GATEWAY_END]//