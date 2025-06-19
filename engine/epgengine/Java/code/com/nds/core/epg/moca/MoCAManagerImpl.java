/*****************************************************************************
 *  
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.moca
 *  File Name           :  MoCASettingsImpl.java
 *  Author              :  Lakshmi Shama
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.moca;

import java.util.Vector;

import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.JNI;
import com.nds.epg.moca.MoCAConstants;
import com.nds.epg.moca.MoCADeviceStatusListener;
import com.nds.epg.moca.MoCAManager;
import com.nds.epg.moca.MoCAException;
import com.nds.epg.moca.MoCASettings;

/**
 * Implementation of MoCAManager abstract class
 *
 */
public class MoCAManagerImpl extends MoCAManager {

	MoCADeviceStatusHandler handler;

	/*
	 * MoCA Manager Constructor
	 */
	public MoCAManagerImpl() {
		this.handler = new MoCADeviceStatusHandler();
	}

	public boolean getActivationStatus() throws MoCAException {
		boolean activationStatus = false;
		final int status = natGetActivationStatus();
		if (status == JNI.ERROR) {
			throw new MoCAException(MoCAException.MOCA_GET_OPERATION_FAILED);
		} else if (status == JNI.TRUE) {
			activationStatus = true;
		}
		return activationStatus;
	}

	public MoCASettings getSettings() throws MoCAException {
		MoCASettings mocaSettings = new MoCASettingsImpl();

		final int status = natGetSettings(mocaSettings);
		if (status == JNI.ERROR) {
			throw new MoCAException(MoCAException.MOCA_GET_OPERATION_FAILED);
		}
		return mocaSettings;
	}

	public void setSettings(MoCASettings mocaSettings) throws MoCAException {
		if (mocaSettings == null) {
			throw new IllegalArgumentException();
		} else {
			if (mocaSettings.getEncryptionMode() == MoCAConstants.ENCRYPTION_MODE_ENABLED) {
				if (mocaSettings.getPassword() == null || mocaSettings.getPassword().length == 0) {
					throw new MoCAException(MoCAException.MOCA_SET_INSUFFICIENT_PARAM);
				}
			}
		}

		final int status = natSetSettings(mocaSettings);
		if (status == JNI.ERROR) {
			throw new MoCAException(MoCAException.MOCA_SET_OPERATION_FAILED);
		}
	}

	public void disableNetwork() throws MoCAException {
		final int status = natDisableNetwork();
		if (status == JNI.ERROR) {
			throw new MoCAException(MoCAException.MOCA_DEACTIVATION_FAILED);
		}
	}

	public void activateNetwork() throws MoCAException {
		final int status = natActivateNetwork();
		if (status == JNI.ERROR) {
			throw new MoCAException(MoCAException.MOCA_ACTIVATION_FAILED);
		}
	}

	public void resetNetwork() throws MoCAException {
		final int status = natResetNetwork();
		if (status == JNI.ERROR) {
			throw new MoCAException(MoCAException.RESET_FAILED);
		}
	}

	public void addDeviceStatusListener(int eventMask, MoCADeviceStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		handler.addDeviceStatusListener(eventMask, listener);
	}

	public void removeDeviceStatusListener(MoCADeviceStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		handler.removeDeviceStatusListener(listener);
	}

	private class MoCADeviceStatusHandler {
		private Vector deviceStatusListenerList = null;
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		public void notifyMoCAEventStatus(int handle, int event) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			for (int i = 0; i < deviceStatusListenerList.size(); i++) {
				// Notify the EPG only if the listener state is STATE_ALIVE
				if (((AbstractListener) (deviceStatusListenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					// Notification to state that the moca event is received
					(((MoCADeviceStatusListener) ((AbstractListener) (deviceStatusListenerList.elementAt(i)))
							.getListener())).handleDeviceStatus(new MoCADeviceStatusEventImpl(handle, event));
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(deviceStatusListenerList);

				if (deviceStatusListenerList.size() == 0) {
					natSetMoCADeviceStatusListener(null, 0);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		public MoCADeviceStatusHandler() {
			deviceStatusListenerList = new Vector(0, 5);
		}

		public void addDeviceStatusListener(final int eventMask, final MoCADeviceStatusListener listener) {

			AbstractListener abstractListenerObj = null;

			if (deviceStatusListenerList.size() == 0) {
				natSetMoCADeviceStatusListener(this, eventMask);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback contest
				// mark the state as STATE_TO_ADD
				abstractListenerObj = new AbstractListener(listener, AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener, AbstractListener.STATE_ALIVE);
			}

			// add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(deviceStatusListenerList, listener))) {
				deviceStatusListenerList.addElement(abstractListenerObj);
			}
		}

		public void removeDeviceStatusListener(final MoCADeviceStatusListener listener) {

			if (deviceStatusListenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil.getAbstractListener(deviceStatusListenerList,
						listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// If a should not be removed in same notification
						// callback contest. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						deviceStatusListenerList.removeElement(obj);
					}
				}
				if (deviceStatusListenerList.size() == 0) {
					natSetMoCADeviceStatusListener(null, 0);
				}
			}
		}
	}

	private static native int natGetActivationStatus();

	private static native int natGetSettings(MoCASettings mocaSettings);

	private static native int natSetSettings(MoCASettings mocaSettings);

	private static native int natDisableNetwork();

	private static native int natActivateNetwork();

	private static native int natResetNetwork();

	private static native void natSetMoCADeviceStatusListener(MoCADeviceStatusHandler handler, int eventMask);

}