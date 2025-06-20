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
 *  File Name           :  MetadataDatabaseRequestListener.java
 *  Author              :  Satish A
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>MetadataDatabaseRequestListener</code> interface is used to handle metadata
 * database response events that are triggered to indicate the status of the request.
 * 
 * 
 * @see MetadataDatabaseResponseEvent
 */
public interface MetadataDatabaseRequestListener {

	/**
	 * Callback method that notifies application with the database request
	 * status.
	 * 
	 * @param responseEvent
	 *            response event object i.e.
	 *            {@link MetadataDatabaseResponseEvent}
	 */
	public void notifyMetadataDatabaseResponse(
			MetadataDatabaseResponseEvent responseEvent);
}
