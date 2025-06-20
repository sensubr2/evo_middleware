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
 *  File Name           :  XTVNotificationHandler.java
 *  Author              :  Jatinder Pal
 *  Originated          :  Abstract class for Notifying XTV SI event through
 *  					   unified planner update interface  
 *  
 ******************************************************************************/
package com.nds.core.epg.xtvsi.plannerupdateproxy;

import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerListProvider;

abstract class XTVNotificationHandler {

	/* To maintain listener list */
	PlannerEventListenerListProvider listProvider;

	XTVNotificationHandler(PlannerEventListenerListProvider listProvider) {
		this.listProvider = listProvider;
	}

	/**
	 * To register listener with XTVManager for getting XTV SI update/record
	 * events
	 * 
	 * @param plannerNotificationMask
	 */
	abstract void register(int plannerNotificationMask);

	/**
	 * To deregister listener with XTVMnagaer
	 * 
	 * @param plannerNotificationMask
	 */
	abstract void deregister(int plannerNotificationMask);

	boolean isMaskAvailable(int mask1, int mask2) {
		boolean isAvailable = false;
		if ((mask1 & mask2) == mask2) {
			isAvailable = true;
		}
		return isAvailable;
	}
}
