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
 *  File Name           :  CacheManagerTestCase3.java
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
 * Clear complete cache.
 */
public class CacheManagerTestCase3 extends TestCase implements
		CacheManagerTestCaseConstants {
	private ResourceManager resourceManager = null;

	private Canvas[] canvas = new Canvas[2];

	private int result = PASS;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(" Entering [CacheManagerTestCase3] [init()]");

		try {
			resourceManager = ResourceManager.getInstance();

			TestLog
					.debug(" [CacheManagerTestCase3] [init()] Setting the Link type to SD ");
			resourceManager.setLinkType(LINK_TYPE_SD);

			TestLog
					.debug(" [CacheManagerTestCase3] [init()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);

			TestLog.debug("removing the garbage collection:");
			System.gc();

			TestLog
					.debug(" [CacheManagerTestCase3] [init()] Loading the images to the ResourcePool ");
			resourceManager.loadFlashResource(
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, IMAGE_FILE,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase3][init()] Exception Caught: ResourcePoolException ");
			return false;
		}
		return true;
	}

	public void execute() {
		TestLog.debug(" Entering [CacheManagerTestCase3] [execute()]");

		int i = 0;
		TestLog
				.debug(" [CacheManagerTestCase3] [execute()] Creating the Canvas with resourceID and which will load the resource into the Cache");
		createCanvas(i);

		TestLog
				.debug(" [CacheManagerTestCase3] [execute()] Disposing the created canvas ");
		if (canvas[i] != null) {
			canvas[i].dispose();
			canvas[i] = null;
		}

		try {
			TestLog
					.debug(" [CacheManagerTestCase3] [init()] Freeing and loading the images to the ResourcePool ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);

			resourceManager.loadFlashResource(
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, IMAGE_FILE,
					LINK_TYPE_BASE);
		}

		catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase3][execute()] Exception Caught: ResourcePoolException ");
			result = FAIL;
		}

		TestLog
				.debug(" [CacheManagerTestCase3] [execute()] Creating the Canvas after reloading the ResourcePool ");
		createCanvas(++i);

		setResult(result);
	}

	private void createCanvas(int i) {
		try {
			canvas[i] = new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, RESOURCE_ID);
		} catch (NullPointerException e) {
			TestLog
					.debug(" [CacheManagerTestCase3][execute()] Exception Caught: NullPointerException, Resource data is null. Reason: ResourceID "
							+ RESOURCE_ID
							+ " does not exists in the ResourcePool ");
			result = FAIL;
		} catch (Exception e) {
			TestLog
					.debug(" [CacheManagerTestCase3][execute()] Exception Caught: Exception ");
			result = FAIL;
		} catch (Error e) {
			TestLog
					.debug(" [CacheManagerTestCase3][execute()] OutOfMemoryError, Reason : Cache is Full ");
			result = FAIL;
		}
	}

	public void unInit() {
		TestLog.debug(" Entering [CacheManagerTestCase3] [unInit()]");

		TestLog
				.debug(" [CacheManagerTestCase3] [unInit()] Disposing the created Canvases ");
		if (canvas != null) {
			for (int i = 0; i < canvas.length; i++) {
				if (canvas[i] != null) {
					canvas[i].dispose();
					canvas[i] = null;
				}
			}
		}

		try {
			TestLog
					.debug(" [CacheManagerTestCase3] [unInit()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase3][unInit()] Exception Caught: ResourcePoolException ");
			setResult(FAIL);
		}
		resourceManager = null;
	}
}
