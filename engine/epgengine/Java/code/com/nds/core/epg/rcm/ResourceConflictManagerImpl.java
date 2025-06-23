/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  RCM
 *  Task/Module Name    :  com.nds.core.epg.rcm
 *  File Name           :  ResourceConflictManagerImpl.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Manager class for all kind of conflict.
 ******************************************************************************/
package com.nds.core.epg.rcm;

import java.util.Hashtable;
import java.util.Vector;

import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.rcm.ConflictController;
import com.nds.epg.rcm.ConflictException;
import com.nds.epg.rcm.ConflictListener;
import com.nds.epg.rcm.ConflictParam;
import com.nds.epg.rcm.ResourceConflictManager;

public class ResourceConflictManagerImpl extends ResourceConflictManager {


	/* Below constant is returns from all native calls for success cases*/
	protected static final int URCM_STATUS_OK = 0;
	
	/*
	 * Native call-back listener handler for conflict event notification.
	 */
	private ConflictEventListenerHandler conflictEventListenerHandler = null;

	/*
	 * Default constructor of the Unified Resource Conflict Manager
	 * Implementation class.
	 */
	public ResourceConflictManagerImpl() {
		/* Default constructor */
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ResourceConflictManager#addConflictListener(int,
	 * com.nds.epg.rcm.ConflictListener)
	 */
	public void addConflictListener(final int conflictTypeMask,
			final ConflictListener listener) {
		if ((listener == null)
				|| (conflictTypeMask < ConflictParam.ConflictType.TUNER_IMMEDIATE)) {
			throw new IllegalArgumentException();
		}
		if (null == this.conflictEventListenerHandler) {
			this.conflictEventListenerHandler = new ConflictEventListenerHandler();
		}

		conflictEventListenerHandler.addConflictEventListener(conflictTypeMask,
				listener);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ResourceConflictManager#removeConflictListener(int,
	 * com.nds.epg.rcm.ConflictListener)
	 */
	public void removeConflictListener(final int conflictTypeMask,
			final ConflictListener listener) {

		if ((listener == null)
				|| (conflictTypeMask < ConflictParam.ConflictType.TUNER_IMMEDIATE)) {
			throw new IllegalArgumentException();
		}

		if (null != this.conflictEventListenerHandler) {
			conflictEventListenerHandler.removeConflictEventListener(
					conflictTypeMask, listener);
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.rcm.ResourceConflictManager#createConflictController(java
	 * .util.Hashtable)
	 */
	public final ConflictController createConflictController(
			final Hashtable conflictInitiator) {
		if (null == conflictInitiator) {
			throw new IllegalArgumentException();
		}

		if (conflictInitiator.size() == 0) {
			throw new IllegalArgumentException();
		}

		/*
		 * ConflictControllerImpl will throw RTE if any invalid params in
		 * Hashtable
		 */
		return new ConflictControllerImpl(conflictInitiator);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ResourceConflictManager#isTunerAvailable(int, int)
	 */
	public boolean isTunerAvailable(final int seconds, final int guardTimeMask) {
		if (seconds < 0) {
			throw new IllegalArgumentException();
		}
		return natIsTunerAvailable(seconds, guardTimeMask);
	}

	/*
	 * Method to throw the appropriate PlannerException corresponding to the
	 * return status returned from the native.
	 */
	protected static void throwConflictExceptionFromReturnStatus(
			final int retVal) throws ConflictException {
		switch (retVal) {
		case URCM_STATUS_OK:
			break;
		case ConflictException.REQUEST_FULL:
		case ConflictException.RESOLVER_FULL:
		case ConflictException.INVALID_PARAMETER:
		case ConflictException.MODULE_NOT_INITIALIZED:
			throw new ConflictException(retVal);
		default:
			throw new ConflictException(ConflictException.UNKNOWN_ERROR);
		}
	}

	/* Native methods */
	private static native void natSetConflictEventCallback(Object listener);

	private static native boolean natIsTunerAvailable(int seconds,
			int guardTimeMask);
	
	/*
	 * ConflictEventListenerHandler for monitoring and notifying system
	 * generated conflict events
	 */
	private class ConflictEventListenerHandler {
		/*
		 * Conflict Event listener Vector.
		 */
		private Vector notifyConflictEventListenerList = null;
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;
		
		/*
		 * Conflict Event listener native call-back method.
		 */
		public void notifyConflictEvent(final int notificationType,
				final int conflictType, final int locType) {

			this.handlerState = AbstractListenerUtil.STATE_ACTIVE;
			for (int i = 0; i < notifyConflictEventListenerList.size(); i++) {

				final AbstractListener abstractListener = (AbstractListener) notifyConflictEventListenerList
						.elementAt(i);
				if ((abstractListener.getState() == AbstractListener.STATE_ALIVE)
						&& ((abstractListener.getListenerData() & conflictType) != 0)) {
					((ConflictListener) abstractListener.getListener())
							.onConflictNotification(new ConflictEventImpl(
									notificationType, conflictType, locType));
				}
			}
			if (this.handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil
						.synchronize(notifyConflictEventListenerList);
			}
			this.handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Default constructor
		 */
		protected ConflictEventListenerHandler() {
			notifyConflictEventListenerList = new Vector(0, 5);
		}
		
		public void addConflictEventListener(final int conflictTypeMask,
				final ConflictListener listener) {

			AbstractListener abstractListenerObj = null;

			if (true == notifyConflictEventListenerList.isEmpty()) {
				natSetConflictEventCallback(this);
			}

			/*
			 * Add abstract listener object to the list of listeners registered
			 */
			abstractListenerObj = AbstractListenerUtil.getAbstractListener(
					notifyConflictEventListenerList, listener);
			if (null == abstractListenerObj) {
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_TO_ADD, conflictTypeMask);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_ALIVE, conflictTypeMask);
				}
				notifyConflictEventListenerList.addElement(abstractListenerObj);
			} else {
				/*
				 * Append the listener data mask.
				 */
				abstractListenerObj.setListenerData((abstractListenerObj
						.getListenerData()) | conflictTypeMask);
			}
		}

		public void removeConflictEventListener(final int conflictTypeMask,
				final ConflictListener listener) {

			final AbstractListener obj = AbstractListenerUtil
					.getAbstractListener(notifyConflictEventListenerList,
							listener);
			if (obj != null) {
				int listenerData = obj.getListenerData();
				listenerData &= ~conflictTypeMask;
				if (listenerData == 0) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						notifyConflictEventListenerList.removeElement(obj);
						if (true == notifyConflictEventListenerList.isEmpty()) {
							natSetConflictEventCallback(null);
						}
					}
				} else {
					obj.setListenerData(listenerData);
				}
			}
		}
	}	
}
