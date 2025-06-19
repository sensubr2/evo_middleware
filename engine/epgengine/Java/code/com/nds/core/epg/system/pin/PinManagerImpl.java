/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system.pin								*
 *  File Name           :  PinManagerImpl.java  	                   			*
 *  Author              :  Saravanan KR                                         *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :                                  						*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.system.pin;

import java.util.Enumeration;
import java.util.Hashtable;
import java.util.Vector;

import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.pin.PinStateChangeListener;
import com.nds.epg.system.pin.PinException;
import com.nds.epg.system.pin.PinManager;
import com.nds.epg.system.pin.PinStateChangeEvent;

public class PinManagerImpl extends PinManager {

	private static final int PIN_STATUS_WRONG_PIN = 0x1000;
	private static final int PIN_STATUS_PIN_LOCKED = 0x1001;
	private static final int PIN_STATUS_INVALID_PIN_TYPE = 0x1002;
	private static final int PIN_STATUS_LOCK_NOT_SUPPORTED = 0x1003;

	private PinStateChangeHandler handler = null;

	public void change(final byte[] pin, final int pinType) throws PinException {
		final int status = natChange(pin, pinType);
		if (status == PIN_STATUS_INVALID_PIN_TYPE) {
			throw new PinException(PinException.PIN_TYPE_NOT_SUPPORTED);
		} else if (status != JNI.OK) {
			throw new PinException(PinException.PIN_UNKNOWN_FAILURE);
		}
	}

	public int getTimeLeft(final int pinType) throws PinException {
		final int status = natGetTimeLeft(pinType);
		if (status == PIN_STATUS_INVALID_PIN_TYPE) {
			throw new PinException(PinException.PIN_TYPE_NOT_SUPPORTED);
		} else if (status == PIN_STATUS_LOCK_NOT_SUPPORTED) {
			throw new PinException(PinException.PIN_LOCK_NOT_SUPPORTED);
		} else if (status == JNI.ERROR) {
			throw new PinException(PinException.PIN_UNKNOWN_FAILURE);
		}
		return status;
	}

	public int getTriesLeft(final int pinType) throws PinException {
		final int status = natGetTriesLeft(pinType);
		if (status == PIN_STATUS_INVALID_PIN_TYPE) {
			throw new PinException(PinException.PIN_TYPE_NOT_SUPPORTED);
		} else if (status == PIN_STATUS_LOCK_NOT_SUPPORTED) {
			throw new PinException(PinException.PIN_LOCK_NOT_SUPPORTED);
		} else if (status == JNI.ERROR) {
			throw new PinException(PinException.PIN_UNKNOWN_FAILURE);
		}
		return status;
	}

	public boolean isDefaultPasswordChanged(final int pinType) throws PinException {
		final int status = natIsDefaultPasswordChanged(pinType);
		boolean returnValue = false;
		if (status == PIN_STATUS_INVALID_PIN_TYPE) {
			throw new PinException(PinException.PIN_TYPE_NOT_SUPPORTED);
		} else if (status == JNI.ERROR) {
			throw new PinException(PinException.PIN_UNKNOWN_FAILURE);
		}

		if (status == JNI.TRUE) {
			returnValue = true;
		}
		return returnValue;
	}

	public boolean isEnabled(final int pinType) throws PinException {
		final int status = natIsEnabled(pinType);
		boolean returnValue = false;
		if (status == PIN_STATUS_INVALID_PIN_TYPE) {
			throw new PinException(PinException.PIN_TYPE_NOT_SUPPORTED);
		} else if (status == JNI.ERROR) {
			throw new PinException(PinException.PIN_UNKNOWN_FAILURE);
		}

		if (status == JNI.TRUE) {
			returnValue = true;
		}
		return returnValue;
	}

	public boolean isPinEnabled(final int useCaseType) throws PinException {

		boolean returnValue = false;
		int status = JNI.ERROR;

		if ((useCaseType < 0x0) || (useCaseType > 0x07)) {
			throw new PinException(PinException.PIN_UNKNOWN_USE_CASE_TYPE);
		}

		status = natIsPinEnabled(useCaseType);

		if (status == JNI.ERROR) {
			throw new PinException(PinException.PIN_UNKNOWN_FAILURE);
		}

		if (status == JNI.TRUE) {
			returnValue = true;
		}
		return returnValue;
	}

	public boolean isLocked(final int pinType) throws PinException {
		final int status = natIsLocked(pinType);
		boolean returnValue = false;
		if (status == PIN_STATUS_INVALID_PIN_TYPE) {
			throw new PinException(PinException.PIN_TYPE_NOT_SUPPORTED);
		} else if (status == PIN_STATUS_LOCK_NOT_SUPPORTED) {
			throw new PinException(PinException.PIN_LOCK_NOT_SUPPORTED);
		} else if (status == JNI.ERROR) {
			throw new PinException(PinException.PIN_UNKNOWN_FAILURE);
		}

		if (status == JNI.TRUE) {
			returnValue = true;
		}
		return returnValue;
	}

	public void setEnable(final int pinType, final boolean state) throws PinException {
		final int status = natSetEnable(pinType, state);
		if (status == PIN_STATUS_INVALID_PIN_TYPE) {
			throw new PinException(PinException.PIN_TYPE_NOT_SUPPORTED);
		} else if (status != JNI.OK) {
			throw new PinException(PinException.PIN_UNKNOWN_FAILURE);
		}
	}

	public void setPinState(final boolean state, final int useCaseType) throws PinException {

		int status = JNI.ERROR;

		if ((useCaseType < 0x0) || (useCaseType > 0x07)) {
			throw new PinException(PinException.PIN_UNKNOWN_USE_CASE_TYPE);
		}

		status = natSetPinState(state, useCaseType);

		if (status != JNI.OK) {
			throw new PinException(PinException.PIN_UNKNOWN_FAILURE);
		}
	}

