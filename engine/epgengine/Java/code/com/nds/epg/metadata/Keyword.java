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
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  Keyword.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *  Description         :  This class represents keyword string private data.	
 *
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>Keyword</code> provides interface to application for accessing the
 * keywords associated with the content.
 * 
 * <p>
 * Application can get a list of <code>Keyword</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_KEYWORD_LIST}
 * </p>
 */
public interface Keyword {

	/**
	 * Method returns the keyword string
	 * 
	 * @return the keyword
	 */
	public String getKeyword();
}
//[FEATURE_RICH_METADATA_END]//
