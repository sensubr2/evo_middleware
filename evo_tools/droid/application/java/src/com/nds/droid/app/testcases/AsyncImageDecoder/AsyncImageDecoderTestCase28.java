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
 *  File Name               :   AsyncImageDecoderTestCase28.java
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
import com.nds.core.daVinci.imagedecoder.ImageDecodeRequest;
import com.nds.core.daVinci.imagedecoder.ImageDecoder;
import com.nds.core.daVinci.imagedecoder.ImageDecoderListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.lang.Runtime;

/*Call the function with big image canvas and cancle the same with cancel request in image data. See the Heap memory and Canvas memory usage*/

public class AsyncImageDecoderTestCase28 extends TestCase implements
		FileListener, ImageDecoderListener,AsyncImageDecoderConstants {

	private Canvas dCanvas;
	private ImageDecoder imageDecoder;
	private CoreFile coreFile;
	private Rectangle rectangle;
	private byte[] data = null;
	private int imgWidth = 500;
	private int imgHeight = 500;
	private int length;
	private boolean coreFileOpen;
	private ImageDecodeRequest imageDecodeRequestImpl;
	private boolean cancelRequestFailed;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase28] Init");

		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		coreFile = new CoreFile("Credit_Card.png", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
				rectangle.width, rectangle.height);
		try {
			TestLog.debug("Opening the COREFILE");
			coreFile.open();
			stall(WAIT_TIME);
			coreFileOpen = true;
		} catch (IOException e) {
			TestLog.debug("IOException: " + e.getMessage());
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
			if (length > 64000) {
				TestLog.debug("ERROR: " + length);
			} else {
				TestLog.debug("Length of the Acquired File is : " + length);
				data = new byte[length];
				try {
					if (!coreFileOpen) {
						TestLog.debug("Unable to Open the COREFILE");
						setResult(FAIL);
					} else {
						TestLog.debug("Reading the Acquired File");
						file.read(data, 0, length);
						file.close();
					}
				} catch (IOException e) {
					TestLog.debug("ERROR reading the Acquired File : " + e.getMessage());
				}
			}
		}
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase28] Execute");

		try {
			TestLog.debug("Decoding the image from the CoreFile");
			imageDecodeRequestImpl = imageDecoder.decode(data, imgWidth,
					imgHeight, this);
			TestLog.debug("Cancelling the image request");
			if (imageDecodeRequestImpl != null) {
				imageDecodeRequestImpl.cancel();
			}
			stall(WAIT_TIME);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e.getMessage());
		}
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		TestLog.debug("Inside ImageDecoderListener Invalid callBack: Error");
		cancelRequestFailed = true;
		setResult(FAIL);
	}

	public void unInit() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase28] Uninit");

		if (!cancelRequestFailed) {
			TestLog.debug("Cancelled the Request");
			TestLog.debug("CMM Memory before decoding is: "
					+ Runtime.getTotalFreeCMM());
			setResult(PASS);
		}
		if (dCanvas != null) {
			TestLog.debug("Disposing the Canvas");
			dCanvas.dispose();
			dCanvas = null;
		}
		try {
			coreFile.close();
		} catch (IOException e) {
			TestLog.debug("IOException: "+e.getMessage());
		}
		coreFile = null;
	}
}
