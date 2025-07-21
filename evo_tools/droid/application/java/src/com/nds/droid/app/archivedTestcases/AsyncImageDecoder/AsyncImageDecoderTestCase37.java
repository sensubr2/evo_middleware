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
 *  File Name               :   AsyncImageDecoderTestCase37.java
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
import com.nds.core.StillPlane;
import com.nds.core.StillPlaneListener;
import com.nds.core.daVinci.BlitException;
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.ImageException;
import com.nds.core.daVinci.imagedecoder.ImageDecoder;
import com.nds.core.daVinci.imagedecoder.ImageDecoderListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*Decode a MPEG through the sequential canvas API and through the still plane request and give a
 request for the coreFile*/

public class AsyncImageDecoderTestCase37 extends TestCase implements
		FileListener, StillPlaneListener, ImageDecoderListener,
		AsyncImageDecoderConstants {

	private StillPlane stillPlane;
	private ImageDecoder imageDecoder;
	private Rectangle rectangle;
	private CoreFile coreFile;
	private Canvas sCanvas;
	private Canvas dCanvas;
	private boolean coreFileOpen;
	private int imgWidth = 100;
	private int imgHeight = 100;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase37] Init");

		stillPlane = new StillPlane();
		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		coreFile = new CoreFile("news.mpg", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
				rectangle.width - 2, rectangle.height - 2);
		try {
			TestLog.debug("Opening the COREFILE");
			coreFile.open();
			stall(WAIT_TIME);
		} catch (IOException e) {
			TestLog.debug("Unable to open corefile" + e.getMessage());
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
		TestLog.debug("Inside [AsyncImageDecoderTestCase37] Execute");

		try {
			if (coreFileOpen) {
				int imgScrWidth = dCanvas.getAbsoluteWidth();
				int imgScrHeight = dCanvas.getAbsoluteHeight();
				TestLog.debug("Decoding on the sequencial canvas");
				sCanvas = new Canvas("DYNAMIC_MEMORY", coreFile, 400, 400);
				dCanvas.blit(sCanvas, 0, 0, imgScrWidth - 1, imgScrHeight - 1,
						0, 0, 0 + imgScrWidth - 1, 0 + imgScrHeight - 1, 0, 0);
				sCanvas.dispose();
				TestLog.debug("Drawing on the stillPlane");
				stillPlane.enable();
				stillPlane.draw(coreFile, rectangle.x, rectangle.y, this);
				stall(WAIT_TIME);
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e.getMessage());
		} catch (NullPointerException e) {
			TestLog.debug("NullPointerException: " + e.getMessage());
		}
	}

	public void stillPlaneStatus(int code) {
		TestLog.debug("Inside stillPlaneStatus callback");

		if (code != 0) {
			TestLog.debug("Decoding of the image is FAILED: " + code);
			setResult(FAIL);
		} else {
			TestLog.debug(" Still plane is sucess");
			TestLog.debug("Decoding the image from the coreFile");
			imageDecoder.decode(coreFile, imgWidth, imgHeight, this);
			stall(WAIT_TIME);
		}
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		TestLog.debug("Inside imageDecodeStatus callback");
		try {
			if (status != SUCCESS) {
				TestLog.debug("Decoding Failed" + status);
				setResult(FAIL);
			} else {
				int imgScrWidth = canvas.getAbsoluteWidth();
				int imgScrHeight = canvas.getAbsoluteHeight();

				TestLog.debug("imgSrc width is: " + imgScrWidth
						+ " and Height is: " + imgScrHeight);
				TestLog.debug("Blitting the image on to the Canvas");
				dCanvas.blit(canvas, 0, 0, imgScrWidth - 1, imgScrHeight - 1,
						0, 0, 0 + imgScrWidth - 1, 0 + imgScrHeight - 1, 0, 0);
				TestLog.debug("Bliting on the screen is SUCCESS");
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
		TestLog.debug("Inside [AsyncImageDecoderTestCase37] Uninit");

		if (stillPlane != null) {
			stillPlane.disable();
			stillPlane = null;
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
