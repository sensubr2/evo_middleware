/* ***************************************************************************
 *  Created on Aug 12, 2010
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  cacheManager1
 *  File Name           :  cacheManager1TestCaseConstants.java
 *  Author              :  Sindhuraj.G
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.cacheManager1;

/**
 * Constants for the CacheManager1 TestCases.
 */
public interface cacheManager1TestCaseConstants {
	/*
	 * Used to indicate the resource as base type.
	 */
	public static final byte LINK_TYPE_BASE = 0;

	/*
	 * Used to indicate the resource LinkType as SD.
	 */
	public static final byte LINK_TYPE_SD = 1;

	/*
	 * Constant for image binary file.
	 */
	public static final String IMAGE_FILE = "cacheManager1/images.bin";

	/*
	 * List of cached resource IDs which fills the complete cache(Cache size is
	 * 2MB).
	 */
	public static final int[] RESOURCE_IDS = new int[] { 1660, 1800 };
	/*
	 * Constant for cached resource ID.
	 */
	public static final int cached_RESOURCE_ID = RESOURCE_IDS[0];

	/*
	 * Constant for not-cached resource ID.
	 */
	public static final int not_Cached_RESOURCE_ID = 1802;

	/*
	 * Constant for extra cached resource ID to make Cache overflow.
	 */
	public static final int MORE_RESOURCE_ID = 1801;

}
