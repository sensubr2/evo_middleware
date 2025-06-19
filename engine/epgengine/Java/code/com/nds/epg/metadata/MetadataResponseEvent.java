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
 *  File Name           :  MetadataResponseEvent.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>MetadataResponseEvent</code> is used to notify the response status for
 * the metadata requests.
 * 
 * <p>
 * This interface provides application to get the response status object, the
 * requestor object for which this response belongs to and the
 * {@link MetadataDescriptor} object.
 * </p>
 * 
 * @see MetadataManager
 * @see MetadataRequestListener
 */
public interface MetadataResponseEvent {

	/**
	 * Method to return the request object for which this response belongs to.
	 * 
	 * @return {@link MetadataRequest}
	 */
	public MetadataRequest getRequest();

	/**
	 * Method to get the status event for this response which provides the error
	 * status, description etc.
	 * 
	 * @return {@link MetadataRequestStatus}
	 */
	public MetadataRequestStatus getRequestStatus();

	/**
	 * Method to get the list of descriptor object for this response using which
	 * application can get the metadata details. if request info type is
	 * IMAGE_CONTENT_QUERY then this method will return NULL object.
	 * 
	 * @return {@link MetadataDescriptorList}
	 */
	public MetadataDescriptorList getDescriptorList();

	/**
	 * Method to clear the data cache for this metadata response.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This is a <b><i>mandatory</i></b> call to be made
	 * by application when the metadata descriptors are not required anymore.
	 * Application shall make sure that number of cached metadata descriptors
	 * shall be optimal so that memory problems are not faced. <br>
	 * Once destroyed application should not use this object further to get the
	 * metadata.
	 * </p>
	 */
	public void destroy();
}
