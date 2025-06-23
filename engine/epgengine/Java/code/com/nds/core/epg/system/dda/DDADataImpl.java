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
 *  File Name           : DDADataImpl.java  DDA->Detect Distrupt Agent          *
 *  Author              : Basavantakumar                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : This interface gives the methods to set the dda data  *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.system.dda;

import com.nds.epg.system.dda.DDAData;
import com.nds.epg.system.dda.DDAAction;

public class DDADataImpl implements DDAData {

	/*
	 * Holds the action id.
	 */
	private int actionId;

	/*
	 * Holds the channel change reason.
	 */
	private int actOfChange;

	/* Default constructor */
	public DDADataImpl() {
		this.actionId = DDAAction.ACTION_NONE;
		this.actOfChange = DDAAction.AOCC_NONE;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.system.dda.DDAData#setActionId(int)
	 */
	public void setActionId(int actionId) throws IllegalArgumentException {
		if (actionId != DDAAction.ACTION_CHANNEL_CHANGE) {
			throw new IllegalArgumentException();
		}
		this.actionId = actionId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.system.dda.DDAData#setAOCC(int)
	 */
	public void setAOCC(int actofChange) throws IllegalArgumentException {
		if ((this.actionId != DDAAction.ACTION_CHANNEL_CHANGE) &&
			((actofChange < DDAAction.AOCC_POWER_ON) ||
			(actofChange > DDAAction.AOCC_PF_BANNER))) {
			throw new IllegalArgumentException();
		}
		this.actOfChange = actofChange;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.system.dda.DDAData#getActionId()
	 */
	public int getActionId() {
		return this.actionId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.system.dda.DDAData#getAOCC()
	 */
	public int getAOCC() {
		return this.actOfChange;
	}
}

