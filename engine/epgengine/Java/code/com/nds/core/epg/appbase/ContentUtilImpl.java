/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.appbase
 *  File Name           :  ContentUtilImpl.java
 *  Author              :  Sunil Kumar R
 *  Originated          :
 *
 ******************************************************************************/
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
package com.nds.core.epg.appbase;

import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.ContentUtil;
import com.nds.epg.appbase.ContentUtilException;
import com.nds.epg.appbase.LocatorCreationParam;

public class ContentUtilImpl extends ContentUtil {

	/*
	 * This method fills locator from Identifier by content
	 * utility functions.
	 */
	public static void fillLocator(final String contentIdentifier,final  Locator locator){
		natFillLocator(contentIdentifier, locator);
	}

	/*
	 * This method fills locator from LocatorCreationParam by content
	 * utility functions.
	 */
	public static void fillLocator(final LocatorCreationParam locCreationParam, final Locator locator) throws ContentUtilException{
		final int status = natFillLocatorEx(locCreationParam, locator);
		if (status != JNI.OK) {
			throw new ContentUtilException(ContentUtilException.OPERATION_FAILED);
		}
	}

	/*
	 * This method gets locator type from Identifier.
	 */
	public static int getType(final String contentIdentifier){
		return natGetType(contentIdentifier);
	}

	/*
	 * This method gets locator object from Identifier.
	 */
	public static Locator getLocator(final String identifier){
		Locator loc = null;

		switch (ContentUtilImpl.getType(identifier)) {
		case Locator.LOCATOR_TYPE_DVB_EVENT:
		case Locator.LOCATOR_TYPE_DVB_REF_EVENT:
			loc = new DVBEventLocatorImpl();
			break;

		case Locator.LOCATOR_TYPE_IP_EVENT:
			loc = new IPEventLocatorImpl();
			break;

		case Locator.LOCATOR_TYPE_XTV_EVENT:
			loc = new XTVEventLocatorImpl();
			break;

		case Locator.LOCATOR_TYPE_GROUP_CONTENT:
		case Locator.LOCATOR_TYPE_LINK_EVENT:
			loc = new LocatorImpl();
			break;

		case Locator.LOCATOR_TYPE_DVB_SERVICE:
			loc = new DVBServiceLocatorImpl();
			break;

		default:
			break;
		}
		ContentUtilImpl.fillLocator(identifier, loc);

		return loc;
	}
	
	/*
	 * This method gets Locator object from LocatorCreationParam object.
	 */
	public Locator getLocator(final LocatorCreationParam locCreationParam) throws ContentUtilException {
		if (locCreationParam == null) {
			throw new IllegalArgumentException();
		}
		
		Locator loc = null;

		switch (locCreationParam.getLocType()) {
					
		case Locator.LOCATOR_TYPE_DVB_EVENT:
		case Locator.LOCATOR_TYPE_DVB_REF_EVENT:
			loc = new DVBEventLocatorImpl();
			break;

		case Locator.LOCATOR_TYPE_IP_EVENT:
			loc = new IPEventLocatorImpl();
			break;

		case Locator.LOCATOR_TYPE_LINK_EVENT:
			loc = new LocatorImpl();
			break;

		default:
			throw new ContentUtilException(ContentUtilException.INVALID_PARAM);
		}
		ContentUtilImpl.fillLocator(locCreationParam, loc);

		return loc;
	}

	/*
	 * Native Methods
	 */
	private static native int natFillLocator(String contentIdentifier, Locator locator);
	private static native int natFillLocatorEx(LocatorCreationParam locCreationParam, Locator locator);
	private static native int natGetType(String contentIdentifier);
}
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//