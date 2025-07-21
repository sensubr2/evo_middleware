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
 *  File Name               :   TestCase2.java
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

/* Testcase to add not-cached item into cache:
 *  Expected behaviour: it should not add item into cache.
 */

public class TestCase2 extends TestCase implements
		cacheManager1TestCaseConstants {

	private ResourceManager resourceManager = null;

	private Canvas[] canvas = new Canvas[2];

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("inside init:");

		try {
			resourceManager = ResourceManager.getInstance();

			TestLog.debug(" Setting the Link type to SD ");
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
		TestLog
				.debug("Creating the Canvas with resourceID which is not-cached");
		long currentTime1_before = System.currentTimeMillis();

		createCanvas(i);

		long currentTime1_after = System.currentTimeMillis();
		TestLog.debug("Creating the new Canvas with the same resourceID");
		long currentTime2_before = System.currentTimeMillis();

		createCanvas(++i);

		long currentTime2_after = System.currentTimeMillis();
		TestLog.debug("time taken to create not-cached item mewly:"
				+ (currentTime1_after - currentTime1_before));
		TestLog.debug("time taken to create not-cached item again:"
				+ (currentTime2_after - currentTime2_before));

		if (((currentTime1_after - currentTime1_before) > 50)
				&& ((currentTime2_after - currentTime2_before) > 50)) {
			TestLog
					.debug("time taken to create not-cached item is more that means not-cached item is not added into cache So TestCase Passed:");

			setResult(PASS);
		} else {
			TestLog
					.debug("time taken create not-cached item is less that means not-cached item is cached So TestCase Failed:");
			setResult(FAIL);
		}

	}

	private void createCanvas(int i) {
		try {
			canvas[i] = new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					not_Cached_RESOURCE_ID);
		} catch (NullPointerException e) {
			TestLog
					.debug("Got NullPointerException, Resource data is null. Reason: ResourceID "
							+ not_Cached_RESOURCE_ID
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
