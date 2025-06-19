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
 *  File Name           :  SIMetadataResponseEvent.java
 *  Author              :  Surendra Singh
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.si.metadata;

/**
 * <code>SIMetadataResponseEvent</code> is used to notify the response status
 * for the SI Meta data requests {@link SIMetadataRequest}.
 * 
 * <p>
 * This interface provides application to get the response status, request
 * object for which this response belongs to and SI Meta data list
 * {@link SIMetadataList} object.
 * </p>
 * 
 * @see SIMetadataRequest
 * @see SIMetadataRequestListener
 */

public interface SIMetadataResponseEvent {

	/**
	 * Constant to be used to check for request success
	 */
	public static final int SUCCESS = 0;

	/**
	 * Constant to be used to check for request failure
	 */
	public static final int FAILURE = 1;

	/**
	 * Method to get the request object for which this response belongs to.
	 * 
	 * @return {@link SIMetadataRequest}
	 */
	public SIMetadataRequest getRequest();

	/**
	 * Method to get the request status for this response.
	 * 
	 * @return {@link SIMetadataResponseEvent#SUCCESS},
	 *         {@link SIMetadataResponseEvent#FAILURE}
	 */
	public int getRequestStatus();

	/**
	 * Method to get the list of SI Meta data{@link SIMetadata} object for this
	 * response using which application can get the SI Meta data
	 * {@link SIMetadata}.
	 * 
	 * @return {@link SIMetadataList}
	 */
	public SIMetadataList getSIMetadataList();
}
