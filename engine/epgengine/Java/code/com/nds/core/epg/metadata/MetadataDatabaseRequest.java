//[FEATURE_VOD_PHASE3_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  MetadataDatabaseRequest.java
 *  Author              :  Sunil Kumar R
 *  Originated          :  
 *
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import java.util.Vector;

import com.nds.epg.appbase.JNI;
import com.nds.epg.metadata.MetadataDatabaseRequestListener;
import com.nds.epg.metadata.MetadataDatabaseResponseEvent;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataManager;

/**
 * <code>MetadataDatabaseRequest</code> interface is used to request the the
 * database download, if database status is not
 * {@link MetadataManager#DATABASE_NOT_LOADED} checked using
 * {@link MetadataManager#getDatabaseLoadStatus(int, int) }
 * 
 */
public class MetadataDatabaseRequest {

	private DatabaseRequestStatusHandler databaseReqHandler;

	private static final int SIZE = 5;

	public MetadataDatabaseRequest() {
		databaseReqHandler = new DatabaseRequestStatusHandler();
	}

	/**
	 * private class to associate listener with property id and content type.
	 * 
	 */
	private class DatabaseStatusListener {

		private int dbContentType = 0;
		private int dbPropertyId = 0;
		private MetadataDatabaseRequestListener dbReqListener = null;

		public DatabaseStatusListener(final int contentType,
				final int propertyID,
				final MetadataDatabaseRequestListener objListener) {
			dbContentType = contentType;
			dbPropertyId = propertyID;
			dbReqListener = objListener;
		}
	}

	/**
	 * This private class is used to notify the DB Request Status Change. <br>
	 * This class registers the {@link MetadataDatabaseRequestListener} based on
	 * the contentType and propertyID value set by application. If application
	 * is trying to register the listener with the same contentType and
	 * propertyID, then the requested listener will not be registered. This
	 * class also deregisters the listener, when ever application request to
	 * stop the database status notification reaching them.
	 */
	private class DatabaseRequestStatusHandler {

		/**
		 * Database request status listener Vector.
		 */
		private Vector notifyDBStatusListenerList = null;

		/**
		 * Database status listener native callback method.
		 */
		public void databaseRequestStatusNotify(final int contentType,
				final int propertyId, final int loadStatus,
				final int failureReason,final int failureCode) {
			
	        DatabaseStatusListener listener = null;
			final MetadataDatabaseResponseEvent dbResponseEvent = new MetadataDatabaseResponseEventImpl(
					loadStatus, failureReason, failureCode);

			listener = getListenerFromAppListener(contentType, propertyId);

			if (listener != null) {
				listener.dbReqListener
						.notifyMetadataDatabaseResponse(dbResponseEvent);
			}
		}

		/* Default Constructor */
		protected DatabaseRequestStatusHandler() {
			notifyDBStatusListenerList = new Vector(0, SIZE);
		}

		public boolean registerDataBaseStatusListener(final int contentType,
				final int propertyID,
				final MetadataDatabaseRequestListener objListener) {
			DatabaseStatusListener dbStatusListener = null;
			boolean retValue = false;

			if (notifyDBStatusListenerList.size() == 0) {
				natSetDBStatusHandlerCallBack(databaseReqHandler);
			}

			dbStatusListener = getListenerFromAppListener(contentType,
					propertyID);
			if (dbStatusListener == null) {
				dbStatusListener = new DatabaseStatusListener(contentType,
						propertyID, objListener);
				notifyDBStatusListenerList.addElement(dbStatusListener);
				retValue = true;
			}
			return retValue;
		}

		public void deRegisterDataBaseStatusListener(
				final MetadataDatabaseRequestListener listener) {
			if (listener == null) {
				throw new IllegalArgumentException();
			}
			DatabaseStatusListener dbStatusListener = null;

			for (int i = 0; i < notifyDBStatusListenerList.size(); i++) {
				dbStatusListener = (DatabaseStatusListener) (notifyDBStatusListenerList
						.elementAt(i));
				if (dbStatusListener.dbReqListener == listener) {
					break;
				}
				dbStatusListener = null;
			}

			if (dbStatusListener != null) {
				notifyDBStatusListenerList.removeElement(dbStatusListener);
			}

			if (notifyDBStatusListenerList.size() == 0) {
				natSetDBStatusHandlerCallBack(null);
			}
		}

		private DatabaseStatusListener getListenerFromAppListener(
				final int contentType, final int propertyID) {
			DatabaseStatusListener listenerObject = null;

			for (int i = 0; i < notifyDBStatusListenerList.size(); i++) {
				listenerObject = (DatabaseStatusListener) (notifyDBStatusListenerList
						.elementAt(i));
				if ((listenerObject.dbContentType == contentType)
						&& (listenerObject.dbPropertyId == propertyID)) {
					break;
				}
				listenerObject = null;
			}
			return listenerObject;
		}
	}

	protected void requestDatabaseDownload(final int contentType,
			final int propertyID, final MetadataDatabaseRequestListener listener)
			throws MetadataException {

		if ((listener == null)
				|| (contentType != MetadataManager.CONTENT_TYPE_METADATA)
				|| ((propertyID != MetadataManagerImpl.PROPERTY_ID_ASSET_METADATA)&& 
					((propertyID != MetadataManagerImpl.PROPERTY_ID_CACHED_RECOMMENDATION)&&
					(propertyID != MetadataManagerImpl.PROPERTY_ID_CACHED_PROMO_RECOMMENDATION)))) {
			throw new IllegalArgumentException();
		}
		final boolean registered = databaseReqHandler
				.registerDataBaseStatusListener(contentType, propertyID,
						listener);

		if (registered) {
			final int retVal = natRequestDatabaseLoad(contentType, propertyID);
			if (retVal != JNI.OK) {
				cancelDatabaseDownloadRequest(listener);
				MetadataManagerImpl
						.throwMetadataExceptionFromReturnStatus(retVal);
			}
		} else {
			throw new MetadataException(MetadataException.REQUEST_IN_PROGRESS);
		}
	}

	protected void cancelDatabaseDownloadRequest(
			final MetadataDatabaseRequestListener listener)
			throws MetadataException {

		if (listener == null) {
			throw new IllegalArgumentException();
		}
		databaseReqHandler.deRegisterDataBaseStatusListener(listener);
	}

	private static native int natRequestDatabaseLoad(int contentType,
			int propertyID);

	private static native void natSetDBStatusHandlerCallBack(
			DatabaseRequestStatusHandler handler);
}
//[FEATURE_VOD_PHASE3_END]//