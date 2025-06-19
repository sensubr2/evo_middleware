/* ***************************************************************************
 *  Copyright (c) Synamedia
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  HouseholdInfo.java
 *  Author              :  Basavant
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.videoguard;

/**
 * The <code>HouseholdInfo</code> class is used to get the house hold info
 */

public final class HouseholdInfo {

	/**
	 * DRM domain ID
	 */
	private String domainId;

	/**
	 * House Hold ID
	 */
	private String householdId;

	/**
	 * Get DRM domain id of the box
	 * 
	 * @return domainId string
	 */
	public String getDRMDomainId() {
		return domainId;
	}

	/**
	 * Get house hold id of the subscriber
	 *
	 * @return house hold id string
	 */
	public String getHouseholdId() {
		return householdId;
	}
}