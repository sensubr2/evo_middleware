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
 *  File Name           :  ResourceManagerTestCase3.java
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
 * Check the number of image resources in ResourcePool.
 */
public class ResourceManagerTestCase3 extends TestCase
{
	private ResourceManager resourceManager = null ;
	
	private int result = FAIL;
	
	public boolean init(String sequenceId, TestCaseParam param)
	{
		TestLog.debug("Entering [ResourceManagerTestCase3] [init()]");
		
		try
		{
			resourceManager = ResourceManager.getInstance();

			TestLog.debug(" [ResourceManagerTestCase3] [init()] Setting the Link type to SD ");
			resourceManager.setLinkType(ResourceManagerSuite.LINK_TYPE_SD);

			TestLog.debug(" [ResourceManagerTestCase3] [init()] Freeing the Resource Pool for Images ");
			resourceManager.free(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.LINK_TYPE_BASE);

			TestLog.debug(" [ResourceManagerTestCase3] [init()] Loading the images to the ResourcePool ");
			resourceManager.loadFlashResource(ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.BASE_IMAGE_FILE, ResourceManagerSuite.LINK_TYPE_BASE);
		}
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase3][init()] Exception Caught: ResourcePoolException, " + e.getMessage());
			return false;
		}
		return true;
	}
	
	public void execute()
	{
		TestLog.debug("Entering [ResourceManagerTestCase3] [execute()]");
		
		try
		{
			TestLog
					.debug(" [ResourceManagerTestCase3] [execute()] Retrieving all the resources from ResourcePool ");
			byte[] resource = resourceManager.getResource(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES, 
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH, 
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, 
					ResourcePoolConstants.RESOURCE_ID_ALL_IMAGES, ResourceManagerSuite.LINK_TYPE_BASE);
			
			int i = 0;
			if (resource.length > 0) 
			{
				int resourceID = ((resource[i++] & 0xff) << 24);
		        resourceID |= ((resource[i++] & 0xff) << 16);
		        resourceID |= ((resource[i++] & 0xff) << 8);
		        resourceID |= (resource[i++] & 0xff);
		        
		        if(resourceID == ResourceManagerSuite.TOTAL_IMAGES)
		        	result = PASS;
		        else
		        	TestLog.debug("Expected total number of image resources are " + ResourceManagerSuite.TOTAL_IMAGES + " but was " + resourceID);
		        
			}
			setResult(result);
		}
		catch (ResourcePoolException e)
		{
			TestLog.debug(" [ResourceManagerTestCase3][execute()] Exception Caught: ResourcePoolException, " + e.getMessage());
			setResult(FAIL);
		} 
	}

	public void unInit()
	{
		TestLog.debug("Entering [ResourceManagerTestCase3] [unInit()]");
		
		TestLog.debug(" [ResourceManagerTestCase3] [unInit()] Freeing the Resource Pool for Images ");
		try
		{
			resourceManager.free(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.LINK_TYPE_BASE);
		}
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase3][unInit()] Exception Caught: ResourcePoolException, " + e.getMessage());
			setResult(FAIL);
		}
		resourceManager = null ;
	}
}
