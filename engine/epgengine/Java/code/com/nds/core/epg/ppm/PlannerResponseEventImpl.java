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
 *  File Name           :  PlannerResponseEventImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.ppm;

import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerResponseExtraData;
import com.nds.epg.system.DiskDuration;
import com.nds.epg.system.DiskSpace;

public class PlannerResponseEventImpl implements PlannerResponseEvent {

	private PlannerRequest requestor;
	private int reqStatus;
	private PlannerResponseExtraData extraData = null;

	protected PlannerResponseEventImpl() {
		// default constructor
	}

    protected PlannerResponseEventImpl(final PlannerRequest requestor,
			final int reqStatus, final Locator locator, final int conflictMask) {
		this.reqStatus = reqStatus;
		this.requestor = requestor;
		this.extraData = new PlannerResponseExtraDataImpl(locator, conflictMask);
	}

    protected PlannerResponseEventImpl(final PlannerRequest requestor,
			final int reqStatus, final DiskSpace[] diskSpace, final DiskSpace[] diskspace, final DiskDuration[] diskDuration) {
		this.reqStatus = reqStatus;
		this.requestor = requestor;
		this.extraData = new PlannerResponseExtraDataImpl(diskSpace, diskDuration);
	}
    
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerResponseEvent#getRequestStatus()
	 */
	public int getRequestStatus() {
		return this.reqStatus;
	}

	public PlannerRequest getPlannerRequest() {
		return this.requestor;
	}

	public PlannerResponseExtraData getExtraData() {
		return this.extraData;
	}
}
