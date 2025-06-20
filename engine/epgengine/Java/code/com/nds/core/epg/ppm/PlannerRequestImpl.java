/****************************************************************************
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
 *  Task/Module Name    :  com.nds.core.epg.ppm
 *  File Name           :  PlannerRequestImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.ppm;

import com.nds.core.epg.appbase.ContentUtilImpl;
import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.system.DiskDuration;
import com.nds.epg.system.DiskSpace;
import com.nds.core.epg.ppm.DiskDurationImpl;

public class PlannerRequestImpl implements PlannerRequest {

	private PlannerRequestInfo reqInfo;
	private PlannerRequestListener reqListener;
	private PlannerRequestNotificationHandler handler;
	private long reqHandle;
	private boolean isReqInProgress;
	private boolean isReqExecuted;

	protected PlannerRequestImpl() {
		// default constructor
	}

	protected PlannerRequestImpl(final PlannerRequestInfo reqInfo)
			throws PlannerException {
		this.reqInfo = reqInfo;
		this.reqListener = null;
		this.isReqInProgress = false;
		this.isReqExecuted = false;
		this.reqHandle = PlannerManagerImpl.INVALID_HANDLE;
		this.handler = new PlannerRequestNotificationHandler();
		final int retVal = natCreatePlannerRequest(reqInfo.getRequestType());
		PlannerManagerImpl.throwPPMExceptionFromReturnStatus(retVal);
	}

	/* ***********************Native function **************************** */
	private native int natCreatePlannerRequest(int requestType);

	private static native int natSend(long reqHandle);

	private native int natDestroy();

	private native void natDispose();

	/* ****************************************************************** */
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerRequest#execute()
	 */
	public void send() throws PlannerException {
		if (this.reqHandle == PlannerManagerImpl.INVALID_HANDLE) {
			throw new PlannerException(PlannerException.INVALID_REQUEST_HANDLE);
		}

		/* Request is either in progress or Request execution is complete */
		if ((this.isReqInProgress == true) || (this.isReqExecuted == true)) {
			throw new PlannerException(PlannerException.INVALID_OPERATION);
		}

		/*
		 * Request listened is not registered, can't notify results so don't
		 * execute
		 */
		if (this.reqListener == null) {
			throw new PlannerException(PlannerException.LISTENER_NOT_REGISTERED);
		}

		final int retVal = natSend(this.reqHandle);
		PlannerManagerImpl.throwPPMExceptionFromReturnStatus(retVal);

		/* Update the flag indicating that request is in progress. */
		isReqInProgress = true;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerRequest#destroy()
	 */
	public void destroy() throws PlannerException {
		if (this.reqHandle == PlannerManagerImpl.INVALID_HANDLE) {
			throw new PlannerException(PlannerException.INVALID_REQUEST_HANDLE);
		}

		final int retVal = natDestroy();
		this.reqHandle = PlannerManagerImpl.INVALID_HANDLE;
		isReqInProgress = false;
		PlannerManagerImpl.throwPPMExceptionFromReturnStatus(retVal);
	}

	/*
	 * The class finalizer. Implicitly invoked by std VM when an object is no
	 * longer required.
	 */
	public void finalize() throws Throwable {
		natDispose();
		this.reqHandle = PlannerManagerImpl.INVALID_HANDLE;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.ppm.PlannerRequest#registerPlannerRequestListener(com.nds
	 * .epg.ppm.PlannerRequestListener)
	 */
	public void registerPlannerRequestListener(
			final PlannerRequestListener reqListener) {
		if (reqListener == null) {
			throw new IllegalArgumentException();
		}

		this.reqListener = reqListener;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerRequest#getRequestInfo()
	 */
	public PlannerRequestInfo getRequestInfo() {
		return this.reqInfo;
	}

	private class PlannerRequestNotificationHandler {

		public void plannerResponseStatus(final PlannerRequest requestor,
				final int reqStatus, final String contentIdentifier,
				final long extValue1, final long extValue2, final long extValue3, final long extValue4) {

			Locator locator = null;

			if (reqListener != null) {
				
				if (PlannerRequestType.FETCH == requestor.getRequestInfo()
						.getRequestType()) {
					/* extValue1 denotes Full duration,
					 * extValue2 denotes Free duration, 
					 * extValue3 denotes booked content duration
					 * extValue4 denotes used/recorded duration 
					 * 
					 * Before creating object FETCH type to be checked*  
					 * */
					// DISK SPACE WITH ONLY DURATION ONLY FOR LEGACY // DEPRECATED
					DiskSpace diskSpace = new DiskSpaceImpl((int)extValue1,
							(int) extValue2, (int) extValue3, (int)extValue4);
					DiskSpace[] diskSpaceArray = new DiskSpace[]{diskSpace};
					
					DiskDuration[] diskDurationArray = null;
					DiskDuration diskDuration = new DiskDurationImpl(extValue1,
							extValue2, extValue3, extValue4);

					diskDurationArray = new DiskDuration[] { diskDuration };
					reqListener.onPlannerResponse(new PlannerResponseEventImpl(
							requestor, reqStatus, null, diskSpaceArray, diskDurationArray));
				} else {
					if (contentIdentifier != null) {
						locator = ContentUtilImpl.getLocator(contentIdentifier);
					}

					/* extValue1 denotes Conflict Mask */
					reqListener.onPlannerResponse(new PlannerResponseEventImpl(
							requestor, reqStatus, locator, (int)extValue1));
				}
			}

			/* update the request in progress flag */
			isReqInProgress = false;
			/* update the request execution complete flag */
			isReqExecuted = true;
		}

		protected PlannerRequestNotificationHandler() {
			/* Internal to the class */
		}
	}
}