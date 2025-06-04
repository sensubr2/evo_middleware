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
 *  File Name               :   TestCase1.java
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

/* Testcase to add cached item into cache:
 *  Expected behaviour: it should add item into cache.
 */

public class TestCase1 extends TestCase implements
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
				.debug("Creating the Canvas with resourceID and which will load the resource into the Cache");
		long currentTime_beforeCacheFromResource = System.currentTimeMillis();

		createCanvas(i);

		long currentTime_afterCacheFromResource = System.currentTimeMillis();
		TestLog
				.debug("Creating the new Canvas with the same resourceID and which will fetch the resource from the Cache ");
		long currentTime_beforCacheFromCache = System.currentTimeMillis();

		createCanvas(++i);

		long currentTime_afterCacheFromCache = System.currentTimeMillis();
		TestLog
				.debug("time taken to create cached item newly :"
						+ (currentTime_afterCacheFromResource - currentTime_beforeCacheFromResource));
		TestLog
				.debug("time taken to get cached item :"
						+ (currentTime_afterCacheFromCache - currentTime_beforCacheFromCache));

		if (((currentTime_afterCacheFromResource - currentTime_beforeCacheFromResource) > (currentTime_afterCacheFromCache - currentTime_beforCacheFromCache))
				&& ((currentTime_afterCacheFromCache - currentTime_beforCacheFromCache) < 30)) {
			TestLog
					.debug("time taken to cache cached item is less So TestCase Passed:");
			setResult(PASS);
		} else {
			TestLog
					.debug("time taken to cache cached item is more So TestCase Failed:");
			setResult(FAIL);
		}

	}

	private void createCanvas(int i) {
		try {
			canvas[i] = new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					cached_RESOURCE_ID);
		} catch (NullPointerException e) {
			TestLog
					.debug("Got NullPointerException, Resource data is null. Reason: ResourceID "
							+ cached_RESOURCE_ID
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
