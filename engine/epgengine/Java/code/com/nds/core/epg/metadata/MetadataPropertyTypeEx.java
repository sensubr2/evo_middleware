//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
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
 *  File Name           :  MetadataPropertyTypeEx.java
 *  Author              :  Vikas Singh
 *  Originated          :  22-02-2013
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataPropertyType;

public interface MetadataPropertyTypeEx	extends MetadataPropertyType {
	/**
	 * Property identifier constant for getting the sub classification content.
	 * 
	 * <p>
	 * This is an internal property which when fetched will return
	 * {@link MetadataDescriptorList}.	 
	 * </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_OBJECT = 53;

    /**
	 * Property identifier constant for getting node details from 
	 * ClassificationIDMap interface.
	 * 
	 * <p>
	 * This is an internal property which when fetched will return
	 * {@link MetadataList}. 
	 * </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_NODE = 60;
}
//[FEATURE_RICH_METADATA_END]//

