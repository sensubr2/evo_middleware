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
 *  Task/Module Name    :  com.nds.epg.si.metadata
 *  File Name           :  SIMetadataRequest.java
 *  Author              :  Surendra Singh
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.si.metadata;

import java.util.Hashtable;

/**
 * <code>SIMetadataRequest</code> provides interface to application for setting
 * the information that is associated like
 * <code>registerSIMetadataRequestListener</code> and sending and canceling the
 * request to Lower Layer.
 * 
 * @see SIMetadataRequestListener
 * 
 */
public interface SIMetadataRequest {

	/**
	 * Method to get the SI Meta data request type which is passed by
	 * Application while creating request object.
	 * {@link SIMetadataProvider#createSIMetadataRequest(int, Hashtable, int[])}
	 * method.
	 * 
	 * @return {@link SIMetadataProvider#SI_METADATA_REQUEST_TYPE_EVENT}
	 */
	public int getType();

	/**
	 * Method to get the SI Meta data property which is passed by Application
	 * while creating request object.
	 * {@link SIMetadataProvider#createSIMetadataRequest(int, Hashtable, int[])}
	 * method.
	 * 
	 * @return {@link SIMetadataProvider#SI_METADATA_PROPERTY_LONG_SYNOPSIS}
	 */
	public int[] getProperty();

	/**
	 * Method to get the SI Meta data request filter which is passed by
	 * Application while creating request object.
	 * {@link SIMetadataProvider#createSIMetadataRequest(int, Hashtable, int[])}
	 * method.
	 * 
	 * @return the reqDataTable, {@link Hashtable}
	 */
	public Hashtable getFilter();

	/**
	 * Method to send SI Meta data request.
	 * <p>
	 * This is an asynchronous call and once the response is available,
	 * application will be notified with the
	 * {@link SIMetadataRequestListener#notifySIMetadataResponse(SIMetadataResponseEvent)}
	 * callback method.
	 * </p>
	 * 
	 * @throws SIMetadataException
	 *             if lower layer fails to support the request or memory is not
	 *             available in system or request is already in process.
	 */
	public void send() throws SIMetadataException;

	/**
	 * Method is to cancel the already sent SI Meta data request.
	 * 
	 * @throws SIMetadataException
	 *             If request was not send previously or request was already
	 *             completed.
	 */
	public void cancel() throws SIMetadataException;

	/**
	 * Method to register the SI Meta data request listener.
	 * 
	 * <p>
	 * When response is available, application will be notified using this
	 * reqistered listener.
	 * </p>
	 * 
	 * @param reqListener
	 *            {@link SIMetadataRequestListener}
	 * 
	 * @throws IllegalArgumentException
	 *             If input is null
	 */
	public void registerSIMetadataRequestListener(
			SIMetadataRequestListener listener);
}