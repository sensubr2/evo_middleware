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
 *  Project Name        :  PPM
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Base event from which different planner events
 *                          are derived
 *  
 ******************************************************************************/
package com.nds.epg.ppm;

import com.nds.epg.appbase.Locator;

/**
 * <code>PlannerEvent</code> provides the application with an interface to
 * receive different kinds of planner notifications.
 * <p>
 * The PlannerEvent abstracts different types of planner notifications into a
 * single notification. Application can register for different kinds planner
 * notifications through
 * {@link PlannerManager#addPlannerEventListener(int, PlannerEventListener)}.
 * Application can register for the following planner events :
 * <li> {@link PlannerRecordEvent}
 * <li> {@link PlannerReminderEvent}
 * <li> {@link PlannerUpdateEvent}
 * <li> {@link PlannerSessionEvent}
 */
public interface PlannerEvent {

	/**
	 * Method to get the locator of the event or service for which event is
	 * being raised.
	 * 
	 * @return {@link Locator}
	 */

	public Locator getLocator();
}
