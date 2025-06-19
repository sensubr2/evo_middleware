/********************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  OTTDrm                                               *
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  PurchaseStatusFutureEventImpl.java                  *
 *  Author              :  Bharathi S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with purchase status of future event                 *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.videoguard;

import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.videoguard.PurchaseStatus;
import com.nds.epg.videoguard.PurchaseStatusFutureEvent;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.epg.videoguard.VideoGuardStatusEvent;

public class PurchaseStatusFutureEventImpl extends VideoGuardStatusEventImpl
		implements PurchaseStatusFutureEvent {

	protected PurchaseStatus purchaseStatus;
	protected int messageNumber = 0;	

	private native int natGetFutureEventLocator(Locator locator);

	 PurchaseStatusFutureEventImpl(final int status, final int messageID){
		 super(messageID);
		this.messageNumber = messageID;
        this.purchaseStatus = new PurchaseStatusImpl(status, PurchaseStatus.NONE);
	}

	public int getType() {
		return VideoGuardStatusEvent.EVENT_TYPE_PURCHASE_STATUS;
	}

	public PurchaseStatus getStatus() {
		return this.purchaseStatus;
	}

	public Locator getLocator() throws VideoGuardException {

		Locator locator = null;

		locator = new DVBEventLocatorImpl();
		if ((null != locator) && (JNI.OK != natGetFutureEventLocator(locator))) {
			throw new VideoGuardException();
		}
		return locator;
	}

	public VideoGuardMessage getMessage() {
		return new VideoGuardMessageImpl(this.messageNumber);
	}
}

