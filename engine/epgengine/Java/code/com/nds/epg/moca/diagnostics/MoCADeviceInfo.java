/********************************************************************************
 *            Copyright (c) 2014          Cisco Systems                         *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPG engine                                           *
 *  Task/Module Name    :  com.nds.epg.moca.diagnostics                         *
 *  File Name           :  MoCADeviceInfo.java                                  *
 *  Author              :  Madesh                                               *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface                                            *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.moca.diagnostics;

/**
 * <p>
 * <code>MoCADeviceInfo</code> Interface provides information related to MoCA
 * Device.
 * </p>
 */
public interface MoCADeviceInfo {

	/**
	 * Method to return the MoCA Hardware Version.
	 *
	 * @return string value. MoCA Hardware Version.
	 */
	public byte[] getHWVersion();

	/**
	 * Method to return the MoCA Vendor ID.
	 *
	 * @return string value. MoCA Vendor ID.
	 */
	public byte[] getVendorId();

	/**
	 * Method to return the MoCA Last Operation Freq.
	 *
	 * @return int value. MoCA Last Operation Freq in MHZ.
	 */
	public int getLOFFreqMHz();

	/**
	 * Method to return the MoCA Link Status.
	 *
	 * @return int value. MoCA Link Status.
	 * allowed values {@link #MoCAConstants.INTERFACE_STATE_LINK_UP}
	 * {@link #MoCAConstants.INTERFACE_STATE_LINK_DOWN}
	 * {@link #MoCAConstants.INTERFACE_STATE_LINK_SEARCHING}
	 * {@link #MoCAConstants.INTERFACE_STATE_LINK_CLOSING}
	 * {@link #MoCAConstants.INTERFACE_STATE_LINK_RESETTING}
	 * {@link #MoCAConstants.INTERFACE_STATE_LINK_IDLE}
	 * {@link #MoCAConstants.INTERFACE_STATE_LINK_STANDBY}
	 * {@link #MoCAConstants.INTERFACE_STATE_LINK_SLEEP}
	 */
	public int getLinkStatus();

	/**
	 * Method to return the MoCA Specification Version supported.
	 *
	 * @return int value. MoCA Specification Version supported.
	 * allowed values {@link #MoCAConstants.SPEC_VERSION_1_0}
	 * {@link #MoCAConstants.SPEC_VERSION_1_1}
	 * {@link #MoCAConstants.SPEC_VERSION_2_0}
	 */
	public int getMoCAVersionSupported();

}
