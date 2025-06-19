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
 *  File Name           :  ReminderEventImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.ppm;

import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerReminderEvent;

public class PlannerReminderEventImpl implements PlannerReminderEvent {
	private Locator loc;
	private int reminderType;

	protected PlannerReminderEventImpl() {
		// default constructor
	}

	protected PlannerReminderEventImpl(final int reminderType, final Locator loc) {
		this.reminderType = reminderType;
		this.loc = loc;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.ReminderEvent#getNotificationType()
	 */
	public int getNotificationType() {
		return this.reminderType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.ReminderEvent#getLocator()
	 */
	public Locator getLocator() {
		return this.loc;
	}
}