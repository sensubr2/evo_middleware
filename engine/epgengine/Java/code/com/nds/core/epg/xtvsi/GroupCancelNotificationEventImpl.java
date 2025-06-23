/* ***************************************************************************
 *  Copyright (c) 2011  : Cisco.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco SPVTG. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.xtvsi
 *  File Name           :  GroupCancelNotificationEventImpl.java
 *  Author              :  Guruprasad Jois
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.xtvsi;

import com.nds.epg.appbase.Locator;
import com.nds.epg.xtvsi.GroupCancelNotificationEvent;

public class GroupCancelNotificationEventImpl implements GroupCancelNotificationEvent {
	
	/**
	 * Locator of the group event.
	 */
	private Locator locator;

	public GroupCancelNotificationEventImpl(final Locator locator) {
		this.locator = locator;
	}
	
	/**
	 * Returns the locator of the Group Event which got deleted.
	 *
	 * @return {@link Locator}
	 */
	public Locator getLocator() {
		return this.locator;
	}	
}