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
 *  File Name               :   AsyncImageDecoderTestCase6.java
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

/*Cancel the request and check for the notification for the request in image data*/

public class AsyncImageDecoderTestCase6 extends TestCase implements
		FileListener, ImageDecoderListener, AsyncImageDecoderConstants {

	private Canvas dCanvas;
	private CoreFile coreFile;
	private Rectangle rectangle;
	private byte[] data = null;
	private int imgWidth = 100;
	private int imgHeight = 100;
	private int length;
	boolean coreFileOpen;
	private ImageDecodeRequest imageDecodeRequest;
	private boolean cancelRequestFailed;
	private ImageDecoder imageDecoder;
	private boolean fileRead;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase6] Init");

		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		coreFile = new CoreFile("black.png", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
				rectangle.width, rectangle.height);
		imageDecoder = ImageDecoder.getInstance();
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
				TestLog.debug("ERROR reading the Acquired File : " + e);
			}
		}
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase6] Execute");

		try {
			if (fileRead) {
				TestLog.debug("Decoding the image from the CoreFile");
				TestLog.debug("CMM Memory before decoding is: "
						+ Runtime.getTotalCMM());
				imageDecodeRequest = imageDecoder.decode(data, imgWidth,
						imgHeight, this);
				TestLog.debug("ImageDecodeRequest: " + imageDecodeRequest);
				TestLog.debug("Cancelling the requested image: ");
				if (imageDecodeRequest != null) {
					imageDecodeRequest.cancel();
				}
				stall(WAIT_TIME);
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e);
		}
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		TestLog.debug("Inside ImageDecoderListener Invalid callBack: Error");
		cancelRequestFailed = true;
		setResult(FAIL);
	}

	public void unInit() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase6] Uninit");

		if (!cancelRequestFailed) {
			TestLog.debug("Request Cancelled");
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
			TestLog.debug("IOException: " + e);
		}
		coreFile = null;
	}
}