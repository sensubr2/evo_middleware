/* **************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ConflictEventImpl.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Implementation class for run time conflict notification.
 *
 ******************************************************************************/
package com.nds.core.epg.rcm;

import java.util.Hashtable;

import com.nds.epg.appbase.JNI;
import com.nds.epg.rcm.ConflictEvent;

public class ConflictEventImpl implements ConflictEvent {

	private Hashtable initiatorHash;
	private int notificationType;
	private int conflictType;

	/*
	 * Default constructor . ConflictEvent object can be created from out of
	 * this package (iTVTransitionInfoImpl)
	 */

	public ConflictEventImpl() {
		this.initiatorHash = null;
		this.notificationType = 0;
		this.conflictType = 0;
	}

	/*
	 * Getting initiator parameters done in constructor itself as App Engine
	 * cache has to be freed up immediately
	 */
	protected ConflictEventImpl(final int notificationType,
			final int conflictType, final int locType) {
		this.notificationType = notificationType;
		this.conflictType = conflictType;
		this.initiatorHash = null;
		this.fillConflictInitiatorHash(locType);
	}

	private void fillConflictInitiatorHash(final int locType) {
		
		final int[] paramTypes = natGetConflictInitiatorParamTypes();
		this.initiatorHash = null;

		if (0 < paramTypes.length) {
			final ConflictInitiatorParams conflictInitiator = new ConflictInitiatorParams(
					paramTypes, locType);

			if (JNI.OK == natGetConflictEventInitiatorInfo(conflictInitiator)) {
				this.initiatorHash = conflictInitiator
						.getConflictInitiatorHash();
		}

	}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictEvent#getConflictInitiatorInfo()
	 */
	public Hashtable getConflictInitiatorInfo() {
		return this.initiatorHash;
	}

	/*
	 * This function exposed only to call from ITVTransitionInfoImpl to get/fill
	 * the initiator info from native to ConflictEvent object.This method is not exposed in ConflictEvent interface. 
	 */
	public int getiTVExitConflictInitiator(final int locType) {
		int retVal = JNI.OK;
		fillConflictInitiatorHash(locType);
		if (null == this.initiatorHash) {
			retVal = JNI.ERROR;
		}
		
		return retVal;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictEvent#getConflictTypeMask()
	 */
	public int getConflictTypeMask() {
		return this.conflictType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.rcm.ConflictEvent#getConflictNotificationType()
	 */
	public int getConflictNotificationType() {
		return this.notificationType;
	}

	protected void finalize() throws Throwable {
		natFreeConflictEventNativeResource();
	}

	/* Native methods */
	private static native int natGetConflictEventInitiatorInfo(
			ConflictInitiatorParams conflictInitiator);

	private static native int[] natGetConflictInitiatorParamTypes();

	private static native void natFreeConflictEventNativeResource();
}
