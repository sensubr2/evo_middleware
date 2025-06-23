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
 *  Project Name        :  Unified planner update
 *  Task/Module Name    :  com.nds.core.epg.ppm.plannerupdateproxy
 *  File Name           :  PlannerUpdateManagerImpl.java
 *  Author              :  Jatinder Pal
 *  Originated          :  Implementation class for unified planner update interface
 *
 ******************************************************************************/
package com.nds.core.epg.ppm.plannerupdateproxy;

import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerManager;
import com.nds.epg.ppm.PlannerUpdateManager;

/**
 * The Class PlannerUpdateManagerImpl.
 */
public class PlannerUpdateManagerImpl extends PlannerUpdateManager {

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateManager#addPlannerEventListener(int,
	 * com.nds.epg.ppm.PlannerEventListener)
	 */
	public void addPlannerEventListener(int plannerNotificationMask,
			PlannerEventListener listener) {
		PlannerManager.getInstance().addPlannerEventListener(
				plannerNotificationMask, listener);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateManager#removePlannerEventListener(int,
	 * com.nds.epg.ppm.PlannerEventListener)
	 */
	public void removePlannerEventListener(int plannerNotificationMask,
			PlannerEventListener listener) {
		PlannerManager.getInstance().removePlannerEventListener(
				plannerNotificationMask, listener);
	}

}
