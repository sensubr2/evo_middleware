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
 *  File Name           :  MetadataRequestListener.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>MetadataRequestListener</code> interface is used to handle metadata
 * response events that are triggered to indicate the status of the request.
 * 
 * <P>
 * Application will get notified with the registered listner via
 * {@link MetadataRequest#registerMetadataRequestListener(MetadataRequestListener)}. <br>
 * On receiving the callback, application need to get the status object via
 * {@link MetadataResponseEvent#getRequestStatus()}. <br>
 * If the request status returned by {@link MetadataRequestStatus#getStatus()}
 * method is {@link MetadataRequestStatus#SUCCESS}, it indicate the request sent
 * previously for the metadata fetching is completed and the data is available.
 * <br>
 * For fetching the data, application need to get the {@link MetadataDescriptor}
 * object by calling {@link MetadataResponseEvent#getDescriptorList()} method. <br>
 * Once got the object, application now query the metadata property
 * corresponding to the property types present in {@link MetadataPropertyType}
 * for it to be displayed to viewer.
 * </P>
 * 
 * @see MetadataResponseEvent
 * @see MetadataDescriptor
 * @see MetadataRequest
 */
public interface MetadataRequestListener {

	/**
	 * Callback method that notifies application with the request status.
	 * 
	 * @param responseEvent
	 *            response event object i.e. {@link MetadataResponseEvent}
	 * @see MetadataResponseEvent
	 */
	public void notifyMetadataResponse(MetadataResponseEvent responseEvent);
}
