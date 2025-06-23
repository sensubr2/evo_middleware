/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.system.remoteAction					*
 *  File Name           :  RemoteActionResponceEventImpl.java    				*
 *  Author              :  Anoop Samar                                    	   	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Object contains remote action response data        	*
 *                                                                            	*
 ****************************************************************************** */

package com.nds.core.epg.system.remoteaction;

import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.Locator;
import com.nds.epg.system.remoteaction.RemoteActionDataEvent;
import com.nds.epg.system.remoteaction.RemoteActionManager;
import com.nds.epg.system.remoteaction.RemoteActionResponseEvent;

public class RemoteActionResponseEventImpl extends RemoteActionResponseEvent {

	private RemoteActionDataEvent dataEvent;
	private Locator locator;
	private Object responseobject;
	private int status;
	private int reason;
	

	public RemoteActionResponseEventImpl() {
		this.dataEvent = new RemoteActionDataEventImpl();
		this.locator = new XTVEventLocatorImpl();
		this.status = RemoteActionManager.STATUS_FAILURE;
		this.reason = RemoteActionManager.FAILURE_REASON_NONE;
		this.responseobject = null;
	}

	public int getStatus() {
		return this.status;
	}

	public int getReason() {
		return this.reason;
	}

	public Locator getResponseLocator() {
		return this.locator;
	}

	public RemoteActionDataEvent getRemoteActionDataEvent() {
		return this.dataEvent;
	}

	public void setStatus(final int status) {
		if ((status < RemoteActionManager.STATUS_SUCCESS)
				&& (status > RemoteActionManager.STATUS_FAILURE)) {
			throw new IllegalArgumentException();
		}
		this.status = status;
	}

	public void setReason(final int reason) {
		if ((reason < RemoteActionManager.FAILURE_REASON_UNKNOWN)
				&& (reason > RemoteActionManager.FAILURE_REASON_PURCHASE_PROBLEM)) {
			throw new IllegalArgumentException();
		}
		this.reason = reason;
	}

	public void setRemoteActionDataEvent(final RemoteActionDataEvent event) {
		if (event == null) {
			throw new IllegalArgumentException();
		}
		this.dataEvent = event;
	}

	public void setResponseLocator(final Locator locator) {
		if (locator == null) {
			throw new IllegalArgumentException();
		} else if (locator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT) {
			throw new IllegalArgumentException();
		}
		this.locator = locator;
	}
	
	public void setResponseData(Object object){
		if (object == null){
			throw new IllegalArgumentException();
		}
		this.responseobject = object;
	}
}
