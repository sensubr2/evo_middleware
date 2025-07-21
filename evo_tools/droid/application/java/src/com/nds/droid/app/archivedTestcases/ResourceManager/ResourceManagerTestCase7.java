/* ***************************************************************************
 *  Created on Aug 24, 2010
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
 *  Task/Module Name    :  ResourceManager
 *  File Name           :  ResourceManagerTestCase7.java
 *  Author              :  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ResourceManager;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.ResPool.ResourceManager;
import com.nds.epg.ResPool.ResourcePoolConstants;
import com.nds.epg.ResPool.ResourcePoolException;

/**
 * Verify file and serial version of the resources.
 */
public class ResourceManagerTestCase7 extends TestCase
{
	private ResourceManager resourceManager = null ;
	
	public boolean init(String sequenceId, TestCaseParam param)
	{
		TestLog.debug("Entering [ResourceManagerTestCase7] [init()]");
		
		try
		{
			resourceManager = ResourceManager.getInstance();

			TestLog.debug(" [ResourceManagerTestCase7] [init()] Setting the Link type to SD ");
			resourceManager.setLinkType(ResourceManagerSuite.LINK_TYPE_SD);

			TestLog.debug(" [ResourceManagerTestCase7] [init()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					ResourceManagerSuite.LINK_TYPE_BASE);

			TestLog.debug(" [ResourceManagerTestCase7] [init()] Loading the base images to the ResourcePool ");
			resourceManager.loadFlashResource(ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.BASE_IMAGE_FILE, ResourceManagerSuite.LINK_TYPE_BASE);
		}
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase7] [init()] Exception Caught: ResourcePoolException ");
			return false;
		}
		return true;
	}
	
	public void execute()
	{
		TestLog.debug("Entering [ResourceManagerTestCase7] [execute()]");
		
		try 
		{
			int fileVersion = resourceManager.getVersion(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES, ResourcePoolConstants.VERSION_TYPE_FILE, ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES);
			int serialVersion = resourceManager.getVersion(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES, ResourcePoolConstants.VERSION_TYPE_SERIAL, ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES);
			TestLog.debug("Version = " + fileVersion);
			TestLog.debug("Version2 = " + serialVersion);
			
			if(fileVersion == ResourceManagerSuite.IMAGEFILE_VERSION && serialVersion == ResourceManagerSuite.IMAGEFILE_SERIAL_VERSION)
			{
				setResult(PASS);
			}
			else
			{
				TestLog
						.debug(" [ResourceManagerTestCase7] [execute()] Expected FileVersion and SerialVsersion are "
								+ ResourceManagerSuite.IMAGEFILE_VERSION + " and " + ResourceManagerSuite.IMAGEFILE_SERIAL_VERSION + " but was " + fileVersion + " and " + serialVersion);
				setResult(FAIL);
			}
		} 
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase7] [execute()] Exception Caught: ResourcePoolException," + e.getMessage());
		}
	}

	public void unInit()
	{
		TestLog.debug("Entering [ResourceManagerTestCase7] [unInit()]");
		
		try
		{
			TestLog.debug(" [ResourceManagerTestCase7] [unInit()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					ResourceManagerSuite.LINK_TYPE_BASE); 
		}
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase7] [unInit()] Exception Caught: ResourcePoolException ");
			setResult(FAIL);
		}
		resourceManager = null ;
	}
}
