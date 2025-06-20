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
 *  Task/Module Name    :  com.nds.core.epg.system                              *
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

package com.nds.core.epg.system;

import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.system.PPCInfo;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * <p>
 * <code>PPCInfoImpl</code> is the implementation of <code>PPCInfo</code>
 * interface.
 * </p>
 * 
 * <p>
 * Locator interface for the XTVEvent.
 * </p>
 */
public class PPCInfoImpl implements PPCInfo {

	/**
	 * Program Id of the PPC event.
	 */
	private int programId;

	/**
	 * State of the PPC event.
	 */
	private int ppcState;

	/**
	 * private default constructor
	 * 
	 */
	protected PPCInfoImpl() {
		this.programId = 0;
		this.ppcState = 0;
	}

	protected PPCInfoImpl(final int progId, final int state) {
		this.programId = progId;
		this.ppcState = state;
	}

	public XTVEventLocator getXtvEventLocator() {
		return new XTVEventLocatorImpl(programId);
	}

	public int getPPCState() {
		return this.ppcState;
	}
}
