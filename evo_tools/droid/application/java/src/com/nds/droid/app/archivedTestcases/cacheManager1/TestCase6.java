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
 *  File Name               :   TestCase6.java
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

/* TestCase to add cached items and dispose the 2nd item then dispose the 1st item then try to add new item
 * Expected Behavour:it should remove second item while creating canvas for new item.
 **/

public class TestCase6 extends TestCase implements
		cacheManager1TestCaseConstants {

	private ResourceManager resourceManager = null;

	private Canvas[] canvas = new Canvas[10];

	private int i;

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

		TestLog.debug("creating canvas for cached items(1600,1800):");
		for (i = 0; i < RESOURCE_IDS.length; i++) {
			TestLog.debug("resourse ids:" + RESOURCE_IDS[i]);
			createCanvas(i, RESOURCE_IDS[i]);
		}

		return true;
	}

	public void execute() {
		TestLog.debug("inside Execute:");

		TestLog.debug("disposing created canvases in the order (1800,1660):");
		for (int j = RESOURCE_IDS.length - 1; j >= 0; j--) {
			canvas[j].dispose();
			canvas[j] = null;
		}

		TestLog.debug("creating canvas for new cached item(1801):");
		createCanvas(i++, MORE_RESOURCE_ID);

		TestLog.debug("creating canvas for the item(1660):");
		long currentTime1_before = System.currentTimeMillis();
		createCanvas(i++, RESOURCE_IDS[0]);
		long currentTime1_after = System.currentTimeMillis();
		TestLog.debug("time taken to creat canvas for the 1st item(1660):"
				+ (currentTime1_after - currentTime1_before));

		TestLog.debug("creating canvas for the item(1800):");
		long currentTime2_before = System.currentTimeMillis();
		createCanvas(i++, RESOURCE_IDS[1]);
		long currentTime2_after = System.currentTimeMillis();
		TestLog.debug("time taken to create canvas for the item(1800):"
				+ (currentTime2_after - currentTime2_before));

		if (((currentTime2_after - currentTime2_before) > 50)
				&& ((currentTime1_after - currentTime1_before) < 30)) {
			TestLog.debug("TestCase Passed:");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Failed:");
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
