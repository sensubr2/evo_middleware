/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  vod over Cable
 *  Task/Module Name    :  com.nds.core.vod.GroupIDInfo class
 *  File Name           :  GroupIDInfo.java
 *  Author              :  SHIV KEDIA 
 *  Originated          :  VOD service group discovery Information 
 *
 ******************************************************************************/

package com.nds.core.vod;

/**
 * 
 * <code> GroupIDInfo </code> class provide information associated with cable
 * service group id.
 * 
 */
public class GroupIDInfo {

	/* Service url */
	private String serviceURL;

	/* private member for service group ID. */
	private int groupID;

	/* private member for VOD Barker TS */
	private int barkerTSID;

	/*
	 * Default constructor
	 */
	protected GroupIDInfo() {
		this.groupID = -1;
		this.barkerTSID = -1;
		this.serviceURL = null;
	}

	protected GroupIDInfo(int groupID, int barkerTSID, String url) {
		this.groupID = groupID;
		this.serviceURL = url;
		this.barkerTSID = barkerTSID;
	}

	/**
	 * Get the VOD service group id.It is service group ID. This group id is
	 * calculated using service mask got as a part of linkage descriptor from
	 * NIT. This service group id has to be supplied during the VOD session
	 * creation process, for the head-end to identify the VOD service group the
	 * STB belongs to & thereby determine the resources that can be used for the
	 * VOD session.
	 * 
	 * @return groupID as a int. This method will return -1 if no group ID
	 *         information is available.
	 */
	public int getGroupID() {

		return this.groupID;
	}

	/**
	 * Get the VOD Barker TS ID.
	 * 
	 * @return barkerTSID as a long. This method will return -1 if no group ID
	 *         information is available.
	 */
	public int getBarkerTSID() {

		return this.barkerTSID;
	}

	/**
	 * Returns the DVB URL as a string.
	 * 
	 * @see {@link com.nds.core.ServiceSelection} for DVB URL format
	 * 
	 * @return Object - a string object that has the details of DVB URL.
	 * 
	 * @throws VODException
	 *             if service referance is not available.
	 * 
	 */
	public String getServiceURL() throws VODException {
		if (this.serviceURL == null) {
			throw new VODException(VODException.VOD_ERROR_UNKNOWN,
					"Error in getting Service URL");
		}
		return this.serviceURL;
	}

}
