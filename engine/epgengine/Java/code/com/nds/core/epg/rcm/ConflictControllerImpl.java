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
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ConflictControllerImpl.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Controller class for all kind of conflict actions/operations.
 ******************************************************************************/
package com.nds.core.epg.rcm;

import java.util.Hashtable;

import com.nds.epg.rcm.ConflictActionEvent;
import com.nds.epg.rcm.ConflictActionListener;
import com.nds.epg.rcm.ConflictController;
import com.nds.epg.rcm.ConflictException;
import com.nds.epg.rcm.ConflictItem;
import com.nds.epg.rcm.ConflictParam;
import com.nds.epg.rcm.ConflictSet;

public class ConflictControllerImpl implements ConflictController {

	/*
	 * Invalid request tag for the action on controller
	 */
	protected static final int CONFLICT_REQUEST_TAG_INVALID = 0;
	
	/*
     * Invalid handle
     */
	private static final int INVALID_CONFCONTROLLER_HANDLE = 0;
	
	private ConflictInitiatorParams conflictInitiatorParams = null;
	private ConflictActionListenerHandler conflictActionListenerHandler = null;
	private Hashtable conflictInitiatorHash = null;
	/*
	 * Conflict Action Response listener.
	 */
	private ConflictActionListener conflictActionListener = null;

	private int controllerHandle;

	/*
	 * Default constructor
	 */
	private ConflictControllerImpl() {
		this.controllerHandle = INVALID_CONFCONTROLLER_HANDLE;
	}

