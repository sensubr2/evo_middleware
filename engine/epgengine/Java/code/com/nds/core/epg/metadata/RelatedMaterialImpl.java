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
 *  File Name           :  RelatedMaterialImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.appbase.Locator;
import com.nds.core.epg.appbase.ContentUtilImpl;
import com.nds.epg.metadata.RelatedMaterial;

public class RelatedMaterialImpl implements RelatedMaterial {

	private String contentIdentifier;
	private long selfHandle;
	private int materialClassificationType;
	private int materialContentType;

	/*
	 * Default constructor
	 */
	protected RelatedMaterialImpl() {
		this.contentIdentifier = null;
		this.materialClassificationType = 0;
		this.selfHandle = 0;
		this.materialContentType = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.RelatedMaterial#getClassificationType()
	 */
	public int getClassificationType() {
		return this.materialClassificationType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.RelatedMaterial#getContentType()
	 */
	public int getContentType() {
		return this.materialContentType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.RelatedMaterial#getLocator()
	 */
	public Locator getLocator() {
		return ContentUtilImpl.getLocator(this.contentIdentifier);
	}
}
//[FEATURE_RICH_METADATA_END]//
