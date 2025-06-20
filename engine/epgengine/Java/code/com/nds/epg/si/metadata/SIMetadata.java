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
 *  File Name           :  SIMetadata.java
 *  Author              :  Surendra Singh
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.si.metadata;

/**
 * <code>SIMetadata</code> interface provides SI Meta data requested by
 * application.
 * 
 * <p>
 * This interface provides application to get the long synopsis<br>
 * </p>
 * 
 */
public interface SIMetadata {
	/**
	 * Method to get the property type.
	 * 
	 * <p>
	 * Application needs to read property type and based on property types needs
	 * to type cast property object {@link SIMetadata#getProperty()}.
	 * </p>
	 * 
	 * @return {@link SIMetadataProvider#SI_METADATA_PROPERTY_LONG_SYNOPSIS}
	 */
	public int getPropertyType();

	/**
	 * Method to get the property object.
	 * 
	 * <p>
	 * Different property types are defined
	 * {@link SIMetadataProvider#SI_METADATA_PROPERTY_LONG_SYNOPSIS}.
	 * Application need to cast the output object based on property type before
	 * accessing.
	 * </p>
	 * 
	 */
	public Object getProperty();
}