	protected ConflictControllerImpl(final Hashtable conflictInitiator) {
		this.controllerHandle = INVALID_CONFCONTROLLER_HANDLE;
		this.conflictInitiatorParams = new ConflictInitiatorParams(
				conflictInitiator);
		this.conflictInitiatorHash = conflictInitiator;
		this.conflictActionListenerHandler = new ConflictActionListenerHandler();
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictController#getConflictInitiatorInfo()
	 */
	public Hashtable getConflictInitiatorInfo() {
		return this.conflictInitiatorParams.getConflictInitiatorHash();
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.rcm.ConflictController#registerConflictActionListener(com
	 * .nds.epg.rcm.ConflictActionListener)
	 */
	public void registerConflictActionListener(
			final ConflictActionListener listener) throws ConflictException {

		if (null == listener) {
			throw new IllegalArgumentException();
		}
		if (null == this.conflictActionListener) {
			final int retVal = natSetConflictActionListener(this,
					conflictActionListenerHandler);
			ResourceConflictManagerImpl
					.throwConflictExceptionFromReturnStatus(retVal);
		}

		/*
		 * listener overridden here, application has to take care of which one
		 * registered latest
		 */
		this.conflictActionListener = listener;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.rcm.ConflictController#deRegisterConflictActionListener(com
	 * .nds.epg.rcm.ConflictActionListener)
	 */
	public void deRegisterConflictActionListener(
			final ConflictActionListener listener) {
		if ((null == listener)
				|| ((null != this.conflictActionListener) && (listener != this.conflictActionListener))) {
			throw new IllegalArgumentException();
		}

		if (null != this.conflictActionListener) {
			natSetConflictActionListener(this, null);
			this.conflictActionListener = null;
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictController#checkConflict()
	 */
	public int checkConflict() throws ConflictException {

		if (null == conflictActionListener) {
			throw new IllegalArgumentException();
		}
		final Integer requestTag = new Integer(CONFLICT_REQUEST_TAG_INVALID);

		final int retVal = natCheckConflict(requestTag);
		ResourceConflictManagerImpl
				.throwConflictExceptionFromReturnStatus(retVal);

		return requestTag.intValue();
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictController#getConflictSets(int)
	 */
	public int getConflictSets(final int conflictTypeMask)
			throws ConflictException {

		if ((null == conflictActionListener)
				|| (conflictTypeMask < ConflictParam.ConflictType.TUNER_IMMEDIATE)) {
			throw new IllegalArgumentException();
		}
		final Integer requestTag = new Integer(0);

		final int retVal = natRequestConflictSets(requestTag, conflictTypeMask);
		ResourceConflictManagerImpl
				.throwConflictExceptionFromReturnStatus(retVal);

		return requestTag.intValue();
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictController#getConflictItemList(int)
	 */
	public int getConflictItemList(final int conflictTypeMask)
			throws ConflictException {
		if ((null == conflictActionListener)
				|| (conflictTypeMask < ConflictParam.ConflictType.TUNER_IMMEDIATE)) {
			throw new IllegalArgumentException();
		}
		final Integer requestTag = new Integer(CONFLICT_REQUEST_TAG_INVALID);

		final int retVal = natRequestConflictItemList(requestTag,
				conflictTypeMask);
		ResourceConflictManagerImpl
				.throwConflictExceptionFromReturnStatus(retVal);

		return requestTag.intValue();
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictController#resolveConflict(int,
	 * com.nds.epg.rcm.ConflictSet)
	 */
	public int resolveConflict(final int conflictType, final ConflictSet set)
			throws ConflictException {
		if ((null == conflictActionListener) || (null == set)
				|| (conflictType < ConflictParam.ConflictType.TUNER_IMMEDIATE)) {
			throw new IllegalArgumentException();
		}
		final Integer requestTag = new Integer(CONFLICT_REQUEST_TAG_INVALID);

		final int retVal = natResolveConflictBySet(requestTag, set,
				conflictType);
		ResourceConflictManagerImpl
				.throwConflictExceptionFromReturnStatus(retVal);

		return requestTag.intValue();
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictController#resolveConflict(int,
	 * com.nds.epg.rcm.ConflictItem[])
	 */
	public int resolveConflict(final int conflictType,
			final ConflictItem[] conflictItems) throws ConflictException {
		return this.resolveConflict(conflictType, conflictItems, true);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictController#testConflictResolution(int,
	 * com.nds.epg.rcm.ConflictItem[])
	 */
	public int testConflictResolution(final int conflictType,
			final ConflictItem[] conflictItems) throws ConflictException {
		return this.resolveConflict(conflictType, conflictItems, false);
	}

	/* Below private function decide test or resolve the conflicts */
	private int resolveConflict(final int conflictTypeMask,
			final ConflictItem[] items, final boolean resolve)
			throws ConflictException {
		if ((null == conflictActionListener)
				|| (null == items)
				|| (0 == items.length)
				|| (conflictTypeMask < ConflictParam.ConflictType.TUNER_IMMEDIATE)) {
			throw new IllegalArgumentException();
		}

		for (int loop = 0; loop < items.length; loop++) {
			if (null == items[loop]) {
				throw new IllegalArgumentException();
			}
		}

		final Integer requestTag = new Integer(CONFLICT_REQUEST_TAG_INVALID);
		/*
		 * will only test the results by passing 3rd param false, application
		 * has to call resolveConflict
		 */
		final int retVal = natResolveConflictByItems(requestTag, items,
				conflictTypeMask, resolve);
		ResourceConflictManagerImpl
				.throwConflictExceptionFromReturnStatus(retVal);

		return requestTag.intValue();
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictController#dispose()
	 */
	public void dispose() throws ConflictException {
		if (null != conflictActionListenerHandler) {
			natSetConflictActionListener(this, null);
			this.conflictActionListener = null;
			this.conflictActionListenerHandler = null;
		}
		final int retVal = natFreeResources();
		ResourceConflictManagerImpl
				.throwConflictExceptionFromReturnStatus(retVal);
	}

	/*
	 * This class finalizer implicitly invoked by std VM when an object is no
	 * longer required.
	 */
	protected void finalize() throws Throwable {
		natFreeResources();
	}

	/* Native Methods */
	public native int natSetConflictActionListener(Object controller,
			Object listener);

	public native int natCheckConflict(Integer requestTag);

	public native int natRequestConflictSets(Integer requestTag,
			int conflictTypeMask);

	public native int natRequestConflictItemList(Integer requestTag,
			int conflictTypeMask);

	public native int natResolveConflictBySet(Integer requestTag,
			ConflictSet set, int conflictType);

	public native int natResolveConflictByItems(Integer requestTag,
			ConflictItem[] conflictItems, int conflictType, boolean commit);

	public native int natFreeResources();
	
	/*
	 * Inner class for conflict action notifications
	 */
	private class ConflictActionListenerHandler {

		private ConflictActionEvent conflictActionEvent = null;
		
		public void conflictActionResponseNotify(final int eventType,
				final int requestTag, final int actionStatus,
				final int extraData) {

			conflictActionEvent = null;
			if (null != conflictActionListener) {
				switch (eventType) {

				case ConflictActionEvent.CONFLICT_CHECK_ACTION_EVENT_TYPE:
					conflictActionEvent = new ConflictCheckActionEventImpl();
					((ConflictCheckActionEventImpl)conflictActionEvent).getConflictStatusFromNativeCache(
							requestTag, actionStatus, extraData);
					break;
				case ConflictActionEvent.CONFLICT_ITEM_RETRIEVAL_ACTION_EVENT_TYPE:
					conflictActionEvent = new ConflictItemsRetrievalActionEventImpl(
							requestTag, actionStatus, extraData);
					break;
				case ConflictActionEvent.CONFLICT_RESOLUTION_ACTION_EVENT_TYPE:
					conflictActionEvent = new ConflictResolutionActionEventImpl(
							requestTag, actionStatus, extraData);
					break;
				case ConflictActionEvent.CONFLICT_SET_RETRIEVAL_ACTION_EVENT_TYPE:
					conflictActionEvent = new ConflictSetsRetrievalActionEventImpl(
							requestTag, actionStatus, extraData);
					break;
				default:
					break;
				}
				if (null != conflictActionEvent) {
					conflictActionListener
							.onConflictActionNotification(conflictActionEvent);
				}
			}
		}
		
		protected ConflictActionListenerHandler() {
			this.conflictActionEvent = null;
		}		
	}
}
