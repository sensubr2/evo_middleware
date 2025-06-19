/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  GPRS support on  STB 
 *  Task/Module Name    :  com.nds.core.epg.gprs
 *  File Name           :  GPRSManagerImpl.java
 *  Author              :  AkilR
 *  Originated          :
 *  Description         :  Interface implementation for GPRS manager
 ******************************************************************************/
package com.nds.core.epg.gprs;

import java.util.Vector;

import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.JNI;
import com.nds.epg.gprs.BaseStationList;
import com.nds.epg.gprs.GPRSDiagnostics;
import com.nds.epg.gprs.GPRSException;
import com.nds.epg.gprs.GPRSManager;
import com.nds.epg.gprs.GPRSStatusListener;
import com.nds.epg.gprs.RemoteServerInfo;

public class GPRSManagerImpl extends GPRSManager {

	private GPRSStatusHandler gprsStatusHandler = null;

	/*
	 * Protected GPRSManagerImpl constructor
	 */
	public GPRSManagerImpl() {
		super();
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.gprs.GPRSManager#addGPRSStatusListener(com.nds.epg.gprs.
	 * GPRSStatusListener)
	 */
	public void addGPRSStatusListener(final GPRSStatusListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (gprsStatusHandler == null) {
			this.gprsStatusHandler = new GPRSStatusHandler();
		}
		gprsStatusHandler.registerGPRSStatusListener(listener);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.gprs.GPRSManager#removeGPRSStatusListener
	 * (com.nds.epg.gprs.GPRSStatusListener)
	 */
	public void removeGPRSStatusListener(final GPRSStatusListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (gprsStatusHandler != null) {
			gprsStatusHandler.deRegisterGPRSStatusListener(listener);
		}
	}

	public void startScan() throws GPRSException {
		int retVal = JNI.ERROR;

		retVal = natGPRSStartScan();
		throwGPRSExceptionFromReturnStatus(retVal);
	}

	public BaseStationList getBaseSationList() throws GPRSException {

		return new BaseStationListImpl();
	}

	public GPRSDiagnostics getGPRSDiagnostics() throws GPRSException {

		return new GPRSDiagnosticsImpl();
	}

	public void setRemoteServerInfo(final RemoteServerInfo rsInfo)
			throws GPRSException {
		int retVal = JNI.ERROR;

		if (rsInfo == null) {
			throw new IllegalArgumentException();
		}
		retVal = natSetRemoteServerInfo(rsInfo);
		throwGPRSExceptionFromReturnStatus(retVal);
	}

	public RemoteServerInfo getRemoteServerInfo() throws GPRSException {
		final RemoteServerInfoImpl rsInfoImpl = new RemoteServerInfoImpl();

		if (natGetRemoteServerInfo(rsInfoImpl) != JNI.OK) {
			throw new GPRSException(GPRSException.OPERATION_FAILED);
		}
		return rsInfoImpl;
	}

	/*
	 * Method to throw the appropriate GPRSException corresponding to the return
	 * status returned from the native.
	 */
	protected static void throwGPRSExceptionFromReturnStatus(final int retVal)
			throws GPRSException {
		switch (retVal) {
		case JNI.OK:
			break;

		case GPRSException.MEMORY_UNAVAILABLE:
		case GPRSException.BASE_STATION_LIST_CREATION_FAILED:
		case GPRSException.COMMIT_FAILED_SCAN_NOT_SUCCESSFUL:
		case GPRSException.SCAN_REQUEST_FAILED_DEVICE_INACTIVE:
		case GPRSException.SCAN_REQUEST_FAILED_DEVICE_STATE_UNKNOWN:
			throw new GPRSException(retVal);
		case JNI.ERROR:
		default:
			throw new GPRSException(GPRSException.OPERATION_FAILED);
		}
	}

	// Native Method
	private static native void natSetGPRSStatusCallback(
			GPRSStatusHandler gprsStatushandler);

	private static native int natGPRSStartScan();

	private static native int natSetRemoteServerInfo(RemoteServerInfo rsInfo);

	private static native int natGetRemoteServerInfo(RemoteServerInfo rsInfo);

	private class GPRSStatusHandler {

		static final int VECTORSIZE = 5;

		/*
		 * Vector that maintains the GPRS status listener objects
		 */
		private Vector gprsStatusListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * Callback method registered with native to get the gprs event type and
		 * status.
		 */
		public void gprsStatusEvent(final int eventDescription) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			for (int i = 0; i < gprsStatusListenerList.size(); i++) {
				// Notify the EPG only if the listener state is STATE_ALIVE
				if (((AbstractListener) (gprsStatusListenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					// Notification of the GPRS status based on event type
					final GPRSStatusListener listener = (GPRSStatusListener) ((AbstractListener) (gprsStatusListenerList
							.elementAt(i))).getListener();
					final GPRSStatusEventImpl statusEvent = new GPRSStatusEventImpl(
							eventDescription);
					listener.notifyGPRSStatus(statusEvent);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(gprsStatusListenerList);

				if (gprsStatusListenerList.isEmpty()) {
					natSetGPRSStatusCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/**
		 * Default constructor.
		 */
		public GPRSStatusHandler() {
			gprsStatusListenerList = new Vector(0, VECTORSIZE);
		}

		/**
		 * Method to register GPRS status Listener.
		 */
		private void registerGPRSStatusListener(
				final GPRSStatusListener listener) {
			AbstractListener abstractListenerObj = null;

			// add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					gprsStatusListenerList, listener))) {

				if (gprsStatusListenerList.isEmpty()) {
					natSetGPRSStatusCallback(this);
				}
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					/*
					 * If a listener is added in same notification call-back
					 * context mark the sate as STATE_TO_ADD
					 */
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_TO_ADD);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_ALIVE);
				}
				gprsStatusListenerList.addElement(abstractListenerObj);
			}
		}

		/**
		 * Method to de-register GPRS status Listener.
		 */
		private void deRegisterGPRSStatusListener(
				final GPRSStatusListener listener) {

			if (!(gprsStatusListenerList.isEmpty())) {

				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(gprsStatusListenerList, listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// A listener should not be removed in same notification
						// callback contest. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						gprsStatusListenerList.removeElement(obj);
					}
				}
				if (gprsStatusListenerList.isEmpty()) {
					natSetGPRSStatusCallback(null);
				}
			}
		}
	}
}
