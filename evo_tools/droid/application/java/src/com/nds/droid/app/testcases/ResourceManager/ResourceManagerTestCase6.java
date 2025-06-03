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
 *  File Name           :  ResourceManagerTestCase6.java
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
import com.nds.epg.appbase.InvalidParameterException;

/**
 * Check the number of Cached DU image resources in ResourcePool.
 */
public class ResourceManagerTestCase6 extends TestCase
{
	private ResourceManager resourceManager = null ;
	
	private int result = FAIL ;
	
	public boolean init(String sequenceId, TestCaseParam param)
	{
		TestLog.debug("Entering [ResourceManagerTestCase6] [init()]");
		
		try
		{
			resourceManager = ResourceManager.getInstance();

			TestLog.debug(" [ResourceManagerTestCase6] [init()] Setting the Link type to SD ");
			resourceManager.setLinkType(ResourceManagerSuite.LINK_TYPE_SD);

			TestLog.debug(" [ResourceManagerTestCase6] [init()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					ResourceManagerSuite.LINK_TYPE_BASE);

			TestLog.debug(" [ResourceManagerTestCase6] [init()] Loading the base images to the ResourcePool ");
			resourceManager.loadFlashResource(ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.BASE_IMAGE_FILE, ResourceManagerSuite.LINK_TYPE_BASE);
		}
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase6] [init()] Exception Caught: ResourcePoolException ");
			return false;
		}
		return true;
	}
	
	public void execute()
	{
		TestLog.debug("Entering [ResourceManagerTestCase6] [execute()]");
		
		try 
		{
			TestLog.debug(" [ResourceManagerTestCase6] [execute()] Loading the DU images to the ResourcePool ");
			resourceManager.loadFromPersistentStore(
					ResourcePoolConstants.RESOURCE_TYPE_THEMES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					ResourceManagerSuite.DU_IMAGE_FILE, ResourceManagerSuite.LINK_TYPE_BASE);
			
			TestLog.debug(" [ResourceManagerTestCase6] [execute()] Retrieving the DU image resource from ResourcePool ");
			byte[] resource = resourceManager.getResource(
					ResourcePoolConstants.RESOURCE_TYPE_THEMES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourcePoolConstants.RESOURCE_ID_FULL_DATA,
					ResourceManagerSuite.LINK_TYPE_BASE);
			
			int i = 0;
			if (resource.length > 0) 
			{
				int resourceID = ((resource[i++] & 0xff) << 24);
		        resourceID |= ((resource[i++] & 0xff) << 16);
		        resourceID |= ((resource[i++] & 0xff) << 8);
		        resourceID |= (resource[i++] & 0xff);
		        
		        if(resourceID == ResourceManagerSuite.TOTAL_CACHED_DU_IMAGES)
		        	result = PASS;
		        else
		        	TestLog.debug("Expected total number of cached DU image resources are " + ResourceManagerSuite.TOTAL_CACHED_DU_IMAGES + " but was " + resourceID);
		        
			}
			setResult(result);
		} 
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase6] [execute()] Exception Caught: ResourcePoolException, " + e.getMessage());
			setResult(FAIL);
		} 
		catch (InvalidParameterException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase6][execute()] Exception Caught: InvalidParameterException, " + e.getMessage());
			setResult(FAIL);
		}
	}

	public void unInit()
	{
		TestLog.debug("Entering [ResourceManagerTestCase6] [unInit()]");
		
		try
		{
			TestLog.debug(" [ResourceManagerTestCase6] [unInit()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					ResourceManagerSuite.LINK_TYPE_BASE); 
			
			resourceManager.free(ResourcePoolConstants.RESOURCE_TYPE_THEMES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.LINK_TYPE_BASE);
		}
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase6] [unInit()] Exception Caught: ResourcePoolException ");
			setResult(FAIL);
		}
		resourceManager = null ;
	}
}
