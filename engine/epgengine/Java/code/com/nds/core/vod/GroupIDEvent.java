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
 *  Project Name        :  VOD over CABLE
 *  Task/Module Name    :  VOD service Group ID information. 
 *  File Name           :  GroupIDEvent.java
 *  Author              :  SHIV KEDIA
 *
 ******************************************************************************/

package com.nds.core.vod;

/**
 * <P>
 * This Class is used to handle VOD serive group ID notification that are
 * triggered to indicate the status and <code>GroupIDInfo</code> for the VOD
 * session.
 * 
 * @see {@link CableSessionParam#acquireVODGroupIDInfo(int)}
 *      </P>
 */

public class GroupIDEvent {

	/* Status of Group ID Acquisation. */
	private int status;

	/* GroupIDInformation object */
	private GroupIDInfo info = null;

	/**
	 * public constructor : GroupIDEvent
	 * 
	 * @param status
	 * @param groupIDInfo
	 */
	protected GroupIDEvent(int status, GroupIDInfo groupIDInfo) {
		this.status = status;
		this.info = groupIDInfo;
	}

	/**
	 * This method will return the status of group id acquisition.
	 * 
	 * @return status An extended VOD GROUP ID status code constant. The
	 *         following values are supported:
	 *         {@link com.nds.core.vod.CableSessionParam#GROUP_ID_ACQ_STATUS_OK},
	 *         {@link com.nds.core.vod.CableSessionParam#GROUP_ID_ACQ_STATUS_NOT_OK},
	 *         {@link com.nds.core.vod.VODException #STATUS_GROUP_ID_NOT_ACQUIRED_YET},
	 *         {@link com.nds.core.vod.VODException #STATUS_NETWORK_CONNECTIVITY_LOST},
	 *         {@link com.nds.core.vod.VODException #STATUS_ASYNCHRONOUS},
	 *         {@link com.nds.core.vod.VODException #STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS},
	 */
	public int getStatus() {
		return this.status;
	}

	/**
	 * This method will return <code>GroupIDInfo</code> object.
	 * 
	 * @return GroupIDInfo object that contains group id and linkage service
	 *         referance.
	 * 
	 */
	public GroupIDInfo getGroupIDInfo() {
		return this.info;
	}

}
