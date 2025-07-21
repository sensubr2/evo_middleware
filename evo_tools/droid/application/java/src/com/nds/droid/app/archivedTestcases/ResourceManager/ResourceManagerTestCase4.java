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
 *  File Name           :  ResourceManagerTestCase4.java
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
 * Retrieval of resource from ResourcePool with invalid resourceID.
 */
public class ResourceManagerTestCase4 extends TestCase
{
	private ResourceManager resourceManager = null ;
	
	public boolean init(String sequenceId, TestCaseParam param)
	{
		TestLog.debug("Entering [ResourceManagerTestCase4] [init()]");
		
		try
		{
			resourceManager = ResourceManager.getInstance();

			TestLog.debug(" [ResourceManagerTestCase4] [init()] Setting the Link type to SD ");
			resourceManager.setLinkType(ResourceManagerSuite.LINK_TYPE_SD);

			TestLog.debug(" [ResourceManagerTestCase4] [init()] Freeing the Resource Pool for Images ");
			resourceManager.free(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.LINK_TYPE_BASE);

			TestLog.debug(" [ResourceManagerTestCase4] [init()] Loading the images to the ResourcePool ");
			resourceManager.loadFlashResource(ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.BASE_IMAGE_FILE, ResourceManagerSuite.LINK_TYPE_BASE);
		}
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase4][init()] Exception Caught: ResourcePoolException, " + e.getMessage());
			return false;
		}
		return true;
	}
	
	public void execute()
	{
		TestLog.debug("Entering [ResourceManagerTestCase4] [execute()]");
		
		try
		{
			TestLog
			.debug(" [ResourceManagerTestCase4] [execute()] Retrieving the resource with invalid resourceID "
					+ ResourceManagerSuite.INVALID_RESOURCE_ID + " from ResourcePool ");
			resourceManager.getResource(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					ResourceManagerSuite.INVALID_RESOURCE_ID, ResourceManagerSuite.LINK_TYPE_BASE);
			
			TestLog.debug(" [ResourceManagerTestCase4][execute()] Expected the ResourcePoolException to be thrown but was not thrown ");
			setResult(FAIL);
		}
		catch (ResourcePoolException e)
		{
			TestLog.debug(" [ResourceManagerTestCase4][execute()] Exception Caught: ResourcePoolException, " + e.getMessage());
			setResult(PASS);
		} 
	}

	public void unInit()
	{
		TestLog.debug("Entering [ResourceManagerTestCase4] [unInit()]");
		
		TestLog.debug(" [ResourceManagerTestCase4] [unInit()] Freeing the Resource Pool for Images ");
		try
		{
			resourceManager.free(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, ResourceManagerSuite.LINK_TYPE_BASE);
		}
		catch (ResourcePoolException e) 
		{
			TestLog.debug(" [ResourceManagerTestCase4][unInit()] Exception Caught: ResourcePoolException, " + e.getMessage());
			setResult(FAIL);
		}
		resourceManager = null ;
	}
}