	public void setPinUseCaseTypeConfig(final Hashtable pinUseCaseTable) {
		int[] epgUseCaseTable = new int[PinManager.MAX_PIN_USE_CASE_TYPES];

		if (pinUseCaseTable == null || pinUseCaseTable.size() == 0) {
			throw new IllegalArgumentException();
		}

		Enumeration keySet = pinUseCaseTable.keys();
		Integer value = null;
		Integer key = null;

		// Setting default Value as INVALID for all Use case types
		for (int i = 0; i < PinManager.MAX_PIN_USE_CASE_TYPES; i++) {
			epgUseCaseTable[i] = PinManager.PIN_USE_CASE_VALUE_INVALID;
		}

		while (keySet.hasMoreElements()) {
			key = (Integer) keySet.nextElement();
			/* Get the value corresponding to this key. */
			value = (Integer) pinUseCaseTable.get(key);

			/* Validate the Key passed */
			if ((key.intValue() < PinManager.VOD_PIN) || (key.intValue() > PinManager.SECONDARY_PIN)) {
				throw new IllegalArgumentException();
			}
			/* validate the value */
			if ((value.intValue() < 0x0) || (value.intValue() > 0x07)) {
				throw new IllegalArgumentException();
			} else {
				epgUseCaseTable[key.intValue()] = ((Integer) pinUseCaseTable.get(key)).intValue();
			}
		}
		natSetPinUseCaseTypeConfig(epgUseCaseTable);
	}

	public boolean verify(final byte[] pin, final int pinType, final boolean enableLock)
			throws PinException {
		final int status = natVerify(pin, pinType, enableLock);
		boolean returnValue = true;

		if (status == PIN_STATUS_PIN_LOCKED) {
			throw new PinException(PinException.PIN_LOCKED);
		} else if (status == PIN_STATUS_INVALID_PIN_TYPE) {
			throw new PinException(PinException.PIN_TYPE_NOT_SUPPORTED);
		} else if (status == PIN_STATUS_WRONG_PIN) {
			returnValue = false;
		} else if (status != JNI.OK) {
			throw new PinException(PinException.PIN_UNKNOWN_FAILURE);
		}

		return returnValue;
	}

	public void addPinStateChangeListener(final PinStateChangeListener listener) {
		if (handler == null) {
			handler = new PinStateChangeHandler();
		}

		if (handler != null) {
			handler.addPinStateChangeListener(listener);
		}
	}

	public void removePinStateChangeListener(final PinStateChangeListener listener) {
		if (handler != null) {
			handler.removePinStateChangeListener(listener);
		}

	}

	/**
	 * The <code>PinStateChangeHandler</code> handles all registrations and
	 * deregistrations with the Native for callback related change in the pin
	 * state.
	 */
	public class PinStateChangeHandler {

		/**
		 * Vector that maintains the notifications for pin state events
		 */
		private Vector notifyPinStateChangeEventList = null;

		/**
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/**
		 * Call back method for the native layer.
		 */
		public void pinStateEvent(final int pinType, final int state) {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			final PinStateChangeEvent event = new PinStateChangeEventImpl(
					pinType, state);

			for (int i = 0; i < notifyPinStateChangeEventList.size(); i++) {

				// Notify the EPG only if the listener state is STATE_ALIVE
				if (((AbstractListener) (notifyPinStateChangeEventList
						.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
					// Notification to state that the pin state has been
					// changed
					(((PinStateChangeListener) ((AbstractListener) (notifyPinStateChangeEventList
							.elementAt(i))).getListener())).pinStateChanged(
							pinType, event);
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(notifyPinStateChangeEventList);

				if (notifyPinStateChangeEventList.size() == 0) {
					natSetPinStateChangeCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;

		}

		/**
		 * Constructor that constructs a pin state handle object
		 */
		public PinStateChangeHandler() {
			notifyPinStateChangeEventList = new Vector(0, 5);
		}

		/**
		 * Method to add the listener for handling pin state change events.
		 */
		public void addPinStateChangeListener(final PinStateChangeListener listener) {
			AbstractListener AbstractListener = null;

			if (notifyPinStateChangeEventList.size() == 0) {
				natSetPinStateChangeCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback context
				// mark the sate as STATE_TO_ADD
				AbstractListener = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				AbstractListener = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					notifyPinStateChangeEventList, listener))) {
				notifyPinStateChangeEventList.addElement(AbstractListener);
			}
		}

		/**
		 * Method to remove the listener for handling pin state state events
		 * 
		 */
		public void removePinStateChangeListener(final PinStateChangeListener listener) {

			if (notifyPinStateChangeEventList.size() > 0) {

				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(notifyPinStateChangeEventList,
								listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// If a should not be removed in same notification
						// callback context. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						notifyPinStateChangeEventList.removeElement(obj);
					}
				}

				if (notifyPinStateChangeEventList.size() == 0) {
					natSetPinStateChangeCallback(null);
				}
			}
		}

	}

	private static native int natChange(byte[] pin, int pinType);

	private static native int natGetTimeLeft(int pinType);

	private static native int natGetTriesLeft(int pinType);

	private static native int natIsDefaultPasswordChanged(int pinType);

	private static native int natIsEnabled(int pinType);

	private static native int natIsPinEnabled(int useCaseType);

	private static native int natIsLocked(int pinType);

	private static native int natSetEnable(int pinType, boolean state);

	private static native int natSetPinState(boolean state, int useCaseType);

	private static native void natSetPinUseCaseTypeConfig(int[] useCaseType);

	private static native int natVerify(byte[] pin, int pinType,
			boolean isLockEnable);

	private static native void natSetPinStateChangeCallback(Object object);
}
