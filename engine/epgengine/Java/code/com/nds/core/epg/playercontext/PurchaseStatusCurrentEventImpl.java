/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  DRM                                                  *
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  PurchaseStatusCurrentEvent.java                      *
 *  Author              :  Bharathi S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with purchase status of current event                 *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.playercontext.PurchaseStatusCurrentEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.videoguard.PurchaseStatus;
import com.nds.epg.videoguard.VideoGuardManager;

public class PurchaseStatusCurrentEventImpl extends CADRMStatusEventImpl
		implements PurchaseStatusCurrentEvent {

	protected PurchaseStatus purchaseStatus;

	private native int natGetPurchaseStatus(int contextID);

	private native int natGetLocator(int contextID, Locator locator);

	protected PurchaseStatusCurrentEventImpl() {
		this.purchaseStatus = null;
		this.encryptionType = 0;
	}

	protected PurchaseStatusCurrentEventImpl(final int contextID)
			throws PlayerContextException {
		super(contextID);
		if (JNI.OK != natGetPurchaseStatus(contextID)) {
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		}
	}

	public int getContentProtectionScheme() {
		return this.encryptionType;
	}

	public int getType() {
		return PlayerContextEventType.EVENT_TYPE_PURCHASE_STATUS;
	}

	public PurchaseStatus getStatus() throws PlayerContextException {
		this.purchaseStatus = VideoGuardManager.getInstance().getPurchaseStatus();
		 
		if (JNI.OK != natGetPurchaseStatus(contextID)) {
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		}
		return this.purchaseStatus;
	}

	public Locator getLocator() throws PlayerContextException {
		Locator locator = null;
		int locType = 0;

		locator =  this.getPlayerContext().getLocator() ;
		if(null != locator) {
			locType = locator.getType();
		} else {
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		}
		if ( locType == Locator.LOCATOR_TYPE_DVB_EVENT) {
			locator = new DVBEventLocatorImpl();
		} else if ((locType == Locator.LOCATOR_TYPE_XTV_EVENT)) {
            /* the else part will currently not happen as we have only LIVE for PIP context */
			locator = new XTVEventLocatorImpl();
		}
		if ((null != locator)
				&& (JNI.OK != natGetLocator(this.contextID, locator))) {
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		}
		return locator;
	}
}

