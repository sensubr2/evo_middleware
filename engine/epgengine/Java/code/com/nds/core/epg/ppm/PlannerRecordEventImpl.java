/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.ppm
 *  File Name           :  RecordEventImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.ppm;

import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerRecordEvent;

public class PlannerRecordEventImpl implements PlannerRecordEvent {
	private Locator loc;
	private int recordType;
	private int recordReason;

	protected PlannerRecordEventImpl() {
		// default constructor
	}

	protected PlannerRecordEventImpl(final int recordType, final Locator loc,
			final int recordReason) {
		this.recordType = recordType;
		this.loc = loc;
		this.recordReason = recordReason;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.RecordEvent#getNotificationType()
	 */
	public int getNotificationType() {
		return this.recordType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.RecordEvent#getLocator()
	 */
	public Locator getLocator() {
		return this.loc;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.RecordEvent#getRecordReasonCode()
	 */
	public int getRecordReasonCode() {
		return this.recordReason;
	}
}