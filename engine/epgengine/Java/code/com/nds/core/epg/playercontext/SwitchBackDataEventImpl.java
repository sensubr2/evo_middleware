//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Switch Back                                          *
 *  Task/Module Name    :  com.nds.core.epg.playercontext                       *
 *  File Name           :  SwitchBackDataEventImpl.java                         *
 *  Author              :  Kunal Kishor                                         *
********************************************************************************/
package com.nds.core.epg.playercontext;

import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.SwitchBackDataEvent;

public class SwitchBackDataEventImpl extends PlayerContextEventImpl implements
		SwitchBackDataEvent {

	private static final int SERVICE_TYPE_SWICH_OVER = 0;
	private static final int SERVICE_TYPE_SWICH_BACK = 1;

	protected SwitchBackDataEventImpl(final int contextID) {
		super(contextID);
	}

	public Locator getSwitchOverServiceLocator() throws InvalidLocatorException {
		final DVBServiceLocatorImpl servLoc = new DVBServiceLocatorImpl();
		if (JNI.OK != natGetService(this.contextID,
				SERVICE_TYPE_SWICH_OVER, servLoc)) {
			throw new InvalidLocatorException(0, "Service not found");
		}
		return servLoc;
	}

	public Locator getServiceLocator() throws InvalidLocatorException {
		final DVBServiceLocatorImpl servLoc = new DVBServiceLocatorImpl();
		if (JNI.OK != natGetService(this.contextID,
				SERVICE_TYPE_SWICH_BACK, servLoc)) {
			throw new InvalidLocatorException(0, "Service not found");
		}
		return servLoc;
	}

	public int getType() {
		return PlayerContextEventType.EVENT_TYPE_SWITCH_BACK;
	}

	private static native int natGetService(int contextId,
			int serviceType, DVBServiceLocatorImpl servLoc);
}
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//