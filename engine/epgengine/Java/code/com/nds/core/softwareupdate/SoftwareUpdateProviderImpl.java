/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.device.swupgrade
 *  File Name           :  SoftwareUpdateProviderImpl.java
 *  Author              :
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

import com.nds.epg.appbase.JNI;


/**
 * <p>
 * <code>SoftwareUpdateProvider</code> abstracts all the device software upgrade
 * functionalities
 * </p>
 *
 * <p>
 * <ol>
 * <li>Application can start, stop, close the SoftwareUpdateProvider
 * {@link SoftwareUpdateProvider#start()}, {@link SoftwareUpdateProvider#stop()}
 * , {@link SoftwareUpdateProvider#dispose()}</li>
 * </ol>
 * </p>
 *
 *
 *
 * <p>
 * <strong>Code Snippet and the sequence of call flows:</strong><br>
 *
 * <pre>
 * SoftwareUpgradeRequestInfo requestInfo = {@link SoftwareUpdateRequestInfo#getInstance()};
 * requestInfo.setDevice({@link SoftwareUpdateEnabler});
 *
 * //Get provider object.
 * SoftwareUpdateProvider sttProvider = SoftwareUpdateManager.getInstance()
 * 		.getSoftwareUpdateProvider(requestInfo);
 *
 * //Once the application gets the provider object sttProvider.getDeviceSoftwareUpdateInfo() needs to be called,
 * which would return {@link UpdateIdentifier} object
 *
 * In normal mode, the software upgrade process can start only when {@link UpdateIdentifier#getUpdateStatus()} 
 * returns {@link UpdateIdentifier#UPDATE_REQUIRED}. Otherwise the application should call dispose on the provider and exit gracefully.
 *
 *
 * // If {@link UpdateIdentifier#getUpdateStatus()} returns {@link UpdateIdentifier#UPDATE_REQUIRED}, application can call start on provider 
 * to start the software update
 *
 * sttProvider.start();
 *
 * //On regular intervals, the application has to call <code>getStatus</code> to know the current status of the 
 * on going software update
 *
 * //When the status is complete or cancelled or error, the application has to call stop and dispose on the provider
 * </pre>
 * </p>
 */
public class SoftwareUpdateProviderImpl implements SoftwareUpdateProvider {

	private static final int INVALID_SESSION_ID = -1;
	private SoftwareUpdateRequestInfo requestInfo = null;
	public String deviceSoftwareVersion;
	private long sessionId;

	public SoftwareUpdateProviderImpl(SoftwareUpdateRequestInfo requestInfo) throws SoftwareUpdateException {
		this.requestInfo = requestInfo;
		this.sessionId = INVALID_SESSION_ID;
		this.deviceSoftwareVersion = null;
		final int ret = natCreateSession();
		if(ret != JNI.OK)
			throw new SoftwareUpdateException(ret);
	}
	/**
	 * Call to this API results into start software update, by creating new
	 * session.
	 *
	 *
	 * @param upddateParams
	 *            this parameter tells the software update mode. It can be
	 *            {@link SoftwareUpdateParams#NORMAL_MODE} or
	 *            {@link SoftwareUpdateParams#FORCE_MODE}
	 *
	 *
	 * @throws SoftwareUpdateException
	 *             {@link SoftwareUpdateException#SESSION_NOT_STARTED_PREVIOUSLY}
	 *             If already a session is in progress
	 *             If the start operation fails
	 *
	 */
	public void start(SoftwareUpdateParams updateParams) throws SoftwareUpdateException {
		/*
		* Set the software update params to start upgrade.
		*/
		if(updateParams == null) {
			throw new IllegalArgumentException();
		}

		if(this.sessionId == INVALID_SESSION_ID){
			throw new SoftwareUpdateException(SoftwareUpdateException.SESSION_NOT_STARTED_PREVIOUSLY);
		}

		final int ret = natStart(updateParams);

		if(ret != JNI.OK)
			throw new SoftwareUpdateException(ret);
	}
	/**
	 * Call to this API results into stopping software update process
	 *
	 * @throws SoftwareUpdateException
	 *             {@link SoftwareUpdateException#SESSION_NOT_STARTED_PREVIOUSLY}
	 *             If the stop operation fails
	 *
	 */
	public void stop() throws SoftwareUpdateException {
		/*
		 * Check whether the session is already created or not. If not, then
		 * throw the exception.
		 */
		if (this.sessionId == INVALID_SESSION_ID) {
			throw new SoftwareUpdateException(SoftwareUpdateException.SESSION_NOT_STARTED_PREVIOUSLY);
		}

		/* Stop the voice data. */
		final int ret = natStop();

		if(ret != JNI.OK)
			throw new SoftwareUpdateException(ret);
	}

