//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
 *  Copyright (c) 2018  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  ClassificationSearchPrefixes.java
 *  Author              :  Philip James
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>ClassificationSearchPrefixes</code>
 * <code>defines supported classification search prefixes</code>.
 *
 */
public interface ClassificationSearchPrefixes {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.C */
	/**
	 * Constant to indicate start of string search.
	 */
	public static final int START_OF_STRING = 1;

	/**
	 * Constant to indicate partial string search.
	 */
	public static final int STRING_CONTAINS = 2;

	/**
	 * Constant to indicate the whole string search.
	 */
	public static final int WHOLE_STRING = 3;

}
//[FEATURE_RICH_METADATA_END]//
