/* ******************************************************************************
 *           Copyright (c) 2015       : Cisco Video Technology             		*
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  PiP                                                  *
 *  Task/Module Name    :  com.nds.epg.videoguard                            	*
 *  File Name           :  DRMActiveServices.java                               *
 *  Author              :  Surendra Singh                                       *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with DRM Active Services Constant  *
 *                          									                *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.videoguard;

public interface DRMActiveServices {
	/**
	 * Constant for DRM Active Service Type NONE.
	 */
	public static final int DRM_ACTIVE_SERVICE_NONE = 0x00000000;

	/**
	 * Constant for DRM Active Service Type PVR (Live, Recording, Play back
	 * etc.).
	 */
	public static final int DRM_ACTIVE_SERVICE_PVR = 0x00000001;

	/**
	 * Constant for DRM Active Service Type HomeNetwork SAC (Secure channel
	 * communication between devices in home network).
	 */
	public static final int DRM_ACTIVE_SERVICE_HN_SAC = 0x00000002;

	/**
	 * Constant for DRM Active Service Type Headend SAC(Secure channel
	 * communication between device and DRM headend).
	 */
	public static final int DRM_ACTIVE_SERVICE_HEADEND_SAC = 0x00000004;

	/**
	 * Constant for DRM Active Service Type Gateway (Gateway functionality -
	 * Ability to securely send broadcast content to another device, in addition
	 * to PVR functionality).
	 */
	public static final int DRM_ACTIVE_SERVICE_GW = 0x00000008 | DRM_ACTIVE_SERVICE_HN_SAC;

	/**
	 * Constant for DRM Active Service Type OTT (Over-The-Top functionality -
	 * ability to securely acquire content from the headend).
	 */
	public static final int DRM_ACTIVE_SERVICE_OTT = 0x00000010 | DRM_ACTIVE_SERVICE_HEADEND_SAC;
}
