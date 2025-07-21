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
 *  File Name           :  CacheManagerTestCase4.java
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
 * Load cache with invalid data.
 */
public class CacheManagerTestCase4 extends TestCase implements
		CacheManagerTestCaseConstants {
	private ResourceManager resourceManager = null;

	private Canvas canvas = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(" Entering [CacheManagerTestCase4] [init()]");

		try {
			resourceManager = ResourceManager.getInstance();

			TestLog
					.debug(" [CacheManagerTestCase4] [init()] Setting the Link type to SD ");
			resourceManager.setLinkType(LINK_TYPE_SD);

			TestLog
					.debug(" [CacheManagerTestCase4] [init()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);

			TestLog.debug("removing the garbage collection:");
			System.gc();

			TestLog
					.debug(" [CacheManagerTestCase4] [init()] Loading the images to the ResourcePool ");
			resourceManager.loadFlashResource(
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, IMAGE_FILE,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase4][init()] Exception Caught: ResourcePoolException ");
			return false;
		}
		return true;
	}

	public void execute() {
		TestLog.debug(" Entering [CacheManagerTestCase4] [execute()]");

		TestLog
				.debug(" [CacheManagerTestCase4] [execute()] Creating the Canvas with invalid resourceID "
						+ INVALID_RESOURCE_ID);
		try {
			canvas = new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					INVALID_RESOURCE_ID);

			TestLog
					.debug(" [CacheManagerTestCase4][execute()] Expected NullPointerException due to invalid resourceID:"
							+ INVALID_RESOURCE_ID
							+ " but this exception is not thrown ");
			setResult(FAIL);
		} catch (NullPointerException e) {
			TestLog
					.info(" [CacheManagerTestCase4][execute()] Exception Caught: NullPointerException, Resource data is null. Reason: ResourceID "
							+ INVALID_RESOURCE_ID
							+ " does not exists in the ResourcePool ");
			setResult(PASS);
		} catch (Exception e) {
			TestLog
					.debug(" [CacheManagerTestCase4][execute()] Exception Caught: Exception ");
			setResult(FAIL);
		} catch (Error e) {
			TestLog
					.debug(" [CacheManagerTestCase4][execute()] OutOfMemoryError, Reason : Cache is Full ");
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug(" Entering [CacheManagerTestCase4] [unInit()]");

		TestLog
				.debug(" [CacheManagerTestCase4] [unInit()] Disposing the created Canvas ");
		if (canvas != null) {
			canvas.dispose();
			canvas = null;
		}

		try {
			TestLog
					.debug(" [CacheManagerTestCase4] [unInit()] Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog
					.debug(" [CacheManagerTestCase4][unInit()] Exception Caught: ResourcePoolException ");
			setResult(FAIL);
		}
		resourceManager = null;
	}
}
