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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.epg.si.                  				*
 *  File Name           :  RestartInfoImp.java	   		  	        			*
 *  Author              :  Anoop Samar                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  RestartInfo Interface								*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.si;

import com.nds.epg.si.RestartInfo;

public class RestartInfoImpl implements RestartInfo {

	private int isSupported;

	public RestartInfoImpl() {
		this.isSupported = 0;
	}

	public RestartInfoImpl(int isSupported) {
		this.isSupported = isSupported;
	}

	public boolean isSupported() {
		return (this.isSupported > 0 ? true : false);
	}
}
