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
 *  Task/Module Name    :  com.nds.core.epg.system									*
 *  File Name           :  UPNPDeviceSettingsImpl.java 			   					*
 *  Author              :  Chinnusamy R	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :        			                                    *
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */

//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]//
package com.nds.core.epg.system;

import com.nds.epg.system.UPNPDeviceSettings;

public class UPNPDeviceSettingsImpl implements UPNPDeviceSettings {

	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_ENABLE_SERVICES_MASK = 0x0001;

	private static final int COMMIT_FRIENDLY_NAME_MASK = 0x0002;

	private String friendlyName;

	private int enabledServices;

	/*
	 * mask to commit only the intended field in NVRAM
	 */
	private int commitMask;

	private boolean isFriendlyNameSetByUser;

	public UPNPDeviceSettingsImpl() {
		commitMask = COMMIT_NONE_MASK;
		enabledServices = 0;
		friendlyName = null;
		isFriendlyNameSetByUser = false;
	}

	public void enableServices(final int upnpServiceTypes, final boolean enable) {
		commitMask |= COMMIT_ENABLE_SERVICES_MASK;

		/*
		 * Masks are set to 1 (ORed) with currently enabled service masks if
		 * 'enable' is 'TRUE', and reset to 0 if enable is 'FASLE'.
		 * 
		 * For Example: Current enabled service masks are '0111 0000' 1. user
		 * requests to enable SRS services by giving the input params
		 * >'upnpServiceTypes = (UPNP_SERVICE_MEDIASERVER_SRS_MASK |
		 * UPNP_SERVICE_MEDIASERVER_AVT_MASK | UPNP_SERVICE_MEDIASERVER_CM_MASK
		 * | UPNP_SERVICE_MEDIASERVER_CDS_MASK)' > 'enable = TRUE' so the
		 * currently enabled services in cache will be '0111 1111'
		 * 
		 * 2. if user requests to disable SRS masks the input params shall be
		 * >'upnpServiceTypes = (UPNP_SERVICE_MEDIASERVER_SRS_MASK |
		 * UPNP_SERVICE_MEDIASERVER_AVT_MASK | UPNP_SERVICE_MEDIASERVER_CM_MASK
		 * | UPNP_SERVICE_MEDIASERVER_CDS_MASK)' > 'enable = FALSE' so the
		 * currently enabled services in cache will be '0111 0000'
		 */
		if (true == enable) {
			this.enabledServices |= upnpServiceTypes;
		} else {
			this.enabledServices &= (~upnpServiceTypes);
		}
	}

	public int getCurrentlyEnabledServices() {
		return this.enabledServices;
	}

	public void setFriendlyName(final String name) {
		commitMask |= COMMIT_FRIENDLY_NAME_MASK;
		this.friendlyName = name;
	}

	public String getFriendlyName() {
		return this.friendlyName;
	}

	public boolean isFriendlyNameSetByUser(){
		return this.isFriendlyNameSetByUser;
	}

	public int getCommitMask() {
		return this.commitMask;
	}

	public void clearCommitMask() {
		this.commitMask = COMMIT_NONE_MASK;
	}
}
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]//

