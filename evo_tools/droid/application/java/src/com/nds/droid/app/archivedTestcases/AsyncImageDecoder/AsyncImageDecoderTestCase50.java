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
 *  File Name               :   AsyncImageDecoderTestCase50.java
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
import com.nds.core.daVinci.imagedecoder.ImageDecodeRequest;
import com.nds.core.daVinci.imagedecoder.ImageDecoder;
import com.nds.core.daVinci.imagedecoder.ImageDecoderListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*Cancel any one of the requests and check for the notification for the request in decode(byte[] data, ImageDecoderListener listener)*/

public class AsyncImageDecoderTestCase50 extends TestCase implements
		FileListener, ImageDecoderListener, AsyncImageDecoderConstants {

	private Canvas dCanvas;
	private CoreFile[] coreFile = new CoreFile[2];
	private Rectangle rectangle;
	private byte[] data1 = null;
	private byte[] data2 = null;
	private int length;
	boolean coreFileOpen;
	private int i;
	private ImageDecoder imageDecoder;
	private ImageDecodeRequest[] imageDecodeRequest = new ImageDecodeRequest[2];
	private boolean imageCancelRequest;
	private int no = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase50] Init");

		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
				rectangle.width, rectangle.height);

		return true;
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase50] Execute");

		coreFile[0] = new CoreFile("demosprite.png", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		coreFile[1] = new CoreFile("black.png", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		try {
			TestLog.debug("Opening the COREFILE'S");
			for (int i = 0; i < coreFile.length; i++) {
				coreFile[i].open();
				stall(WAIT_TIME);
			}
			coreFileOpen = true;
		} catch (IOException e) {
			TestLog.debug("Unable to open corefile " + e.getMessage());
			setResult(FAIL);
		}
	}

	public void fileStateChanged(CoreFile file, int flags) {
		if (flags != FileListener.FILE_ACQUIRED) {
			TestLog.debug("File didn't acquire :ERROR");
			setResult(FAIL);
		} else if (file == coreFile[0]) {

			length = (int) file.length();
			TestLog.debug("Length of the Acquired File is : " + length);
			data1 = new byte[length];
			try {
				if (!coreFileOpen) {
					TestLog.debug("Unable to Open the COREFILE");
					setResult(FAIL);
				} else {
					file.read(data1, 0, length);
					imageDecodeRequest[no] = imageDecoder.decode(data1, this);
					TestLog.debug("Cancelling the request");
					if (imageDecodeRequest[no] != null) {
						imageDecodeRequest[no].cancel();
					}
				}
			} catch (IOException e) {
				TestLog.debug("ERROR reading the Acquired File : "
						+ e.getMessage());
			}
		} else if (file == coreFile[1]) {

			length = (int) file.length();
			TestLog.debug("Length of the Acquired File is : " + length);
			data2 = new byte[length];
			try {
				if (!coreFileOpen) {
					TestLog.debug("Unable to Open the COREFILE");
					setResult(FAIL);
				} else {
					file.read(data2, 0, length);
					imageDecodeRequest[no] = imageDecoder.decode(data2, this);
				}
			} catch (IOException e) {
				TestLog.debug("ERROR reading the Acquired File : "
						+ e.getMessage());
			}
		} else {
			TestLog.debug("Corefile Opening Failed");
		}

		stall(WAIT_TIME);
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		try {
			if (status != SUCCESS) {
				TestLog.debug("Decoding Failed");
				setResult(FAIL);
			} else {
				int imgScrWidth = canvas.getAbsoluteWidth();
				int imgScrHeight = canvas.getAbsoluteHeight();
				imageCancelRequest = true;
				TestLog.debug("imgSrc width is: " + imgScrWidth
						+ " and Height is: " + imgScrHeight);
				TestLog.debug("Bliting the image on to the Canvas");
				dCanvas.blit(canvas, 0, 0, imgScrWidth - 1, imgScrHeight - 1,
						0, 0, 0 + imgScrWidth - 1, 0 + imgScrHeight - 1, 0, 0);
				TestLog
						.debug("Bliting on the screen is SUCCESS,Aquired file is:  "
								+ coreFile[i].getName());
				canvas.dispose();
				no++;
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
		TestLog.debug("Inside [AsyncImageDecoderTestCase50] Uninit");

		if (imageCancelRequest) {
			TestLog.debug("Cancelled image ");
			setResult(PASS);
		}

		if (dCanvas != null) {
			TestLog.debug("Disposing the Canvas");
			dCanvas.dispose();
			dCanvas = null;
		}
		try {
			for (int i = 0; i < coreFile.length; i++) {
				coreFile[i].close();
				coreFile[i] = null;
			}
		} catch (IOException e) {
			TestLog.debug("IOException: " + e.getMessage());
		}
	}
}
