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
 *  Task/Module Name    :  com.nds.core.epg.stream                              *
 *  File Name           :  SwitchBackDataEventImpl.java                         *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.epg.stream;

import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.stream.SwitchBackDataEvent;


public class SwitchBackDataEventImpl implements SwitchBackDataEvent{

	private static final int SERVICE_TYPE_SWICH_OVER = 0;
	private static final int SERVICE_TYPE_SWICH_BACK = 1;

	public Locator getSwitchOverServiceLocator() throws InvalidLocatorException {
		final DVBServiceLocatorImpl servLoc = new DVBServiceLocatorImpl();
		if (JNI.OK != natGetService(SERVICE_TYPE_SWICH_OVER, servLoc)) {
			throw new InvalidLocatorException(0,
					"Service not found");
		}
		return servLoc;
	}

	public Locator getServiceLocator() throws InvalidLocatorException {
		final DVBServiceLocatorImpl servLoc = new DVBServiceLocatorImpl();
		if (JNI.OK != natGetService(SERVICE_TYPE_SWICH_BACK, servLoc)) {
			throw new InvalidLocatorException(0, "Service not found");
		}
		return servLoc;
	}

	private static native int natGetService(
			int serviceType, DVBServiceLocatorImpl servLoc);
}
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//