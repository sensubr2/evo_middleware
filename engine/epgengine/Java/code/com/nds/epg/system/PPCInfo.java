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
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.system                                   *
 *  File Name           :  PPCInfo.java                                         *
 *  Author              :  Devendhiran Subbaiah                                 *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to store the PPC Information               *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.system;

import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * <p>
 * <code>PPCInfo</code> provides an interface for the PPC Information.
 * </p>
 *
 * <p>
 * It provides methods for the application to get the PPC related informations
 * like program id and state.
 * </p>
 */
public interface PPCInfo {

	/**
	 * Get the XTVEventLocator for the downloaded asset, which gets the PPC
	 * event.
	 * 
	 * @return XTVEventLocator
	 * 
	 */
	public XTVEventLocator getXtvEventLocator();

	/**
	 * Get the state of the PPC event which, may be one of the following, -
	 * PPC_STATE_ENOUGH_CONTENT_TO_PLAY - PPC_STATE_NOT_ENOUGH_CONTENT_TO_PLAY -
	 * PPC_STATE_DOWNLOAD_STOPPED
	 * 
	 * @return ppc state.
	 * 
	 */
	public int getPPCState();
}

