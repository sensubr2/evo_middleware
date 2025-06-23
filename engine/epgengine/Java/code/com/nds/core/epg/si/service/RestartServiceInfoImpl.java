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
 *  Task/Module Name    :  com.nds.epg.si.service                  				*
 *  File Name           :  RestartServiceInfoImpl.java	   		  	        	*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  RestartServiceInfoImpl class							*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.si.service;

import com.nds.epg.si.service.RestartServiceInfo;

public class RestartServiceInfoImpl implements RestartServiceInfo {
	private int isSupported;

	private int depth;

	RestartServiceInfoImpl() {
		this.isSupported = 0;
		this.depth = 0;
	}

	public boolean isSupported() {
		return (this.isSupported > 0 ? true : false);
	}

	public int getDepth() {
		return this.depth;
	}
}
