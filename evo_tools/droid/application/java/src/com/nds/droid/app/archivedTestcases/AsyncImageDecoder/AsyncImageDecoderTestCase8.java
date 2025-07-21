/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   AsyncImageDecoder
 *  File Name               :   AsyncImageDecoderTestCase8.java
 *  Author                  :   Vijayra
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AsyncImageDecoder;

import java.awt.Rectangle;
import java.awt.Toolkit;
import com.nds.core.daVinci.BlitException;
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.ImageException;
import com.nds.core.daVinci.imagedecoder.ImageDecodeRequest;
import com.nds.core.daVinci.imagedecoder.ImageDecoder;
import com.nds.core.daVinci.imagedecoder.ImageDecoderListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.ResPool.ResourceManager;
import com.nds.epg.ResPool.ResourcePoolConstants;
import com.nds.epg.ResPool.ResourcePoolException;
import com.nds.lang.Runtime;

/*Cancel the request and check for the notification for the request in resourcePool*/

public class AsyncImageDecoderTestCase8 extends TestCase implements
		ImageDecoderListener, AsyncImageDecoderConstants {

	private ResourceManager resourceManager;
	private Canvas dCanvas;
	private Rectangle rectangle;
	private ImageDecoder imageDecoder;
	private ImageDecodeRequest imageDecodeRequest;
	private boolean cancelRequestFailed;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase8] Init");

		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
				rectangle.width, rectangle.height);
		resourceManager = ResourceManager.getInstance();

		try {
			TestLog.debug("Setting the Link type to SD ");
			resourceManager.setLinkType(LINK_TYPE_SD);

			TestLog.debug("Freeing the ResourcePool");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);

			TestLog.debug("Loading the images into ResourcePool");
			resourceManager.loadFlashResource(
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					ASYNCIMAGEDECODER_IMAGE_FILE, LINK_TYPE_BASE);

		} catch (ResourcePoolException e) {
			TestLog.debug("ResourcePoolException: " + e);
			setResult(FAIL);
		}
		return true;
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase8] Execute");

		try {
			TestLog.debug("Decoding the image from the resourcePool");
			TestLog.debug("CMM Memory before decoding is: "
					+ Runtime.getTotalCMM());
			imageDecodeRequest = imageDecoder.decode(
					ResourcePoolConstants.RESOURCE_POOL_ID_GIRGIT_1_0, 2,
					ASYNCIMAGEDECODER_RESOURCE_ID, this);

			TestLog.debug("Cancelling the Image Request");
			if (imageDecodeRequest != null) {
				imageDecodeRequest.cancel();
				cancelRequestFailed = true;
			}
			stall(WAIT_TIME);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e);
		}
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		TestLog.debug("Inside ImageDecoderListener Invalid callBack: Error");
		cancelRequestFailed = false;
	}

	public void unInit() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase8] Uninit");

		if (cancelRequestFailed) {
			TestLog.debug("Cancelled the Request");
			TestLog.debug("CMM Memory before decoding is: "
					+ Runtime.getTotalFreeCMM());
			setResult(PASS);
		}

		try {
			TestLog.debug("Freeing the ResourcePool");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);

		} catch (ResourcePoolException e) {
			TestLog.debug("ResourcePoolException: " + e);
		}
		if (dCanvas != null) {
			TestLog.debug("Disposing the Canvas");
			dCanvas.dispose();
			dCanvas = null;
		}
	}
}
