/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPG engine                                           *
 *  Task/Module Name    :  com.nds.core.pluggable.device                        *
 *  File Name           :  StorageDeviceMode.java                               *
 *  Author              :  Kunal Kishor                                         *
 *  Originated          :                                                       *
 *  Description         :  Storage device modes                                 *
 *                      :                                                       *
 *******************************************************************************/
package com.nds.core.pluggable.device;

/**
 * <code>StorageDeviceMode</code> provides possible operation modes for a
 * storage device <br>
 * 
 * @see StorageDevice#getMode() <br>
 * @see StorageDevice#setMode(int, boolean) <br>
 */
public interface StorageDeviceMode extends DeviceMode {

	/**
	 * Constant which should be used to put the storage device in PVR mode. This
	 * informs XTV that PVR operations should be allowed on this storage device.
	 * This mode should be used for DVRLite boxes only.
	 * 
	 */
	public static final int PVR = 2;

	/**
	 * Constant which should be used to put the storage device in expansion
	 * mode. Expansion mode is to increase the hard disk space by connecting an
	 * external hard disk and enabling PVR operation like play back, etc. on
	 * that external disk. This mode should be used for PVR boxes only.
	 */
	public static final int EXPANSION = 3;

	/**
	 * Constant to notify the lower layers that User wants to use the NON- XTVFS
	 * disk for PVR functionality.This mode is set for notifying XTV and
	 * initiating format and validation.This mode should only be used by boxes
	 * which has deferred PVR functionality.
	 */
	public static final int INITIATE_PVR = 4;

	/**
	 * Constant to set the storage device to Media Playback mode. On setting the
	 * same mount of the device for USB media playback functionality is
	 * initiated.This mode should be used for boxes that support Media Playback
	 * feature.
	 */
	public static final int MEDIA_PLAYER = 5;
}
