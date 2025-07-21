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
 *  File Name           :  ResourceManagerTestCase2.java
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
 * Load and retrieval of a image resource from ResourcePool.
 */
public class ResourceManagerTestCase2 extends TestCase
{
	private ResourceManager resourceManager = null ;
	
	public boolean init(String sequenceId, TestCaseParam param)
	{
		TestLog.debug("Entering [ResourceManagerTestCase2] [init()]");
		
		try
		{
			resourceManager = ResourceManager.getInstance();

			TestLog.debug(" [ResourceManagerTestCase2] [init()] Setting the Link type to SD ");
			resourceManager.setLinkType(ResourceManagerSuite.LINK_TYPE_SD);

			TestLog.debug(" [ResourceManagerTestCase2] [init()] Freeing the Resource Pool for Images ");
			resourceManager.free(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.LINK_TYPE_BASE);

			TestLog.debug(" [ResourceManagerTestCase2] [init()] Loading the images to the ResourcePool ");
			resourceManager.loadFlashResource(ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.BASE_IMAGE_FILE, ResourceManagerSuite.LINK_TYPE_BASE);
			
		}
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase2][init()] Exception Caught: ResourcePoolException, " + e.getMessage());
			return false;
		}
		return true;
	}
	
	public void execute()
	{
		TestLog.debug("Entering [ResourceManagerTestCase2] [execute()]");
		
		try
		{
			TestLog
					.debug(" [ResourceManagerTestCase2] [execute()] Retrieving the resource with resourceID "
							+ ResourceManagerSuite.RESOURCE_ID + " from ResourcePool ");
			byte[] resource = resourceManager.getResource(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES, 
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH, 
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, 
					ResourceManagerSuite.RESOURCE_ID, ResourceManagerSuite.LINK_TYPE_BASE);
			
			TestLog.debug(" [ResourceManagerTestCase2] [execute()] ResourceLength = " + resource.length);
			
			if (resource != null && resource.length > 0) 
			{
				setResult(PASS);
			}
			else
			{
				TestLog
				.debug(" [ResourceManagerTestCase2] [execute()] Resource with resourceID "
						+ ResourceManagerSuite.RESOURCE_ID + " doesn't contain any data ");
				setResult(FAIL);
			}
		}
		catch (ResourcePoolException e)
		{
			TestLog.debug(" [ResourceManagerTestCase2][execute()] Exception Caught: ResourcePoolException, " + e.getMessage());
			setResult(FAIL);
		} 
	}

	public void unInit()
	{
		TestLog.debug("Entering [ResourceManagerTestCase2] [unInit()]");
		
		TestLog.debug(" [ResourceManagerTestCase2] [unInit()] Freeing the Resource Pool for Images ");
		try
		{
			resourceManager.free(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.LINK_TYPE_BASE);
		}
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase2][unInit()] Exception Caught: ResourcePoolException, " + e.getMessage());
			setResult(FAIL);
		}
		resourceManager = null ;
	}
}
