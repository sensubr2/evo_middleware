/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   cacheManager1
 *  File Name               :   TestCase3.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.cacheManager1;

import com.nds.core.daVinci.Canvas;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.ResPool.ResourceManager;
import com.nds.epg.ResPool.ResourcePoolConstants;
import com.nds.epg.ResPool.ResourcePoolException;

/* Testcase to add both cache and not-cached item into cache:
 *  Expected behaviour: it should add only the cache item add item into cache.
 */

public class TestCase3 extends TestCase implements
		cacheManager1TestCaseConstants {

	private ResourceManager resourceManager = null;

	private Canvas[] canvas = new Canvas[4];

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("inside init:");

		try {
			resourceManager = ResourceManager.getInstance();

			TestLog.debug("Setting the Link type to SD");
			resourceManager.setLinkType(LINK_TYPE_SD);

			TestLog.debug("Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);

			TestLog.debug("removing the garbage collection:");
			System.gc();

			TestLog.debug("Loading the images to the ResourcePool ");
			resourceManager.loadFlashResource(
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, IMAGE_FILE,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog.debug("Got ResourcePoolException:");
			return false;
		}
		return true;
	}

	public void execute() {
		TestLog.debug("inside Execute:");

		int i = 0;
		TestLog.debug("creating canvas with resourceID which is cached:");
		createCanvas(i, cached_RESOURCE_ID);

		TestLog.debug("creating canvas with resourceID which is not-cached:");
		createCanvas(++i, not_Cached_RESOURCE_ID);

		TestLog
				.debug("creating canvas again using resourseID(cached) which is already used:");

		long currentTime1_before = System.currentTimeMillis();
		createCanvas(++i, cached_RESOURCE_ID);
		long currentTime1_after = System.currentTimeMillis();

		TestLog
				.debug("creating canvas again using resourseID(not-cached) which is already used:");

		long currentTime2_before = System.currentTimeMillis();
		createCanvas(++i, not_Cached_RESOURCE_ID);
		long currentTime2_after = System.currentTimeMillis();
		TestLog.debug("time taken to get cached item:"
				+ (currentTime1_after - currentTime1_before));
		TestLog.debug("time taken to create not-cached item again:"
				+ (currentTime2_after - currentTime2_before));

		if (((currentTime1_after - currentTime1_before) < (currentTime2_after - currentTime2_before))
				&& ((currentTime1_after - currentTime1_before) < 30)) {
			TestLog
					.debug("time taken to create cached canvas is lesser than not-cached:");
			TestLog.debug("not-cached item is not cached: So TestCase Passed:");
			setResult(PASS);
		} else {
			TestLog
					.debug("Time taken to create cached item is more than not-cached item So TestCase Failed:");
			setResult(FAIL);
		}
	}

	private void createCanvas(int i, int resourceID) {
		try {
			canvas[i] = new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, resourceID);
		} catch (NullPointerException e) {
			TestLog
					.debug("Got NullPointerException, Resource data is null. Reason: ResourceID "
							+ resourceID
							+ " does not exists in the ResourcePool ");
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.debug("Got general Exception ");
			setResult(FAIL);
		} catch (Error e) {
			TestLog.debug("Got Error Exception:");
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug(" inside uninit");

		TestLog.debug(" Disposing the created Canvases ");
		if (canvas != null) {
			for (int i = 0; i < canvas.length; i++) {
				TestLog.debug("length:" + canvas.length);
				if (canvas[i] != null) {
					canvas[i].dispose();
					canvas[i] = null;
				}
			}
			canvas = null;
		}

		try {
			TestLog.debug(" Freeing the Resource Pool for Images ");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog.debug("Got ResourcePoolException ");
		}
		resourceManager = null;
	}

}
