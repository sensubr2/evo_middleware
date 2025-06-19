/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.content.management
 *  File Name           :  AutoGroupCriteriaImpl.java
 *  Author              :  Asha Thampi
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   Oct 22 2012 12:00:02  $
 *
 ******************************************************************************/
package com.nds.core.epg.content.management;

import com.nds.epg.content.management.AutoGroupCriteria;
import com.nds.epg.si.event.EventCategory;

public class AutoGroupCriteriaImpl extends AutoGroupCriteria {
	/*
	 * This will be completed in the next phase
	 */
	private EventCategory evtCategory;
	private int eventFilterType;

	public void setEventCategory(final EventCategory evtCategory) {
		// To be implemented in the next phase
	}

	public EventCategory getEventCategory() {
		return evtCategory;
	}

	public void setEventFilterType(final int eventFilterType) {
		// To be implemented in the next phase
	}

	public int getEventFilterType() {
		return eventFilterType;
	}

}
