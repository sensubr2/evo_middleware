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
 *  File Name           :  CopyProtectionTypes.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>CopyProtectionTypes</code> interface provides application with the copy
 * protection types for the selected content.
 * 
 * <p>
 * Application can get <code>CopyProtectionTypes</code> through a previous query
 * to {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_COPY_PROTECTION}
 * </p>
 */
public interface CopyProtectionTypes {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.C */
	/**
	 * Constant to indicate that the content can be copied freely.
	 */
	public static final int COPY_FREELY = 1;

	/**
	 * Constant to indicate that the content is copy protected and can not be
	 * copied anymore.
	 */
	public static final int COPY_NO_MORE = 2;

	/**
	 * Constant to indicate that the content can be copied once only.
	 */
	public static final int COPY_ONCE = 3;

	/**
	 * Constant to indicate that the content can not be copied ever.
	 */
	public static final int COPY_NEVER = 4;
}
//[FEATURE_RICH_METADATA_END]//
