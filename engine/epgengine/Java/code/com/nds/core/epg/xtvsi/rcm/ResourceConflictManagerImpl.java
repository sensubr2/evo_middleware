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
 *  Task/Module Name    :  com.nds.core.epg.si									*
 *  File Name           :  ResourceConflictManagerImpl.java 	               	*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0.1.0  $$Author:   satisha  $$Date:   Apr 13 2007 19:33:40  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi.rcm;

import java.util.Vector;

import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.system.DiskPartitionType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictInfo;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictListenerEx;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * <p>
 * <code>ResourceConflictManagerImpl</code> is the Mangerial implementation
 * class for the resource conflict in the event stored in the PVR database(HDD).
 * </p>
 * 
 * @see ResourceConflictManagerImpl <code>ResourceConflictManager</code> for
 *      more information.
 */
public class ResourceConflictManagerImpl extends ResourceConflictManager {

	/* Operation types on conflict */
	private static final int CONFLICT_OPERATION_TYPE_ISRESOLVED = 0;

	private static final int CONFLICT_OPERATION_TYPE_OPEN_SESSION = 1;

	private static final int CONFLICT_OPERATION_TYPE_RELEASE_IDENTIFIER = 2;

	/* Operation types on conflict session */
	private static final int CONFLICT_OPERATION_TYPE_CLOSE_SESSION = 3;

	private static final int CONFLICT_OPERATION_TYPE_CHECK_RESOLUTION = 4;

	private static final int CONFLICT_OPERATION_TYPE_RESET_RESOLUTION = 5;

	/**
	 * Native callback listener handler for xtv event notification.
	 */
	private XTVConflictEventStatusListenerHandler xtvConflictEventStatusListenerHandler = null;

	/**
	 * Default constructor of the XTV Resource Conflict Manager Implementation
	 * class.
	 */
	public ResourceConflictManagerImpl() {
		xtvConflictEventStatusListenerHandler = new XTVConflictEventStatusListenerHandler();
	}

	/**
	 * @see ResourceConflictManager <code>ResourceConflictManager</code> for
	 *      more information.
	 */
	public void registerConflictEventListener(final int xtvConflictTypeMask,
			final ConflictListener listener) throws InvalidParameterException {
		xtvConflictEventStatusListenerHandler.registerEventStatusListener(
				xtvConflictTypeMask, listener);
	}

	/**
	 * @see ResourceConflictManager <code>ResourceConflictManager</code> for
	 *      more information.
	 */
	public void deRegisterConflictEventListener(final int xtvConflictTypeMask,
			final ConflictListener listener) throws InvalidParameterException {
		xtvConflictEventStatusListenerHandler.deRegisterEventStatusListener(
				xtvConflictTypeMask, listener);
	}

	public void registerConflictEventListenerEx(final int xtvConflictTypeMask,
			final ConflictListenerEx listener) throws IllegalArgumentException {
		xtvConflictEventStatusListenerHandler.registerEventStatusListener(
				xtvConflictTypeMask, listener);
	}

	public void deRegisterConflictEventListenerEx(final int xtvConflictTypeMask,
			final ConflictListenerEx listener) throws IllegalArgumentException {
		xtvConflictEventStatusListenerHandler.deRegisterEventStatusListener(
				xtvConflictTypeMask, listener);
	}

	/**
	 * Get the conflict event list with all events involved in conflict based on
	 * the query type passed.
	 */
	public EventList getConflictEventList(final int conflictIdentifier,
			final int sessionHandle, final int queryType) throws ConflictException {
		EventList conflictEvtList = null;

		conflictEvtList = new ConflictEventListImpl(conflictIdentifier,
				sessionHandle, queryType);

		return conflictEvtList;
	}

	/**
	 * Acquires the conflict identifier to a conflict if conflict exists.
	 */
	public int checkConflict(final EventLocator xtvEventLocator,
			final int xtvConflictTypeMask) throws InvalidParameterException,
			ConflictException {
		EventLocator xtvEventLoc;
		try {
			xtvEventLoc = new XTVEventLocatorImpl(xtvEventLocator);
		} catch (InvalidLocatorException e) {
			throw new InvalidParameterException(0,
					"Invalid Event Locator object");
		}

		final int ret = natCheckConflict(xtvEventLoc, xtvConflictTypeMask);
		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Conflict check failed");
		}