	/**
	 * Method to destroy the provider session.
	 * <p>
	 * <b>[Note]:</b> This is the must to call method after software update or
	 * once queried for the {@link UpdateIdentifierImpl}. This will free up the
	 * resources which was allocated for this session.
	 * </p>
	 *
	 * @throws SoftwareUpdateException
	 *             {@link SoftwareUpdateException#SESSION_NOT_STARTED_PREVIOUSLY}
	 *             If the dispose operation fails
	 *
	 */
	public void dispose() throws SoftwareUpdateException {
		/*
		 * Check whether the session is already created or not. If not, then
		 * throw the exception.
		 */
		if (this.sessionId == INVALID_SESSION_ID) {
			throw new SoftwareUpdateException(SoftwareUpdateException.SESSION_NOT_STARTED_PREVIOUSLY);
		}

		final int ret = natDestroySession();
		if(ret != JNI.OK)
			throw new SoftwareUpdateException(ret);
		this.sessionId = INVALID_SESSION_ID;
	}

	/**
	 * This method is called to know if the Device software can be upgraded.
	 *
	 * @param upddateParams
	 *            this parameter tells the software update mode. It can be
	 *            {@link SoftwareUpdateParams#NORMAL_MODE} or
	 *            {@link SoftwareUpdateParams#FORCE_MODE}
	 *
	 * @return DeviceSoftwareInfo has the information such as software is
	 *         updatable, if not what is the reason code
	 *
	 * @Throws SoftwareUpdateException when this operation fails
	 *
	 */
	public UpdateIdentifier checkSoftwareUpdate(SoftwareUpdateParams updateParams) throws SoftwareUpdateException {
		if(updateParams == null) {
			throw new IllegalArgumentException();
		}

		UpdateIdentifier updateIdentifier =  new UpdateIdentifierImpl();

		final int ret = natCheckSoftwareUpdate(updateParams, updateIdentifier);

		if(ret != JNI.OK)
			throw new SoftwareUpdateException(ret);
		return updateIdentifier;
	}

	/**
	 * Gets the Device software version
	 *
	 * @return Device software version
	 *
	 * @Throws SoftwareUpdateException when this operation fails
	 *
	 */
	public String getDeviceSoftwareVersion() throws SoftwareUpdateException {
		final int ret = natGetDeviceSoftwareVersion();
		if (ret != JNI.OK) {
			throw new SoftwareUpdateException(ret);
		}
		return this.deviceSoftwareVersion;
	}

	/**
	 * The status method provides the details like the software upgrade is
	 * progress or completed or cancelled etc.,
	 *
	 *
	 * Also this Status info would have information like software update
	 * percentage
	 *
	 * @return SoftwareUpdateStatus
	 *
	 * @throws SoftwareUpdateException when this operation fails
	 *
	 */
	public SoftwareUpdateStatus getStatus() throws SoftwareUpdateException {
		SoftwareUpdateStatus softwareUpdateStatus = new SoftwareUpdateStatusImpl();
		final int  ret = natGetStatus(softwareUpdateStatus);

		if(ret != JNI.OK)
			throw new SoftwareUpdateException(ret);
		return softwareUpdateStatus;
	}

	private native int natCreateSession();
	private native int natDestroySession();
	private native int natStop();
	private native int natCheckSoftwareUpdate(SoftwareUpdateParams updateParams, UpdateIdentifier updateIdentifier);
	private native int natGetStatus(SoftwareUpdateStatus softwareUpdateStatus);
	private native int natStart(SoftwareUpdateParams updateParams);
	private native int natGetDeviceSoftwareVersion();
}
