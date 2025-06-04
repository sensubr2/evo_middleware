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
 *  File Name               :   AsyncImageDecoderTestCase21.java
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
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.imagedecoder.ImageDecoder;
import com.nds.core.daVinci.imagedecoder.ImageDecoderListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*Check for the notification by Decoding a corefile bytearray with invalid data*/

public class AsyncImageDecoderTestCase21 extends TestCase implements
		FileListener, ImageDecoderListener, AsyncImageDecoderConstants {

	private Canvas dCanvas;
	private ImageDecoder imageDecoder;
	private CoreFile coreFile;
	private Rectangle rectangle;
	private int imgWidth = 100;
	private int imgHeight = 100;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase21] Init");

		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		coreFile = new CoreFile("Invalid_I.png", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
				rectangle.width, rectangle.height);
		try {
			TestLog.debug("Opening the COREFILE");
			coreFile.open();
			stall(WAIT_TIME);
		} catch (IOException e) {
			TestLog.debug("IOException: " + e.getMessage());
			setResult(FAIL);
		}
		return true;
	}

	public void fileStateChanged(CoreFile file, int flags) {
		if (flags != FileListener.FILE_ACQUIRED) {
			TestLog.debug("File not acquired");
		} else {
			TestLog.debug("File acquired");
		}
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase21] Execute");

		try {
			TestLog.debug("Decoding the image from the CoreFile");
			imageDecoder.decode(coreFile, imgWidth, imgHeight, this);
			stall(WAIT_TIME);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e.getMessage());
		}
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		try {
			TestLog.debug("Inside decodeStatus callback");
			if (status != SUCCESS) {
				TestLog.debug("Decoding Failed");
				setResult(PASS);
			} else {
				TestLog.debug("Inside decode SUCCESS");
				setResult(FAIL);
			}
		} catch (Exception e) {
			TestLog.debug("Exception: " + e.getMessage());
		}
	}

	public void unInit() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase21] Uninit");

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
