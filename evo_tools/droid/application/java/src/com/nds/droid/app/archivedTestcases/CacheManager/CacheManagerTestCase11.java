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
 *  File Name           :  CacheManagerTestCase11.java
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
 * Load 2 canvases into cache and mark one as disposable. When cache is full,
 * only disposable canvas resource should be removed.
 */
public class CacheManagerTestCase11 extends TestCase implements
		CacheManagerTestCaseConstants {
	private ResourceManager resourceManager = null;

	private Canvas canvas[] = new Canvas[RESOURCE_IDS.length];

	private Canvas secondCanvas = null;

	private int result = PASS;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(" Entering [CacheManagerTestCase11] [init()]");

		try {
			resourceManager = ResourceManager.getInstance();

			TestLog
					.debug(" [CacheManagerTestCase11] [init()] Setting the Link type to SD ");
			resourceManager.setLinkType(LINK_TYPE_SD);

			TestLog
					.debug(" [CacheManagerTestCase11] [init()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);

			TestLog.debug("removing the garbage collection:");
			System.gc();

			TestLog
					.debug(" [CacheManagerTestCase11] [init()] Loading the images to the ResourcePool ");
			resourceManager.loadFlashResource(
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, IMAGE_FILE,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase11][init()] Exception Caught: ResourcePoolException ");
			return false;
		}
		return true;

	}

	public void execute() {
		TestLog.debug(" Entering [CacheManagerTestCase11] [execute()]");

		TestLog
				.debug(" [CacheManagerTestCase11] [execute()] Creating the Canvas with resourceID and which will load the resource into the Cache");
		createCanvas(0);

		TestLog
				.debug(" [CacheManagerTestCase11] [execute()] Creating the second Canvas with another resourceID and which will load the resource into the Cache");
		createSecondCanvas();

		TestLog
				.debug(" [CacheManagerTestCase11] [execute()] Disposing the created secondCanvas ");
		if (secondCanvas != null) {
			secondCanvas.dispose();
			secondCanvas = null;
		}

		TestLog
				.debug(" [CacheManagerTestCase11] [execute()] Filling the complete cache by creating the canvas with resourceIDs ");

		// i is 1 since resource[0] is loaded already.
		for (int i = 1; i < RESOURCE_IDS.length; i++) {
			createCanvas(i);
		}

		setResult(result);
	}

	private void createCanvas(int i) {
		try {
			canvas[i] = new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					RESOURCE_IDS[i]);
		} catch (NullPointerException e) {
			TestLog
					.debug(" [CacheManagerTestCase11][execute()] Exception Caught: NullPointerException, Resource data is null. Reason: ResourceID "
							+ RESOURCE_IDS[i]
							+ " does not exists in the ResourcePool ");
			result = FAIL;
		} catch (Exception e) {
			TestLog
					.debug(" [CacheManagerTestCase11][execute()] Exception Caught: Exception ");
			result = FAIL;
		} catch (Error e) {
			TestLog
					.debug(" [CacheManagerTestCase11][execute()] OutOfMemoryError, Reason : Cache is Full ");
			result = FAIL;
		}
	}

	private void createSecondCanvas() {
		try {
			secondCanvas = new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					MORE_RESOURCE_IDS[0]);
		} catch (NullPointerException e) {
			TestLog
					.debug(" [CacheManagerTestCase11][execute()] Exception Caught: NullPointerException, Resource data is null. Reason: ResourceID "
							+ MORE_RESOURCE_IDS[0]
							+ " does not exists in the ResourcePool ");
			result = FAIL;
		} catch (Exception e) {
			TestLog
					.debug(" [CacheManagerTestCase11][execute()] Exception Caught: Exception ");
			result = FAIL;
		} catch (Error e) {
			TestLog
					.debug(" [CacheManagerTestCase11][execute()] OutOfMemoryError, Reason : Cache is Full ");
			result = FAIL;
		}
	}

	public void unInit() {
		TestLog.debug(" Entering [CacheManagerTestCase11] [unInit()]");

		TestLog
				.debug(" [CacheManagerTestCase11] [unInit()] Disposing the created canvases ");
		for (int i = 0; i < canvas.length; i++) {
			if (canvas[i] != null) {
				canvas[i].dispose();
				canvas[i] = null;
			}
		}

		try {
			TestLog
					.debug(" [CacheManagerTestCase11] [unInit()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase11][unInit()] Exception Caught: ResourcePoolException ");
			setResult(FAIL);
		}

		resourceManager = null;
	}
}
