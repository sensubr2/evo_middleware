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
 *  File Name           :  CacheManagerTestCase12.java
 *  Author              :  kalaivanimp
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.CacheManager;

import com.nds.core.daVinci.Canvas;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.ResPool.ResourceManager;
import com.nds.epg.ResPool.ResourcePoolConstants;
import com.nds.epg.ResPool.ResourcePoolException;

/**
 * Fill the cache completely and go on adding item, when canvas references are
 * no longer used.
 */
public class CacheManagerTestCase12 extends TestCase implements
		CacheManagerTestCaseConstants {
	private ResourceManager resourceManager = null;

	private int result = PASS;

	

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(" Entering [CacheManagerTestCase12] [init()]");

		try {
			resourceManager = ResourceManager.getInstance();

			TestLog
					.debug(" [CacheManagerTestCase12] [init()] Setting the Link type to SD ");
			resourceManager.setLinkType(LINK_TYPE_SD);

			TestLog
					.debug(" [CacheManagerTestCase12] [init()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);

			TestLog.debug("removing the garbage collection:");
			System.gc();

			TestLog
					.debug(" [CacheManagerTestCase12] [init()] Loading the images to the ResourcePool ");
			resourceManager.loadFlashResource(
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, IMAGE_FILE,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase12][init()] Exception Caught: ResourcePoolException ");
			return false;
		}
		return true;
	}

	public void execute() {
		TestLog.debug(" Entering [CacheManagerTestCase12] [execute()]");

		TestLog
				.debug(" [CacheManagerTestCase12] [execute()] Filling the complete Cache by creating the Canvas with resourceIDs ");
		for (int i = 0; i < RESOURCE_IDS.length; i++) {
			createCanvas(RESOURCE_IDS, i);
		}

		TestLog
				.debug(" [CacheManagerTestCase12] [execute()] Adding the item to the completely filled Cache "
						+ "by creating the Canvas with new resourceIDs ");
		for (int i = 0; i < MORE_RESOURCE_IDS.length; i++) {
			createCanvas(MORE_RESOURCE_IDS, i);
		}

		setResult(result);
	}

	private void createCanvas(int[] resourceIDs, int i) {
		try {
			 new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					resourceIDs[i]);
		} catch (NullPointerException e) {
			TestLog
					.debug(" [CacheManagerTestCase12][execute()] Exception Caught: NullPointerException, Resource data is null. Reason: ResourceID "
							+ resourceIDs[i]
							+ " does not exists in the ResourcePool ");
			result = FAIL;
		} catch (Exception e) {
			TestLog
					.debug(" [CacheManagerTestCase12][execute()] Exception Caught: Exception ");
			result = FAIL;
		} catch (Error e) {
			TestLog
					.debug(" [CacheManagerTestCase12][execute()] OutOfMemoryError, Reason : Cache is Full ");
			result = FAIL;
		}
	}

	public void unInit() {
		TestLog.debug(" Entering [CacheManagerTestCase12] [unInit()]");

		try {
			TestLog
					.debug(" [CacheManagerTestCase12] [unInit()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);
			System.gc();
		} catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase12][unInit()] Exception Caught: ResourcePoolException ");
			setResult(FAIL);
		} catch (Exception e) {
			TestLog
					.debug(" [CacheManagerTestCase12][unInit()] Exception Caught: Exception ");
			setResult(FAIL);
		}
		resourceManager = null;

	}
}
