/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   AsyncImageDecoder
 *  File Name               :   AsyncImageDecoderConstants.java
 *  Author                  :   Vijayra
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AsyncImageDecoder;

/**
 * Constants for the AsyncImageDecoder resourcePool TestCases.
 */
public interface AsyncImageDecoderConstants {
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
	public static final String ASYNCIMAGEDECODER_IMAGE_FILE = "AsyncImageDecoder/images.bin";

	/*
	 * List of resource IDs
	 */
	public static final int[] ASYNCIMAGEDECODER_RESOURCE_IDS = new int[] {
			1660, 1800, 1801, 1802, 1812, 1826, 1827, 1828, 1829, 1831 };

	public static final int[] ASYNCIMAGEDECODER_TWO_RESOURCE_IDS = new int[] {
			1660, 1826 };
	/*
	 * Constant for asyncImageDecoder resource ID.
	 */
	public static final int ASYNCIMAGEDECODER_RESOURCE_ID = ASYNCIMAGEDECODER_RESOURCE_IDS[0];

	/*
	 * Constant for not-asyncImageDecoder resource ID.
	 */
	public static final int NOT_ASYNCIMAGEDECODER_RESOURCE_ID = 1000;
	
	/*
	 * Constant for Time stall in milliseconds.
	 */
	public static final int WAIT_TIME = 2000;
}
