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
 *  Project Name        :  Unified planner update
 *  Task/Module Name    :  com.nds.core.epg.xtvsi.plannerupdateproxy
 *  File Name           :  PlannerRecordEventImpl.java
 *  Author              :  Jatinder Pal
 *  Originated          :  Implementation class for unified interface PlannerRecordEvent 
 *  
 ******************************************************************************/
package com.nds.core.epg.xtvsi.plannerupdateproxy;

import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.si.event.EventLocator;

/**
 * The Class PlannerRecordEventImpl, implementation class for unified planner
 * event record update interface <code>PlannerRecordEvent</code>
 * <p>
 * To avoid having two implementations in EPG for listening planner events
 * through XTVManagaer/PPMManager, unified planner listeners being implemented
 * in XTVSI package. <code>XTVRecordNotificationHandler</code> makes
 * <code>PlannerRecordEvent</code> from XTVmanager record listener
 * </p>
 */
class PlannerRecordEventImpl implements PlannerRecordEvent {

	private EventLocator eventLocator;
	private int recordReasonCode;
	private int notificationType;

	PlannerRecordEventImpl(EventLocator eventLocator, int notificationType,
			int recordReasonCode) {
		this.eventLocator = eventLocator;
		this.notificationType = notificationType;
		this.recordReasonCode = recordReasonCode;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerRecordEvent#getNotificationType()
	 */
	public int getNotificationType() {
		return notificationType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerRecordEvent#getRecordReasonCode()
	 */
	public int getRecordReasonCode() {
		return recordReasonCode;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerEvent#getLocator()
	 */
	public Locator getLocator() {
		return eventLocator;
	}
}