		return ret;
	}

	/**
	 * Acquires the conflict identifier to a conflict if conflict exists.
	 */
	public int getConflictIdentifier(final EventLocator xtvEventLocator, final int ConflictType)
			throws InvalidParameterException, ConflictException {
		EventLocator xtvEventLoc;
		try {
			xtvEventLoc = new XTVEventLocatorImpl(
					(EventLocator) xtvEventLocator);
		} catch (InvalidLocatorException e) {
			throw new InvalidParameterException(0,
					"Invalid Event Locator object");
		}
		final int partitionType = 0;
		final int ret = natGetConflictIdentifier(xtvEventLoc, ConflictType,
				partitionType);
		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Unable to get the conflict Identifier");
		}

		return ret;
	}

	public int getConflictIdentifier(final Locator eventLocator,
			final int conflictType, final int targetPartitionType)
	throws ConflictException, InvalidLocatorException {

		EventLocator eventLoc;

		if (!(eventLocator.getType() == Locator.LOCATOR_TYPE_XTV_EVENT)) {
			throw new InvalidLocatorException(0, "Invalid Locator Type.");
		}

		if (conflictType != ConflictType.DISK_SAVE) {
			throw new IllegalArgumentException();
		}

		if (targetPartitionType != DiskPartitionType.USER
				&& targetPartitionType != DiskPartitionType.NETWORK) {
			throw new IllegalArgumentException();
		}

		eventLoc = new XTVEventLocatorImpl((EventLocator)eventLocator);

		final int ret = natGetConflictIdentifier(eventLoc, conflictType,
				targetPartitionType);
		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Unable to get the conflict Identifier");
		}

		return ret;
	}

	/**
	 * Checks whether a conflict still exists.
	 */
	public boolean isResolved(final int conflictIdentifier) throws ConflictException {

		final int ret = natOperateOnConflict(conflictIdentifier, 0,
				CONFLICT_OPERATION_TYPE_ISRESOLVED);
		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED);
		}

		boolean isResolved = false;
		if (ret == JNI.TRUE) {
			isResolved = true;
		}

		return isResolved;
	}

	/**
	 * Closes the conflict if it is no longer used.
	 */
	public void releaseConflictIdentifier(final int conflictIdentifier)
			throws ConflictException {

		final int ret = natOperateOnConflict(conflictIdentifier, 0,
				CONFLICT_OPERATION_TYPE_RELEASE_IDENTIFIER);
		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Unable to close the conflict");
		}
	}

	/**
	 * Opens a conflict session for resolution of conflicting resources.
	 */
	public int openConflictSession(final int conflictIdentifier)
			throws ConflictException {

		final int ret = natOperateOnConflict(conflictIdentifier, 0,
				CONFLICT_OPERATION_TYPE_OPEN_SESSION);
		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Unable to open the conflict session");
		}

		return ret;
	}

	/**
	 * Updates the dynamic resolution of conflict session by cancelling the
	 * items involved in the conflict.
	 */
	public void cancelEventInResolution(final int conflictIdentifier,
			final int sessionHandle, final EventLocator xtvEventLocator)
			throws InvalidParameterException, ConflictException {
		EventLocator xtvEventLoc;
		try {
			xtvEventLoc = new XTVEventLocatorImpl(xtvEventLocator);
		} catch (InvalidLocatorException e) {
			throw new InvalidParameterException(0,
					"Invalid Event Locator object");
		}

		final int ret = natCancelEventInResolution(conflictIdentifier, sessionHandle,
				xtvEventLoc);
		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Unable to cancel the event in conflcit resolution");
		}
	}

	/**
	 * Closes a conflict session which is opened for resolution of conflicting
	 * resources.
	 */
	public void closeConflictSession(final int conflictIdentifier, final int sessionHandle)
			throws ConflictException {

		final int ret = natOperateOnConflict(conflictIdentifier, sessionHandle,
				CONFLICT_OPERATION_TYPE_CLOSE_SESSION);
		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Unable to close the conflict session");
		}
	}

	/**
	 * Reset the all the operations made on the resolution untill this time.
	 */
	public void resetResolution(final int conflictIdentifier, final int sessionHandle)
			throws ConflictException {

		final int ret = natOperateOnConflict(conflictIdentifier, sessionHandle,
				CONFLICT_OPERATION_TYPE_RESET_RESOLUTION);
		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Unable to reset the conflict resolution");
		}
	}

	/**
	 * Reset the cancelled event made on the resolution.
	 */
	public void resetEventInResolution(final int conflictIdentifier,
			final int sessionHandle, final EventLocator xtvEventLocator) throws ConflictException
		{
			EventLocator xtvEventLoc;
			try {
				xtvEventLoc = new XTVEventLocatorImpl(xtvEventLocator);
			} catch (InvalidLocatorException e) {
				throw new ConflictException(0,
						"Invalid Event Locator object");
			}

			final int ret = natResetEventInResolution(conflictIdentifier, sessionHandle,
					xtvEventLoc);

			if (ret == JNI.ERROR) {
				throw new ConflictException(ConflictException.XTV_FAILED,
						"Unable to cancel the event in conflcit resolution");
			}

		}

	/**
	 * Check whether the resolution if commited will resolve the conflict or
	 * not.
	 */
	public boolean checkResolution(final int conflictIdentifier, final int sessionHandle)
			throws ConflictException {

		final int ret = natOperateOnConflict(conflictIdentifier, sessionHandle,
				CONFLICT_OPERATION_TYPE_CHECK_RESOLUTION);
		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED);
		}

		boolean isResolved = false;
		if (ret == JNI.TRUE)
			isResolved = true;

		return isResolved;
	}

	/**
	 * Commits the conflict resolution. All the cancelled jobs are cancelled
	 */
	public boolean commitResolution(final int conflictIdentifier, final int sessionHandle,
			final boolean commitIfResolved) throws ConflictException {

		final int ret = natCommitResolution(conflictIdentifier, sessionHandle,
				commitIfResolved);

		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Unable to commit the conflict resolution");
		}

		boolean isResolved = false;
		if (ret == JNI.TRUE)
			isResolved = true;

		return isResolved;
	}

	/**
	 * Get the service locator of the LIVE invloved in the conflict.
	 */
	public Locator getConflictLiveLocator() throws ConflictException {
		DVBServiceLocatorImpl dvbServiceLoc = null;

		dvbServiceLoc = new DVBServiceLocatorImpl();
		final int ret = natGetConflictLiveLocator(dvbServiceLoc);

		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Unable to get the serive locator");
		}
		return dvbServiceLoc;
	}

	/**
	 * Get the array of service locators of the LIVE invloved in the conflict.
	 */
	public Locator[] getConflictLiveLocators() throws ConflictException {
		DVBServiceLocatorImpl[] dvbServiceLocatorArray = null;

		final int ret = natGetNumberOfConflictLiveLocators();

		if (ret == 0) {
			throw new ConflictException(ConflictException.LIST_EMPTY);				
		}

		dvbServiceLocatorArray = new DVBServiceLocatorImpl[ret];
		for (int loopIndex = 0; loopIndex < ret; loopIndex++) {
			dvbServiceLocatorArray[loopIndex] = new DVBServiceLocatorImpl();			
		}

		if (JNI.OK != natGetConflictLiveLocators(dvbServiceLocatorArray)) {
			throw new ConflictException(ConflictException.LIST_EMPTY);				
		}
			
		return dvbServiceLocatorArray;
	}

	/**
	 * Get the event locator of the event which initiated the conflict.
	 */
	public EventLocator getConflictInitiator(final int conflictIdentifier,
			final int sessionHandle) throws ConflictException {

		final XTVEventLocatorImpl xtvEventLoc = new XTVEventLocatorImpl();
		final int ret = natgetConflictInitiator(conflictIdentifier, sessionHandle,
				xtvEventLoc);

		if (ret == JNI.ERROR) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"Unable to get the initiating event locator");
		}

		return xtvEventLoc;
	}

    /**
     * Checks if the conflict exists for the given service
     */
    public boolean isConflictExist(final ServiceLocator dvbServiceLocator)
        throws InvalidParameterException, ConflictException{

        ServiceLocator dvbServiceLoc;

		try {
            dvbServiceLoc  = new DVBServiceLocatorImpl(dvbServiceLocator);
		} catch (InvalidLocatorException e) {
			throw new InvalidParameterException(0,
                "isConflictExist() : Invalid Service Locator object");
		}

		final boolean ret = natIsConflictExist(dvbServiceLoc);
		if (ret == false) {
			throw new ConflictException(ConflictException.XTV_FAILED,
					"isConflictExist() : Conflict check failed");
		}

		return ret;
	}

    public boolean isTunerAvailable(final int seconds, final int guardTimeMask) throws IllegalArgumentException{
    	if(seconds < 0){
    		throw new IllegalArgumentException("Invalid inputs");
    	}
    	return natIsTunerAvailable(seconds, guardTimeMask);
    }

    public int getNextAvailableTunerSlot(final int seconds, final int guardTimeMask) throws IllegalArgumentException{
    	if(seconds < 0){
    		throw new IllegalArgumentException("Invalid inputs");
    	}
    	return natGetNextTunerSlot(seconds, guardTimeMask);
    }

	/**
	 * XTV Event monitoring listener class.
	 */
	private class XTVConflictEventStatusListener {

		private int xtvConflictEventStatusNotifyMask = MASK_NONE;

		private ConflictListener xtvConflictEventListener = null;

		private ConflictListenerEx xtvConflictEventListenerEx = null;

		/**
		 * 
		 * @param xtvConflictTypeMask
		 * @param eventLocator
		 * @param objListener
		 */
		public XTVConflictEventStatusListener(final int xtvConflictTypeMask,
				final ConflictListener objListener) {
			xtvConflictEventStatusNotifyMask = xtvConflictTypeMask;
			xtvConflictEventListener = objListener;
		}

		public XTVConflictEventStatusListener(final int xtvConflictTypeMask,
				final ConflictListenerEx objListener) {
			xtvConflictEventStatusNotifyMask = xtvConflictTypeMask;
			xtvConflictEventListenerEx = objListener;
		}

	}
	
	private class XTVConflictEventStatusListenerHandler {
		/**
		 * XTV Event status listener Vector.
		 */
		private Vector notifyXtvConflictEventStatusListenerList = null;

		private Vector notifyXtvConflictEventStatusListenerListEx = null;

		/**
		 * XTV Event status listener native callback method.
		 */
		public void XTVConflictNotifyEvent(final int notificationType, final int conflictType,
				final int conflictIdentifier, final int conflictReason) {
			int i = 0;

			XTVConflictEventStatusListener listener = null;

			int confTypemask = 0;

			if (conflictType == ConflictType.TUNER_IMMEDIATE) {
				confTypemask = ResourceConflictManager.TUNER_IMMEDIATE_MASK;
			} else if (conflictType == ConflictType.DISK_IMMEDIATE) {
				confTypemask = ResourceConflictManager.DISK_IMMEDIATE_MASK;
			} else if (conflictType == ConflictType.DISK_SAVE) {
				confTypemask = ResourceConflictManager.DISK_SAVE_MASK;
			} else {
				confTypemask = ResourceConflictManager.TUNER_PREDICTED_MASK;
			}

			if (notifyXtvConflictEventStatusListenerListEx.size() > 0) {

				for (i = 0; i < notifyXtvConflictEventStatusListenerListEx.size(); i++) {

					listener = (XTVConflictEventStatusListener) (notifyXtvConflictEventStatusListenerListEx
							.elementAt(i));
					if ((listener.xtvConflictEventStatusNotifyMask & confTypemask) != confTypemask) {
						continue;
					}

					final ConflictInfo conflictInfo = new ConflictInfoImpl(notificationType,conflictType,
						conflictIdentifier,conflictReason);

					/* Application call back */
					listener.xtvConflictEventListenerEx
							.conflictNotificationEx(conflictInfo);

				}
			} else {

				for (i = 0; i < notifyXtvConflictEventStatusListenerList.size(); i++) {
					listener = (XTVConflictEventStatusListener) (notifyXtvConflictEventStatusListenerList
							.elementAt(i));
					if ((listener.xtvConflictEventStatusNotifyMask & confTypemask) != confTypemask) {
						continue;
					}

					/* Application call back */
					final boolean handled = listener.xtvConflictEventListener
							.conflictNotification(conflictType, conflictIdentifier,
									conflictReason);
					if (handled == true) {
						/* clear the conflict */
						natNotifyConflictHandled(conflictIdentifier, conflictType);
					}
				}
			}
		}

		/**
		 * CallBack function for native XTV Event status change event.
		 */
		public XTVConflictEventStatusListenerHandler() {
			notifyXtvConflictEventStatusListenerList = new Vector(0, 5);
			notifyXtvConflictEventStatusListenerListEx = new Vector(0, 5);
		}

		/**
		 * 
		 * @param xtvConflictTypeMask
		 * @param eventLocator
		 * @param listener
		 */
		public void registerEventStatusListener(final int xtvConflictTypeMask,
				final ConflictListener listener) throws InvalidParameterException {

			if (listener == null) {
				throw new InvalidParameterException(0, "Invalid ");
			}
			if (xtvConflictTypeMask < ResourceConflictManager.MASK_NONE) {
				throw new InvalidParameterException(0, "Invalid ");
			}
			if (notifyXtvConflictEventStatusListenerList.size() == 0 &&
					notifyXtvConflictEventStatusListenerListEx.size() == 0) {
				natSetConflictListenerHandlerCallBack(xtvConflictEventStatusListenerHandler);
			}

			XTVConflictEventStatusListener listenerObject = getListenerFromAppListener(listener);
			if (listenerObject == null) {
				listenerObject = new XTVConflictEventStatusListener(
						xtvConflictTypeMask, listener);
				notifyXtvConflictEventStatusListenerList
						.addElement(listenerObject);
			} else {
				listenerObject.xtvConflictEventStatusNotifyMask |= xtvConflictTypeMask;
			}
		}

		public void registerEventStatusListener(final int xtvConflictTypeMask,
				final ConflictListenerEx listener) throws IllegalArgumentException {

			if (listener == null) {
				throw new IllegalArgumentException("Invalid inputs");
			}
			if (xtvConflictTypeMask < ResourceConflictManager.MASK_NONE) {
				throw new IllegalArgumentException("Invalid inputs");
			}
			if (notifyXtvConflictEventStatusListenerListEx.size() == 0 &&
					notifyXtvConflictEventStatusListenerList.size() == 0) {
				natSetConflictListenerHandlerCallBack(xtvConflictEventStatusListenerHandler);
			}

			XTVConflictEventStatusListener listenerObject = getListenerFromAppListener(listener);
			if (listenerObject == null) {
				listenerObject = new XTVConflictEventStatusListener(
						xtvConflictTypeMask, listener);
				notifyXtvConflictEventStatusListenerListEx
						.addElement(listenerObject);
			} else {
				listenerObject.xtvConflictEventStatusNotifyMask |= xtvConflictTypeMask;
			}
		}

		/**
		 * 
		 * @param xtvNotificatioGroupMask
		 * @param eventLocator
		 * @param listener
		 */
		public void deRegisterEventStatusListener(final int xtvNotificatioGroupMask,
				final ConflictListener listener) throws InvalidParameterException {
			if (listener == null) {
				throw new InvalidParameterException(0, "Invalid listner");
			}
			if (xtvNotificatioGroupMask < ResourceConflictManager.MASK_NONE) {
				throw new InvalidParameterException(0, "Invalid ");
			}
			XTVConflictEventStatusListener listenerObject = getListenerFromAppListener(listener);
			if (listenerObject != null) {

				listenerObject.xtvConflictEventStatusNotifyMask &= ~xtvNotificatioGroupMask;
				if (listenerObject.xtvConflictEventStatusNotifyMask == MASK_NONE) {
					notifyXtvConflictEventStatusListenerList
							.removeElement(listenerObject);
				}
			}

			if (notifyXtvConflictEventStatusListenerList.size() == 0 &&
					notifyXtvConflictEventStatusListenerListEx.size() == 0) {
				natSetConflictListenerHandlerCallBack(null);
			}
		}

		public void deRegisterEventStatusListener(final int xtvNotificatioGroupMask,
				final ConflictListenerEx listener) throws IllegalArgumentException {
			if (listener == null) {
				throw new IllegalArgumentException("Invalid inputs");
			}
			if (xtvNotificatioGroupMask < ResourceConflictManager.MASK_NONE) {
				throw new IllegalArgumentException("Invalid inputs");
			}
			XTVConflictEventStatusListener listenerObject = getListenerFromAppListener(listener);
			if (listenerObject != null) {

				listenerObject.xtvConflictEventStatusNotifyMask &= ~xtvNotificatioGroupMask;
				if (listenerObject.xtvConflictEventStatusNotifyMask == MASK_NONE) {
					notifyXtvConflictEventStatusListenerListEx
							.removeElement(listenerObject);
				}
			}

			if (notifyXtvConflictEventStatusListenerListEx.size() == 0 &&
					notifyXtvConflictEventStatusListenerList.size() == 0) {
				natSetConflictListenerHandlerCallBack(null);
			}
		}

		/**
		 * 
		 * @param listener
		 * @return
		 */
		private XTVConflictEventStatusListener getListenerFromAppListener(
				final ConflictListener listener) {
			XTVConflictEventStatusListener listenerObject = null;
			for (int i = 0; i < notifyXtvConflictEventStatusListenerList.size(); i++) {
				listenerObject = (XTVConflictEventStatusListener) (notifyXtvConflictEventStatusListenerList
						.elementAt(i));
				if (listenerObject.xtvConflictEventListener == listener) {
					break;
				} else {
					listenerObject = null;
				}
			}
			return listenerObject;
		}

		private XTVConflictEventStatusListener getListenerFromAppListener(
				final ConflictListenerEx listener) {
			XTVConflictEventStatusListener listenerObject = null;
			for (int i = 0; i < notifyXtvConflictEventStatusListenerListEx.size(); i++) {
				listenerObject = (XTVConflictEventStatusListener) (notifyXtvConflictEventStatusListenerListEx
						.elementAt(i));
				if (listenerObject.xtvConflictEventListenerEx == listener) {
					break;
				} else {
					listenerObject = null;
				}
			}
			return listenerObject;
		}
	}
	
	/* Native method to set conflict listner handler callback */
	private static native void natSetConflictListenerHandlerCallBack(
			XTVConflictEventStatusListenerHandler listener);

	/* Native method to check for conflict */
	private static  native int natCheckConflict(
			EventLocator xtvEventLocator, int xtvConflictTypeMask);

	/* Native method to get the conflict identifier */
	private static native int natGetConflictIdentifier(
			EventLocator xtvEventLocator, int xtvConflictType, int targetPartitionType);

	/* Native method to operate on conflict */
	private static  native int natOperateOnConflict(
			int conflictIdentifier, int sessionHandle, int conflictOperationType);

	/* Native method to commit the resolution */
	private static  native int natCommitResolution(
			int conflictIdentifier, int sessionHandle, boolean commitIfResolved);

	/* Native method to commit the resolution */
	private static native int natCancelEventInResolution(
			int conflictIdentifier, int sessionHandle,
			EventLocator xtvEventLocator);

	/* Native method to commit the resolution */
	private static  native int 	natResetEventInResolution(
			int conflictIdentifier, int sessionHandle,
			EventLocator xtvEventLocator);

	/* Native method to notify that conflict is handled */
	private static  native void natNotifyConflictHandled(
			int conflictIdentifier, int xtvConflictType);

	/* Native method to notify that conflict is handled */
	private static native int natGetConflictLiveLocator(
			DVBServiceLocator serviceLoc);

	/* Native method to get the conflict initiator */
	private static  native int natgetConflictInitiator(
			int conflictIdentifier, int sessionHandle, EventLocator xtvEventLoc);

	/* Native method to get the conflict initiator */
	private static native boolean natIsConflictExist(
			ServiceLocator dvbServiceLocator);

	/* Native method to get the conflict initiator */
    private static  native boolean natIsTunerAvailable(int seconds, int guardTimeMask);

	/* Native method to get the conflict initiator */
	private static native int natGetNextTunerSlot(int seconds, int guardTimeMask);

	private static native int natGetNumberOfConflictLiveLocators();

	private static native int natGetConflictLiveLocators(
			DVBServiceLocator[] dvbServiceLocatorArray);

}
