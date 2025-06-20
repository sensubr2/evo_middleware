/********************************************************************************
 *           Copyright (c) 2019 Synamedia. All rights reserved.                 *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in Synamedia.                       *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        : EPG Engine                                            *
 *  Task/Module Name    : com.nds.core.epg.system.dda                           *
 *  File Name           : DDADataLogImpl.java                                   *
 *  Author              : Basavantakumar                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :This class(Detect Distrupt Agent Impl) implements      *
 *                       DDADataLog interface                                   *
 *                                                                              *
 ********************************************************************************/
package com.nds.core.epg.system.dda;

import com.nds.epg.system.dda.DDADataLog;
import com.nds.epg.system.dda.DDAData;
import com.nds.epg.system.dda.DDAAction;

public class DDADataLogImpl implements DDADataLog {

	/* Default constructor */
	public DDADataLogImpl() {
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.system.dda.DDADataLog#logDDAData(data)
	 */
	public void logDDAData(DDAData data) throws IllegalArgumentException {
		if ((data == null) || (data.getActionId() == DDAAction.ACTION_NONE) ||
			(data.getAOCC() == DDAAction.AOCC_NONE)) {
			throw new IllegalArgumentException();
		}
		natLogDDAData(data);
	}

	/* Native functions */
	private native void natLogDDAData(DDAData data);
}

