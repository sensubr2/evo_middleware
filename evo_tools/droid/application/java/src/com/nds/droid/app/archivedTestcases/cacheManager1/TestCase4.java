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
 *  File Name               :   TestCase4.java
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

/* TestCase to add cached items and dispose them simultaniously,repeate the process many times 
 * Expected Behavour:it should not crash and should work properly
 **/

public class TestCase4 extends TestCase implements
		cacheManager1TestCaseConstants {

	private ResourceManager resourceManager = null;

	private Canvas[] canvas = new Canvas[1000];

	private boolean status = true;

	private boolean result = true;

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
		TestLog
				.debug("keep on creating and disposing canvas's for many times:");
		long currentTime_before = System.currentTimeMillis();
		createCanvas(i, cached_RESOURCE_ID);
		long currentTime_after = System.currentTimeMillis();
		TestLog.debug("time taken to create new cached item is :"
				+ (currentTime_after - currentTime_before));

		if ((currentTime_after - currentTime_before) > 50) {
			while (i < 100) {
				long currentTime1_before = System.currentTimeMillis();
				result = createCanvas(++i, cached_RESOURCE_ID);
				long currentTime1_after = System.currentTimeMillis();
				canvas[i].dispose();
				canvas[i] = null;
				delay();
				if (((currentTime1_after - currentTime1_before) > 30)
						|| (!result)) {
					TestLog.debug("time taken to create canvas at failed case:"
							+ (currentTime1_after - currentTime1_before));
					status = false;
					break;
				} else {
					status = true;
				}
			}
		} else {
			TestLog.debug("creating new cached item is not happened properly:");
			status = false;
		}

		if (status) {
			TestLog.debug("TestCase Passed:");
			setResult(PASS);
		} else {
			TestLog
					.debug("either the getting cached item takes more time or some problem during process So TestCase Failed:");
			setResult(FAIL);
		}
	}

	private boolean createCanvas(int i, int resourceID) {
		try {
			canvas[i] = new Canvas("DYNAMIC_MEMORY",
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES, resourceID);
			return true;
		} catch (NullPointerException e) {
			TestLog
					.debug("Got NullPointerException, Resource data is null. Reason: ResourceID "
							+ resourceID
							+ " does not exists in the ResourcePool ");
			return false;
		} catch (Exception e) {
			TestLog.debug("Got general Exception ");
			return false;

		} catch (Error e) {
			TestLog.debug("Got Error Exception:");
			return false;
		}

	}

	private void delay() {

		TestLog.debug("inside delay():");
		TestLog.debug("wait:");
		for (int i = 0; i <= 100000; i++) {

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
