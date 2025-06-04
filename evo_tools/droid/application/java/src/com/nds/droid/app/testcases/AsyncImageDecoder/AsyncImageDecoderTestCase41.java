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
 *  File Name               :   AsyncImageDecoderTestCase41.java
 *  Author                  :   Vijayra
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AsyncImageDecoder;

import java.awt.Rectangle;
import java.awt.Toolkit;
import java.io.IOException;
import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.daVinci.BlitException;
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.ImageException;
import com.nds.core.daVinci.imagedecoder.ImageDecoder;
import com.nds.core.daVinci.imagedecoder.ImageDecoderListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.ResPool.ResourceManager;
import com.nds.epg.ResPool.ResourcePoolConstants;
import com.nds.epg.ResPool.ResourcePoolException;

/*Decode a PNG through the sequential canvas API and through the resourcePool*/

public class AsyncImageDecoderTestCase41 extends TestCase implements
		FileListener, ImageDecoderListener, AsyncImageDecoderConstants {

	private ResourceManager resourceManager;
	private Canvas dCanvas;
	private Rectangle rectangle;
	private ImageDecoder imageDecoder;
	private int imgWidth = 100;
	private int imgHeight = 100;
	private CoreFile coreFile;
	private boolean coreFileOpen;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase41] Init");

		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		coreFile = new CoreFile("demosprite.png", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
				rectangle.width, rectangle.height);
		resourceManager = ResourceManager.getInstance();

		try {
			TestLog.debug("Opening the COREFILE");
			coreFile.open();
			stall(WAIT_TIME);
		} catch (IOException e) {
			TestLog.debug("IOException: " + e.getMessage());
			setResult(FAIL);
		}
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
			TestLog.debug("ResourcePoolException: " + e.getMessage());
			setResult(FAIL);
		}
		return true;
	}

	public void fileStateChanged(CoreFile file, int flags) {
		if (flags != FileListener.FILE_ACQUIRED) {
			TestLog.debug("File not acquired");
			setResult(FAIL);
		} else {
			TestLog.debug("File acquired");
			coreFileOpen = true;
		}
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase41] Execute");

		try {
			if (coreFileOpen) {
				int imgScrWidth = dCanvas.getAbsoluteWidth();
				int imgScrHeight = dCanvas.getAbsoluteHeight();
				TestLog.debug("Decoding on the sequencial canvas");
				Canvas sCanvas = new Canvas("DYNAMIC_MEMORY", coreFile,
						imgWidth, imgHeight);
				dCanvas.blit(sCanvas, 0, 0, imgScrWidth - 1, imgScrHeight - 1,
						0, 0, 0 + imgScrWidth - 1, 0 + imgScrHeight - 1, 0, 0);
				sCanvas.dispose();
				TestLog.debug("Decoding the image from the resourcePool");
				imageDecoder.decode(
						ResourcePoolConstants.RESOURCE_POOL_ID_GIRGIT_1_0, 2,
						ASYNCIMAGEDECODER_RESOURCE_ID, this);
				stall(WAIT_TIME);
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e.getMessage());
		}
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		try {
			if (status != SUCCESS) {
				TestLog.debug("Decoding Failed");
				setResult(FAIL);
			} else {
				int imgScrWidth = canvas.getAbsoluteWidth();
				int imgScrHeight = canvas.getAbsoluteHeight();

				TestLog.debug("imgSrc width is: " + imgScrWidth
						+ " and Height is: " + imgScrHeight);
				TestLog.debug("Bliting the image on to the Canvas");
				dCanvas.blit(canvas, 0, 0, imgScrWidth - 1, imgScrHeight - 1,
						0, 0, 0 + imgScrWidth - 1, 0 + imgScrHeight - 1, 0, 0);
				TestLog.debug("Bliting on the screen is SUCCESS: ");
				canvas.dispose();
				setResult(PASS);
			}
		} catch (BlitException e) {
			TestLog.debug("BlitException: " + e.getMessage());
		} catch (ImageException e) {
			TestLog.debug("ImageException: " + e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e.getMessage());
		} catch (NullPointerException e) {
			TestLog.debug("NullPointerException: " + e.getMessage());
		}
	}

	public void unInit() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase41] Uninit");

		try {
			TestLog.debug("Freeing the ResourcePool");
			resourceManager.free(
					ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_IMAGES,
					LINK_TYPE_BASE);
		} catch (ResourcePoolException e) {
			TestLog.debug("ResourcePoolException: " + e.getMessage());
		}

		if (dCanvas != null) {
			TestLog.debug("Disposing the Canvas");
			dCanvas.dispose();
			dCanvas = null;
		}
		try {
			coreFile.close();
			coreFile = null;
		} catch (IOException e) {
			TestLog.debug("IOException: " + e.getMessage());
		}
	}
}
