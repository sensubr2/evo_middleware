//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_START]//
/* ***************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  DRMAStatus.java
 *  Author              :  Devendhiran S
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.videoguard;

/**
 * <code>DRMAStatus</code> provides an interface to get the current DRMA status
 * of the STB.
 */
public interface DRMAStatus {

	/**
	 * DRMA Status mentioning that the initialization of DRM in STB is failed.
	 */
	public static final int DRMA_STATUS_ERROR = 0x00;

	/**
	 * DRMA Status mentioning that the initialization of DRM in STB is finished.
	 */
	public static final int DRMA_STATUS_OK = 0x01;

	/**
	 * DRMA Status mentioning that DRM is activated and available for use.
	 */
	public static final int DRMA_STATUS_ACTIVATED = 0x02;

	/**
	 * DRMA Status mentioning that DRM needs communication with server.
	 */
	public static final int DRMA_STATUS_ONLINE_REQUIRED = 0x04;

	/**
	 * DRMA Status mentioning that DRM is failed to get its information from
	 * server.
	 */
	public static final int DRMA_STATUS_SERVER_ERROR = 0x08;

	/**
	 * DRMA Status mentioning that DRM is currently not active.
	 */
	public static final int DRMA_STATUS_NOT_ACTIVE = 0x10;

	/**
	 * Gets the current DRMA status of the STB.
	 *
	 * @return one of the {@link DRMAStatus}
	 */
	public int getStatus();
}
//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_END]//