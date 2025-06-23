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
 *  File Name           :  MoCADiagnostics.java                                 *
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

import com.nds.epg.diagnostics.DiagnosticsException;

/**
 * <p>
 * <code>MoCADiagnostics</code> Interface provides information related to MoCA
 * Feature.
 * </p>
 */
public interface MoCADiagnostics {

	/**
	 * Gets the MoCA Network information.
	 * {@link com.nds.epg.moca.MoCANetworkInfo}
	 *
	 * @return MoCANetworkInfo object
	 */
	public MoCANetworkInfo getNetworkInfo() throws DiagnosticsException;

	/**
	 * Gets the MoCA Interface information.
	 * {@link com.nds.epg.moca.MoCAInterfaceInfo}
	 *
	 * @return MoCAInterfaceInfo object
	 */
	public MoCAInterfaceInfo getInterfaceInfo() throws DiagnosticsException;
	
	/**
	 * Gets the MoCA Network information.
	 * {@link com.nds.epg.moca.MoCADeviceInfo}
	 *
	 * @return MoCADeviceInfo object
	 */
	public MoCADeviceInfo getDeviceInfo() throws DiagnosticsException;

}
