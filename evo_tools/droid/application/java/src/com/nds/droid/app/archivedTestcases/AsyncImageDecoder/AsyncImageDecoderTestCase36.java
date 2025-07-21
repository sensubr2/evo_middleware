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
 *  File Name               :   AsyncImageDecoderTestCase36.java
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
 request to image data*/

public class AsyncImageDecoderTestCase36 extends TestCase implements
		FileListener, StillPlaneListener, ImageDecoderListener,
		AsyncImageDecoderConstants {

	private StillPlane stillPlane;
	private ImageDecoder imageDecoder;
	private byte[] data = null;
	private Rectangle rectangle;
	private CoreFile coreFile;
	private Canvas dCanvas;
	private Canvas sCanvas;
	private boolean coreFileOpen;
	private int length;
	private int imgWidth = 100;
	private int imgHeight = 100;
	private boolean fileRead;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase36] Init");

		stillPlane = new StillPlane();
		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		coreFile = new CoreFile("stock.mpg", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
				rectangle.width - 2, rectangle.height - 2);
		try {
			TestLog.debug("Opening the COREFILE");
			coreFile.open();
			stall(WAIT_TIME);
			coreFileOpen = true;
		} catch (IOException e) {
			TestLog.debug("Unable to open corefile" + e.getMessage());
			setResult(FAIL);
		}
		return coreFileOpen;
	}

	public void fileStateChanged(CoreFile file, int flags) {
		if (flags != FileListener.FILE_ACQUIRED) {
			TestLog.debug("File didn't acquire :ERROR");
			setResult(FAIL);
		} else {
			length = (int) file.length();
			TestLog.debug("Length of the Acquired File is : " + length);
			data = new byte[length];
			try {
				if (!coreFileOpen) {
					TestLog.debug("Unable to Open the COREFILE");
					setResult(FAIL);
				} else {
					TestLog.debug("Reading the Acquired File");
					file.read(data, 0, length);
					fileRead = true;
				}
			} catch (IOException e) {
				TestLog.debug("ERROR reading the Acquired File :"
						+ e.getMessage());
			}
		}
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase36] Execute");

		try {
			if (fileRead) {
				int imgScrWidth = dCanvas.getAbsoluteWidth();
				int imgScrHeight = dCanvas.getAbsoluteHeight();
				TestLog.debug("Decoding on the sequencial canvas");
				sCanvas = new Canvas("DYNAMIC_MEMORY", data, 0, length);
				dCanvas.blit(sCanvas, 0, 0, imgScrWidth - 1, imgScrHeight - 1,
						0, 0, 0 + imgScrWidth - 1, 0 + imgScrHeight - 1, 0,
						Canvas.BLITMODE_MASK);
				sCanvas.dispose();
				TestLog.debug("Drawing on the stillPlane");
				stillPlane.enable();
				stillPlane.draw(data, rectangle.x, rectangle.y, this);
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
			TestLog.debug("Decoding Failed");
			setResult(FAIL);
		} else {
			TestLog.debug(" Still plane is success");
			TestLog.debug("Decoding the image from the image data");
			imageDecoder.decode(data, imgWidth, imgHeight, this);
			stall(WAIT_TIME);
		}
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		TestLog.debug("Inside imageDecodeStatus callback");
		try {
			if (status != SUCCESS) {
				TestLog.debug("Decoding of the image is FAILED: " + status);
				setResult(FAIL);
			} else {
				int imgScrWidth = canvas.getAbsoluteWidth();
				int imgScrHeight = canvas.getAbsoluteHeight();

				TestLog.debug("imgSrc width is: " + imgScrWidth
						+ " and Height is: " + imgScrHeight);
				TestLog.debug("Blitting the image on to the Canvas");
				TestLog.debug(" Request Id is " + requestID);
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
		TestLog.debug("Inside [AsyncImageDecoderTestCase36] Uninit");

		if (stillPlane != null) {
			stillPlane.disable();
		}

		if (dCanvas != null) {
			TestLog.debug("Disposing the Canvas");
			dCanvas.dispose();
			dCanvas = null;
		}
		try {
			coreFile.close();
		} catch (IOException e) {
			TestLog.debug("IOException: " + e.getMessage());
		}
	}
}
