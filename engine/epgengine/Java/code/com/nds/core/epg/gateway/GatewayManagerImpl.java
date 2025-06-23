/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO systems			                *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPG engine                                           *
 *  Task/Module Name    :  com.nds.epg.system        	                    	*
 *  File Name           :  GatewayManagerImpl.java                    			*
 *  Author              :  Surendra Singh                                       *
 *******************************************************************************/
package com.nds.core.epg.gateway;

import java.util.Vector;

import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.gateway.GatewayManager;
import com.nds.epg.gateway.GatewayStatusEvent;
import com.nds.epg.gateway.GatewayStatusListener;

public class GatewayManagerImpl extends GatewayManager {

	private GatewayStatusHandler gatewayStatusHandler = null;

	public void addGatewayStatusListener(GatewayStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (gatewayStatusHandler == null) {
			gatewayStatusHandler = new GatewayStatusHandler();
		}
		gatewayStatusHandler.registerGatewayListener(listener);
	}

	public void removeGatewayStatusListener(GatewayStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (gatewayStatusHandler != null) {
			gatewayStatusHandler.deregisterGatewayListener(listener);
		}
	}

	private class GatewayStatusHandler {
		private Vector gatewayStatustList = null;
		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * call back method for the native layer
		 */
		public void notifyStatus(final int status, final int reason) {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			final GatewayStatusEvent event = new GatewayStatusEventImpl(status,
					reason);
			// Notify the EPG only if the listener state is STATE_ALIVE
			for (int i = 0; i < gatewayStatustList.size(); i++) {
				// Notification to EPG that time has been updated.
				if (((AbstractListener) (gatewayStatustList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					(((GatewayStatusListener) ((AbstractListener) (gatewayStatustList
							.elementAt(i))).getListener())).notifyStatus(event);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(gatewayStatustList);
				if (gatewayStatustList.size() == 0) {
					natSetGatewayStatusCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Default constructor.
		 */
		public GatewayStatusHandler() {
			gatewayStatustList = new Vector(0, 5);
		}

		public void registerGatewayListener(final GatewayStatusListener listener) {
			AbstractListener abstractListenerObj = null;

			if (gatewayStatustList.size() == 0) {
				natSetGatewayStatusCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					gatewayStatustList, listener))) {
				gatewayStatustList.addElement(abstractListenerObj);
			}
		}

		public void deregisterGatewayListener(
				final GatewayStatusListener listener) {
			if (gatewayStatustList.size() > 0) {
				// remove listener object from the list of listeners registered
				final AbstractListener abstractListenerObj = AbstractListenerUtil
						.getAbstractListener(gatewayStatustList, listener);
				if (abstractListenerObj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						abstractListenerObj
								.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						gatewayStatustList.removeElement(abstractListenerObj);
					}
				}

				if (gatewayStatustList.size() == 0) {
					natSetGatewayStatusCallback(null);
				}
			}
		}

	}

	/************** Native calls ***************/
	private static native void natSetGatewayStatusCallback(
			GatewayStatusHandler handler);
}
