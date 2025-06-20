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
 *  File Name           :  MoCAInterfaceInfo.java                               *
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
 * <code>MoCAInterfaceInfo</code> Interface provides information related to MoCA
 * Interface.
 * </p>
 */
public interface MoCAInterfaceInfo {

	/**
	 * Method to return the MoCA Interface Globally Unique Identifier.
	 *
	 * @return string value. MoCA Interface Globally Unique Identifier.
	 */
	public byte[] getGUID();

	/**
	 * Method to return the MoCA Driver Software Version.
	 *
	 * @return string value. MoCA Driver Software Version.
	 */
	public byte[] getDriverVersion();

	/**
	 * Method to know  that this STB  is acting as  Network Coordinator Node or not.
	 *
	 * @return boolean. true if MoCA Interface is a Network Coordinator Node.
	 */
	public boolean isNodeNC();

	/**
	 * Method to return the MoCA Channel Freq.
	 *
	 * @return int value. MoCA Channel Freq in MHZ.
	 */
	public int getChFreqMHz();

	/**
	 * Method to return whether MoCA encryption(privacy) mode.
	 *
	 * @return current encryption mode used.
	 * allowed values. {@link #MoCAConstants.MOCA_ENCRYPTION_MODE_ENABLED}
	 *         {@link #MoCAConstants.MOCA_ENCRYPTION_MODE_DISABLED}
	 */
	public int getEncryptionMode();

	/**
	 * Method to return the MoCA Transmitted Packet count.
	 *
	 * @return int value. MoCA Transmitted Packet count.
	 */
	public int getTxPktCount();

	/**
	 * Method to return the MoCA Received Packet count.
	 * 
	 * @return int value. MoCA Received Packet count.
	 */
	public int getRxPktCount();

	/**
	 * Method to return the MoCA Error Packet count.
	 *
	 * @return int value. MoCA Error Packet count.
	 */
	public int getErrPktCount();

}