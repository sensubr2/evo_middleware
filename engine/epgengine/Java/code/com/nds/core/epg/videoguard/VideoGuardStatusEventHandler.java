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
 *  Task/Module Name    :  com.nds.epg.videoguard                            	*
 *  File Name           :  VideoGuardStatusEventHandler.java							*
 *  Author              :  Bharathi S                                        	*
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with VideoGuard event Status  		*
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.core.epg.videoguard;

import java.util.Vector;

import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardStatusEvent;
import com.nds.epg.videoguard.VideoGuardStatusListener;

public final class VideoGuardStatusEventHandler {
	private static VideoGuardStatusEventHandler videoGuardStatusCallBack = null;
	private Vector notifyVideoGuardEventList = null;
	private int handlerState;

	public void notifyVideoGuardStatus(final int eventType, final int status, final int messageNumber ) {

		handlerState = AbstractListenerUtil.STATE_ACTIVE;
		VideoGuardStatusEvent videoGuardStatusEvent = null;

		try {
			videoGuardStatusEvent = getCurrentStatus(eventType, status,
					messageNumber);
		} catch (VideoGuardException e) {
			e.printStackTrace();
		}

		if (null != videoGuardStatusEvent) {
			for (int i = 0; i < notifyVideoGuardEventList.size(); i++) {

				final AbstractListener abstractListener = (AbstractListener) notifyVideoGuardEventList
						.elementAt(i);
				if ((abstractListener.getState() == AbstractListener.STATE_ALIVE)) {

					((VideoGuardStatusListener) abstractListener.getListener())
							.notifyVideoGuardStatusChanged(videoGuardStatusEvent);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(notifyVideoGuardEventList);
				if (notifyVideoGuardEventList.isEmpty()) {
					natSetVideoGuardStatusCallBack(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}
	}

	private VideoGuardStatusEvent getCurrentStatus(final int eventType,
			final int status, final int messageNumber) throws VideoGuardException {

		VideoGuardStatusEvent videoGuardStatusEvent = null;

		switch (eventType) {
		case VideoGuardStatusEvent.EVENT_TYPE_CARD_STATUS:
			videoGuardStatusEvent = new CardStatusEventImpl(status,
					messageNumber);
			break;

		case VideoGuardStatusEvent.EVENT_TYPE_CA_SYSTEM_STATUS:
			videoGuardStatusEvent = new CASystemStatusEventImpl(status,
					messageNumber);
			break;

		case VideoGuardStatusEvent.EVENT_TYPE_SAC_STATUS:
//[FEATURE_DRM_SUPPORT_START]//
			videoGuardStatusEvent = new SACStatusEventImpl(status,
					messageNumber);
//[FEATURE_DRM_SUPPORT_END]//
			break;			
		case VideoGuardStatusEvent.EVENT_TYPE_PURCHASE_STATUS:
			videoGuardStatusEvent = new PurchaseStatusFutureEventImpl(
					status, messageNumber);
			break;
		default:
			throw new IllegalArgumentException();
		}
		return videoGuardStatusEvent;
	}

	private VideoGuardStatusEventHandler() {
		notifyVideoGuardEventList = new Vector(0, 5);
		handlerState = AbstractListenerUtil.STATE_INACTIVE;
	}

	protected static VideoGuardStatusEventHandler getInstance() {

		if (videoGuardStatusCallBack == null) {
			videoGuardStatusCallBack = new VideoGuardStatusEventHandler();
		}
		return videoGuardStatusCallBack;
	}

	public void addListener(final VideoGuardStatusListener listener) {
		AbstractListener abstractListener = null;

		if (notifyVideoGuardEventList.isEmpty()) {
			natSetVideoGuardStatusCallBack(this);
		}

		if (null == (AbstractListenerUtil.getAbstractListener(
				notifyVideoGuardEventList, listener))) {
			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

				abstractListener = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListener = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}
			notifyVideoGuardEventList.addElement(abstractListener);
		}
	}

	public void removeListener(final VideoGuardStatusListener listener) {

		if (!notifyVideoGuardEventList.isEmpty()) {

			final AbstractListener abstractListener = AbstractListenerUtil
					.getAbstractListener(notifyVideoGuardEventList, listener);
			if (abstractListener != null) {
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

					abstractListener.setState(AbstractListener.STATE_TO_REMOVE);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					notifyVideoGuardEventList.removeElement(abstractListener);
				}
			}

			if (notifyVideoGuardEventList.isEmpty()) {
				natSetVideoGuardStatusCallBack(null);
			}
		}
	}

	private static native void natSetVideoGuardStatusCallBack(
			VideoGuardStatusEventHandler handler);
}
