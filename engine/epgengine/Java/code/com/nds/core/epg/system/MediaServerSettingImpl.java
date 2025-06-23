/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO Systems             	            *
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.system								*
 *  File Name           :  MediaServerSettingImpl.java 			   			    *
 *  Author              :  Harish Bhat	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         : Allows EPG to get and set Media server settings       *
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system;

import com.nds.epg.system.MediaServerSetting;
import com.nds.epg.system.MediaServerType;

public class MediaServerSettingImpl implements MediaServerSetting {

	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_SERVER_UDN_MASK = 0x0001;

	private static final int COMMIT_SERVER_FRIENDLY_NAME_MASK = 0x0002;

	private static final int COMMIT_SERVER_TYPE_MASK = 0x0004;

	private String udn;
	private String friendlyName;
	private int type;

	/*
	 * masks to commit only the intended field in NVRAM
	 */
	private int serverSettingMask;

	public MediaServerSettingImpl() {
		serverSettingMask = COMMIT_NONE_MASK;
		type = MediaServerType.UNKNOWN_SERVER;
		udn = null;
		friendlyName = null;
	}

	public void setUDN(final String udn) {
		this.serverSettingMask |= COMMIT_SERVER_UDN_MASK;
		this.udn = udn;
	}

	public void setFriendlyName(final String friendlyName) {
		this.serverSettingMask |= COMMIT_SERVER_FRIENDLY_NAME_MASK;
		this.friendlyName = friendlyName;
	}

	public void setMediaServerType(final int type)
			throws IllegalArgumentException {
		if ((type != MediaServerType.MRDVR_SERVER)
				&& (type != MediaServerType.MEDIAGATEWAY_SERVER)) {
			throw new IllegalArgumentException();
		}
		this.serverSettingMask |= COMMIT_SERVER_TYPE_MASK;
		this.type = type;

	}

	public String getUDN() {
		return this.udn;
	}

	public String getfriendlyName() {
		return this.friendlyName;
	}

	public int getMediaServerType() {
		return this.type;
	}

	public boolean isServerMask() {
		boolean isServerMask = true;
		
		if (this.serverSettingMask == 0) {
			isServerMask =  false;
		}
		return isServerMask;
	}
}
