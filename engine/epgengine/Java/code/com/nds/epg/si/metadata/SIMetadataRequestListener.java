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
 *  File Name           :  SIMetadataRequestListener.java
 *  Author              :  Surendra Singh
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.si.metadata;

/**
 * <code>SIMetadataRequestListener</code> interface is used to handle SI Meta
 * data response events that are triggered to indicate the status of the request
 * {@link SIMetadataRequest}.
 * 
 * <P>
 * Application will get notified with the registered listener via
 * {@link SIMetadataRequest#registerSIMetadataRequestListener(SIMetadataRequestListener)}
 * . <br>
 * On receiving the callback, application need to get request status via
 * {@link SIMetadataResponseEvent#getRequestStatus()}. <br>
 * If the request status returned by
 * {@link SIMetadataResponseEvent#getRequestStatus()} method is
 * {@link SIMetadataResponseEvent#SUCCESS}, it indicate the request sent
 * previously for the Event Info fetching is completed and the data is
 * available. <br>
 * For fetching the data, application need to get the {@link SIMetadata} object
 * by calling {@link SIMetadataResponseEvent#getSIMetadataList()} method. <br>
 * Once got the object, application now query the SI Meta data property type
 * {@link SIMetadata#getPropertyType()}and Property value
 * {@link SIMetadata#getProperty()} corresponding to the property types present
 * in SI Meta data{@link SIMetadata}.
 * </P>
 * 
 * @see SIMetadataResponseEvent
 * @see SIMetadata
 * @see SIMetadataRequest
 */
public interface SIMetadataRequestListener {
	/**
	 * Callback method that notifies application with the request status.
	 * 
	 * @param responseEvent
	 *            response event object i.e. {@link SIMetadataResponseEvent}
	 */
	public void notifySIMetadataResponse(SIMetadataResponseEvent responseEvent);
}
