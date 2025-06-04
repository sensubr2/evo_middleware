/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  ResourceManager
 *  File Name           	:  ResourceManagerSuite.java
 *  Author              	:  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ResourceManager;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*
 * ResourceManager Suite.
 */
public class ResourceManagerSuite extends Suite
{
	public TestCaseParam testCaseParam = null;
	
	/*
	 * Used to indicate the resource as base type.
	 */
	public static final byte LINK_TYPE_BASE = 0;
	
	/*
	 * Used to indicate the resource as SD link type. 
	 */
	public static final byte LINK_TYPE_SD = 1;
	
	/*
	 * Used to indicate the resource as HD link type. 
	 */
	public static final byte LINK_TYPE_HD = 2;
	
	/*
	 * Constant for Total number of images in Base Binaries.
	 */
	public static int TOTAL_IMAGES;
	
	/*
	 * Constant for Total number of Cached images in Base Binaries.
	 */
	public static int TOTAL_CACHED_BASE_IMAGES;
	
	/*
	 * Constant for Total number of Cached images in DU Binaries.
	 */
	public static int TOTAL_CACHED_DU_IMAGES;
	
	/*
	 * Constant for base image binary file.
	 */
	public static String BASE_IMAGE_FILE;
	
	/*
	 * Constant for DU image binary file.
	 */
	public static String DU_IMAGE_FILE;
	
	/*
	 * Constant for invalid resource ID.
	 */
	public static int INVALID_RESOURCE_ID; 
	
	/*
	 * Constant for Resource ID.
	 */
	public static int RESOURCE_ID;
	
	/*
	 * Constant for File Version.
	 */
	public static int IMAGEFILE_VERSION;
	
	/*
	 * Constant for File Serial Version.
	 */
	public static int IMAGEFILE_SERIAL_VERSION;
	
	public void init(TestCaseParam param)
	{
		this.testCaseParam = param;
		try
		{
			TOTAL_IMAGES = ParameterExtractor.getIntParamValue(testCaseParam, "TOTAL_IMAGES");
			TOTAL_CACHED_BASE_IMAGES = ParameterExtractor.getIntParamValue(testCaseParam, "TOTAL_CACHED_BASE_IMAGES");
			TOTAL_CACHED_DU_IMAGES = ParameterExtractor.getIntParamValue(testCaseParam, "TOTAL_CACHED_DU_IMAGES");
			RESOURCE_ID = ParameterExtractor.getIntParamValue(testCaseParam, "RESOURCE_ID");
			INVALID_RESOURCE_ID = ParameterExtractor.getIntParamValue(testCaseParam, "INVALID_RESOURCE_ID");
			IMAGEFILE_VERSION = ParameterExtractor.getIntParamValue(testCaseParam, "IMAGEFILE_VERSION");
			IMAGEFILE_SERIAL_VERSION = ParameterExtractor.getIntParamValue(testCaseParam, "IMAGEFILE_SERIAL_VERSION");
			
			BASE_IMAGE_FILE = ParameterExtractor.getStringParamValue(testCaseParam, "BASE_IMAGE_FILE");
			DU_IMAGE_FILE = ParameterExtractor.getStringParamValue(testCaseParam, "DU_IMAGE_FILE");
			
		}
		catch (IllegalArgumentException e) 
		{
		    TestLog.debug(" [ResourceManagerSuite][init()] Exception Caught:IllegalArgumentException ");
		}
	}

	public void unInit()
	{
		
	}
}
