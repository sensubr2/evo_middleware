//[FEATURE_RICH_METADATA_START]//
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
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  ContentDeliveryImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.appbase.Locator;
import com.nds.core.epg.appbase.ContentUtilImpl;
import com.nds.epg.metadata.ContentDelivery;

public class ContentDeliveryImpl implements ContentDelivery {

	private String contentIdentifier;
	private String uri;
	private String physicalContentId;
	private String keyFileUrl;
	private long selfHandle;
	private long fileSize;
	private int deliveryType;

	/*
	 * Default constructor
	 */
	protected ContentDeliveryImpl() {
		contentIdentifier = null;
		uri = null;
		physicalContentId = null;
		keyFileUrl = null;
		selfHandle = 0;
		fileSize = 0;
		deliveryType = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ContentDelivery#getUri()
	 */
	public String getUri() {
		return this.uri;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ContentDelivery#getDeliveryType()
	 */
	public int getDeliveryType() {
		return this.deliveryType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ContentDelivery#getPysicalContentId()
	 */
	public String getPysicalContentId() {
		return this.physicalContentId;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ContentDelivery#getKeyFileURL()
	 */
	public String getKeyFileURL() {
		return this.keyFileUrl;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ContentDelivery#getLocator()
	 */
	public Locator getLocator() {
		return ContentUtilImpl.getLocator(this.contentIdentifier);
	}
	
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ContentDelivery#getFileSize()
	 */
	public long getFileSize() {
		return this.fileSize;
	}
}
//[FEATURE_RICH_METADATA_END]//
