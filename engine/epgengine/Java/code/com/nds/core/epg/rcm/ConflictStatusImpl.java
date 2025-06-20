/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ConflictResolutionActionEventImpl.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Implementation class for conflict status response 
 *
 ******************************************************************************/
package com.nds.core.epg.rcm;

import com.nds.epg.rcm.ConflictStatus;

public class ConflictStatusImpl implements ConflictStatus {
	private String targetIdentifier;
	private int targetType;
	private int targetStatus;
	private int conflictTypeMask;

	/*
	 * Default constructor
	 */
	protected ConflictStatusImpl() {
		this.targetIdentifier = null;
		this.targetType = 0;
		this.targetStatus = ConflictStatus.TARGET_STATUS_FAILS;
		this.conflictTypeMask = 0;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.rcm.ConflictStatus#getTargetIdentifier()
	 */
	public String getTargetIdentifier() {
		return this.targetIdentifier;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.rcm.ConflictStatus#getTargetType()
	 */
	public int getTargetType() {
		return this.targetType;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.rcm.ConflictStatus#getTargetStatus()
	 */
	public int getTargetStatus() {
		return this.targetStatus;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.rcm.ConflictStatus#getConflictMask()
	 */
	public int getConflictMask() {
		return this.conflictTypeMask;
	}
}
