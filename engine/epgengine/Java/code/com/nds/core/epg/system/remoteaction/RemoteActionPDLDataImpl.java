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
 *  File Name           :  RemoteActionPDLDataImpl.java    						*
 *  Author              :  Anoop Samar                                    	   	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Object contains PDL remote action request data  		*
 *                                                                            	*
 ****************************************************************************** */
package com.nds.core.epg.system.remoteaction;

import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.system.remoteaction.RemoteActionPDLData;
import com.nds.epg.xtvsi.XTVEventLocator;

public class RemoteActionPDLDataImpl implements RemoteActionPDLData {

	private byte[] fecm;
	private byte[] pin;
	private Locator locator;
	private long offerId;
	private int purchaseRequired;

	protected RemoteActionPDLDataImpl() {
		this.locator = new IPEventLocatorImpl();
		this.fecm = null;
		this.pin = null;
		this.purchaseRequired = 0;
		this.offerId = 0;
	}

	protected RemoteActionPDLDataImpl(final XTVEventLocator loc) {
		this.locator = loc;
		this.fecm = null;
		this.pin = null;
		this.purchaseRequired = 0;
		this.offerId = 0;
	}

	public boolean isPurchaseRequired() {
		return (this.purchaseRequired == JNI.TRUE) ? true : false;
	}

	public Locator getEventlocator() {
		return this.locator;
	}

	public byte[] getFECM() {
		return this.fecm;
	}

	protected void setEventlocator(final Locator loc) {
		this.locator = loc;
	}

	public long getOfferId() {
		return this.offerId;
	}

	public byte[] getPIN() {
		return this.pin;
	}
}
