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
 *  Task/Module Name    :  com.nds.core.epg.system.remoteAction					*
 *  File Name           :  RemoteActionDeviceInfoImpl.java    						*
 *  Author              :  Nagalakshmi Dosakalaya                          	   	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Object contains PDL remote action request data  		*
 *                                                                            	*
 ****************************************************************************** */
package com.nds.core.epg.system.remoteaction;

import com.nds.epg.system.remoteaction.RemoteActionDeviceInfo;

public class RemoteActionDeviceInfoImpl implements RemoteActionDeviceInfo {

	private Object value;
	private int type;

	protected RemoteActionDeviceInfoImpl() {
		this.type = 0;
		this.value = null;
	}

	public int getType() {
		return this.type;
	}

	public Object getValue() {
		return this.value;
	}

	public void setValue(Object object) {
		if (object == null || (this.type == RemoteActionDeviceInfo.CATALOG_ID && !(object instanceof Integer))) {
			throw new IllegalArgumentException();
		}
		this.value = object;
	}
}
