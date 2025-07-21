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
 *  Task/Module Name    :  CacheManager
 *  File Name           :  CacheManagerTestCaseConstants.java
 *  Author              :  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.CacheManager;

/**
 * Constants for the CacheManager TestCases.
 */
public interface CacheManagerTestCaseConstants {
	/*
	 * Used to indicate the resource as base type.
	 */
	public static final byte LINK_TYPE_BASE = 0;

	/*
	 * Used to indicate the resource LinkType as SD.
	 */
	public static final byte LINK_TYPE_SD = 1;

	/*
	 * Used to indicate the resource LinkType as HD.
	 */
	public static final byte LINK_TYPE_HD = 2;

	/*
	 * Constant for image binary file.
	 */
	public static final String IMAGE_FILE = "CacheManager/images.bin";

	/*
	 * Constant for invalid resource ID.
	 */
	public static final int INVALID_RESOURCE_ID = 1000;

	/*
	 * List of resource IDs which fills the complete cache(Cache size is 2MB).
	 */
	public static final int[] RESOURCE_IDS = new int[] { 1660, 1800 };
	/*
	 * Constant for resource ID.
	 */
	public static final int RESOURCE_ID = RESOURCE_IDS[0];

	/*
	 * Constant for extra resource IDs to make Cache overflow.
	 */
	public static final int[] MORE_RESOURCE_IDS = new int[] { 1801 };

}
