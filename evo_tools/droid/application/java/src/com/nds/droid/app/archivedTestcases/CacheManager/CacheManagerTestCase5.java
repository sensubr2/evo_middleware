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
 *  File Name           :  CacheManagerTestCase5.java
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
 * Continuously fill the cache till complete usage, the cache will start
 * deleting the item. Fetch the deleted item and items in cache.
 */
public class CacheManagerTestCase5 extends TestCase implements
		CacheManagerTestCaseConstants {
	private ResourceManager resourceManager = null;

	private Canvas[] canvas = new Canvas[RESOURCE_IDS.length];

	private Canvas[] canvas2 = new Canvas[3];

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(" Entering [CacheManagerTestCase5] [init()]");

		try {
			resourceManager = ResourceManager.getInstance();

			TestLog
					.debug(" [CacheManagerTestCase5] [init()] Setting the Link type to SD ");
			resourceManager.setLinkType(LINK_TYPE_SD);

			TestLog
					.debug(" [CacheManagerTestCase5] [init()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);

			TestLog.debug("removing the garbage collection:");
			System.gc();

			TestLog
					.debug(" [CacheManagerTestCase5] [init()] Loading the images to the ResourcePool ");
			resourceManager.loadFlashResource(
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, IMAGE_FILE,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase5][init()] Exception Caught: ResourcePoolException ");
			return false;
		}
		return true;
	}

	public void execute() {
		TestLog.debug(" Entering [CacheManagerTestCase5] [execute()]");

		TestLog
				.debug(" [CacheManagerTestCase5] [execute()] Filling the complete cache by creating the canvas with resourceIDs ");

		for (int i = 0; i < RESOURCE_IDS.length; i++) {
			createCanvas(RESOURCE_IDS, i);
		}

		TestLog
				.debug(" [CacheManagerTestCase5] [execute()] Disposing the complete canvas ");
		for (int i = 0; i < RESOURCE_IDS.length; i++) {
			if (canvas[i] != null) {
				canvas[i].dispose();
				canvas[i] = null;
			}
		}

		int i = 0;
		TestLog
				.debug(" [CacheManagerTestCase5] [execute()] Adding more resource to the completely filled cache ");
		createNextCanvas(MORE_RESOURCE_IDS, i);

		TestLog
				.debug(" [CacheManagerTestCase5] [execute()] Fetching the deleted resource from cache "
						+ "by creating the canvas with the removed resourceID. Here LRU technique is taken into cosideration ");

		long currentTime_beforeFetchingDeletedItem = System.currentTimeMillis();

		createNextCanvas(RESOURCE_IDS, ++i);

		long currenttime_afterFetchingDeletedItem = System.currentTimeMillis();

		long timeTakenToFetchDeletedItem = currenttime_afterFetchingDeletedItem
				- currentTime_beforeFetchingDeletedItem;
		TestLog
				.debug(" [CacheManagerTestCase5] [execute()] Time taken to fetch deleted Item = "
						+ timeTakenToFetchDeletedItem);

		TestLog
				.debug(" [CacheManagerTestCase5] [execute()] Fetching the resource already present in cache "
						+ "by creating the canvas with the existing resourceID from cache ");

		long currentTime_beforeFetchingCachedItem = System.currentTimeMillis();

		createNextCanvas(MORE_RESOURCE_IDS, ++i);

		long currentTime_afterFetchingCachedItem = System.currentTimeMillis();

		long timeTakenToFetchCachedItem = currentTime_afterFetchingCachedItem
				- currentTime_beforeFetchingCachedItem;
		TestLog
				.debug(" [CacheManagerTestCase5] [execute()] Time taken to fetch cached Item = "
						+ timeTakenToFetchCachedItem);

		if (timeTakenToFetchCachedItem <= timeTakenToFetchDeletedItem
				&& timeTakenToFetchCachedItem < 1)
			setResult(PASS);
		else {
			TestLog
					.debug(" [CacheManagerTestCase5] [execute()] Time taken to fetch cached Item is greater than the time taken to fetch deleted item");
			setResult(FAIL);
		}
	}

	private void createCanvas(int[] resourceIDs, int i) {
		try {
			canvas[i] = new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					resourceIDs[i]);
		} catch (NullPointerException e) {
			TestLog
					.debug(" [CacheManagerTestCase5][execute()] Exception Caught: NullPointerException, Resource data is null. Reason: ResourceID "
							+ resourceIDs[i]
							+ " does not exists in the ResourcePool ");
			setResult(FAIL);
		} catch (Exception e) {
			TestLog
					.debug(" [CacheManagerTestCase5][execute()] Exception Caught: Exception ");
			setResult(FAIL);
		} catch (Error e) {
			TestLog
					.debug(" [CacheManagerTestCase5][execute()] OutOfMemoryError, Reason : Cache is Full ");
			setResult(FAIL);
		}
	}

	private void createNextCanvas(int[] resourceIDs, int i) {
		try {
			canvas2[i] = new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					resourceIDs[0]);
		} catch (NullPointerException e) {
			TestLog
					.debug(" [CacheManagerTestCase5][execute()] Exception Caught: NullPointerException, Resource data is null. Reason: ResourceID "
							+ resourceIDs[i]
							+ " does not exists in the ResourcePool ");
			setResult(FAIL);
		} catch (Exception e) {
			TestLog
					.debug(" [CacheManagerTestCase5][execute()] Exception Caught: Exception ");
			setResult(FAIL);
		} catch (Error e) {
			TestLog
					.debug(" [CacheManagerTestCase5][execute()] Error: OutOfMemoryError ");
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug(" Entering [CacheManagerTestCase5] [unInit()]");

		TestLog
				.debug(" [CacheManagerTestCase5] [unInit()] Disposing the newly created Canvases ");
		if (canvas2 != null) {
			for (int i = 0; i < canvas2.length; i++) {
				if (canvas2[i] != null) {
					canvas2[i].dispose();
					canvas2[i] = null;
				}
			}
			canvas2 = null;
		}

		try {
			TestLog
					.debug(" [CacheManagerTestCase5] [unInit()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase5][unInit()] Exception Caught: ResourcePoolException ");
			setResult(FAIL);
		}
		resourceManager = null;
	}
}
