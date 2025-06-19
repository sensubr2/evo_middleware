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
 *  File Name           :  MoCANetworkInfo.java                                 *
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
 * <code>MoCANetworkInfo</code> Interface provides information related to MoCA
 * Network.
 * </p>
 */
public interface MoCANetworkInfo {

	/**
	 * Method to return the MoCA Network Coordinator Node ID.
	 *
	 * @return int value. MoCA Network Coordinator Node ID.
	 */
	public int getNCNodeId();

	/**
	 * Method to return the MoCA Number of Nodes(number of STB's in network).
	 *
	 * @return int value. MoCA Number of Node.
	 */
	public int getNumberOfNodes();

	/**
	 * Method to return the MoCA Specification Version used.
	 *
	 * @return int value. MoCA Version Number.
	 * allowed values {@link #MoCAConstants.SPEC_VERSION_1_0}
	 * {@link #MoCAConstants.SPEC_VERSION_1_1}
	 * {@link #MoCAConstants.SPEC_VERSION_2_0}
	 */
	public int getMoCAVersionUsed();

}
