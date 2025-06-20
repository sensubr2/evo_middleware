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
 *  File Name           :  UsageTypes.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>UsageTypes</code> provides different usage types constants to
 * application for requesting the metadata for.
 * 
 * <p>
 * Application can get <code>UsageTypes</code> through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_CONTENT_USAGE}
 * </p>
 */
public interface UsageTypes {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.C */
	/**
	 * Constant to indicate that the usage type is Trailer.
	 */
	public static final int TRAILER = 1;

	/**
	 * Constant to indicate that the usage type is Main Feature.
	 */
	public static final int MAIN_FEATURE = 2;
}
//[FEATURE_RICH_METADATA_END]//
