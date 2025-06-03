/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.app.screen
 *  File Name           :  AppResultScreen.java
 *  Author              :  basavantak & prashanthnh
 *
 *****************************************************************************
 */
package com.nds.droid.app.screen;

/*
 * @(#)AppResultScreen.java
 */

import java.awt.Color;
import java.awt.Dimension;
import java.awt.Point;

import com.nds.core.Environment;
import com.nds.core.VideoPlane;
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.Font;
import com.nds.droid.framework.util.ResultAggregator;
import com.nds.droid.framework.util.ResultScreen;
import com.nds.droid.framework.util.TestLog;

public class AppResultScreen implements ResultScreen {

    private Dimension progressDimension;

    ResultAggregator RA;

	Canvas c, canvasSuiteName, canvasTestName, canvasTestStatus, canvasProgressCount, canvasMessage;
	Canvas canvasStallTimer;

    private static final AppResultScreen instance = new AppResultScreen();

    private int xPoint = Environment.getScreenWidth() / 4;

    private int yPoint = Environment.getScreenHeight() / 2;
    
    private int userMessageX1 = 20;
    
    private int userMessageX2 = Environment.getScreenWidth() - 20;

    private int userMessageY1 = 255;
    
    private int userMessageY2 = 270;

    int screenWidth, screenHeight;

    public static int TotalTestCount = 0;

    private static int executeCount = 0;

    public static boolean isTunningDone = true;

    private final Font f19 = new Font("star", 19);

    private final Font f26 = new Font("star", 26);

    private int previousTestCaseCount = 0;

	private String masterConfigFileName = null;
	private String statusLabel = null;

	final int text_start_pos_x = 80;
	int colonStringPostion = 0;
	Font font;

    public static AppResultScreen getInstance() {
        TestLog.fwLog("Entering MainScreen: getInstance");
        isTunningDone = true;
        return instance;
    }

    private AppResultScreen() {
    TestLog.fwLog("Entering AppResultScreen: private constructor");

    screenWidth = Environment.getScreenWidth();
    screenHeight = Environment.getScreenHeight();
    String text = "";
    int xPos = 0;
    font = f26;
    VideoPlane.enable();
    RA = ResultAggregator.getInstance();
    TestLog.fwLog("Got result aggregator instance");

		c = new Canvas("VISIBLE_SCREEN", 0, 0, screenWidth, screenHeight);
		canvasSuiteName = new Canvas("DYNAMIC_MEMORY", 0, 0, 280, 30);
		canvasTestName = new Canvas("DYNAMIC_MEMORY", 0, 0, 280, 60);
		canvasTestStatus = new Canvas("DYNAMIC_MEMORY", 0, 0, 280, 40);
		canvasProgressCount = new Canvas("DYNAMIC_MEMORY", 0, 0, 280, 30);
		canvasMessage = new Canvas("DYNAMIC_MEMORY", 0, 0, Environment.getScreenWidth() - 40, 30);
		canvasStallTimer = new Canvas("DYNAMIC_MEMORY", 0, 0, 280, 30);
		c.setBrushColor(Canvas.TRANSPARENT);

    c.fillRect(0, 0, screenWidth, screenHeight);

   
            text = new String("Droid2.0 Test progress Screen");
   
          //  text = new String("Droid2.0 Test progress Screen");
   

    xPos = (Environment.getScreenWidth() - font.stringWidth(text)) / 2;
    c.setFont(font);

        c.setTextColor(Color.magenta);

    c.drawText(text, xPos, 50);

    drawInitialScreen();
    setColorFont();
    }

    private void drawInitialScreen() {
    TestLog.fwLog("Entering AppResultScreen: drawInitialScreen");

		int xPos = (Environment.getScreenWidth()) / 2;
		colonStringPostion = text_start_pos_x + font.stringWidth("Test Suite Name") + 2;

    setColorFont();

		c.drawText("Test Suite Name", text_start_pos_x, 100);
		c.drawText(" : ", colonStringPostion, 100);

		c.drawText("Test Case Name", text_start_pos_x, 140);
		c.drawText(" : ", colonStringPostion, 140);

		c.drawText("Test case Status", text_start_pos_x, 180);
		c.drawText(" : ", colonStringPostion, 180);

		c.drawText("Config File Name", text_start_pos_x, 220);
		c.drawText(" : ", colonStringPostion, 220);

		c.drawText("-----------------------------------------------------------------------", 80, 260);

    drawExecutionProgressBar();

		c.drawText("Total Test Cases", text_start_pos_x, yPoint + 50);
		c.drawText(" : ", colonStringPostion, yPoint + 50);
		statusLabel = "Executing";
		c.drawText(statusLabel, text_start_pos_x, yPoint + 80);

		c.drawText("Pass", text_start_pos_x, yPoint + 140);
		c.drawText(" : ", colonStringPostion, yPoint + 140);

		c.drawText("Fail", text_start_pos_x, yPoint + 170);
		c.drawText(" : ", colonStringPostion, yPoint + 170);

		c.drawText("Error", text_start_pos_x, yPoint + 200);
		c.drawText(" : ", colonStringPostion, yPoint + 200);

    TestLog.fwLog("Exiting AppResultScreen: drawInitialScreen");

    }

    private void setColorFont() {
    TestLog.fwLog("Entering AppResultScreen: setColorFont");

    Font font = f19;
    Color textColor = Color.white;

    c.setBrushColor(Canvas.TRANSPARENT);
    c.setFont(font);
    c.setTextColor(Color.yellow);

		canvasSuiteName.setBrushColor(Canvas.TRANSPARENT);
		canvasSuiteName.setFont(font);
		canvasSuiteName.setTextColor(textColor);

		canvasTestName.setBrushColor(Canvas.TRANSPARENT);
		canvasTestName.setFont(font);
		canvasTestName.setTextColor(textColor);

		canvasTestStatus.setBrushColor(Canvas.TRANSPARENT);
		canvasTestStatus.setFont(font);
		canvasTestStatus.setTextColor(textColor);

		canvasProgressCount.setBrushColor(Canvas.TRANSPARENT);
		canvasProgressCount.setFont(font);
		canvasProgressCount.setTextColor(textColor);

		textColor = Color.RED;
		canvasMessage.setBrushColor(Canvas.TRANSPARENT);
		canvasMessage.setFont(font);
		canvasMessage.setTextColor(textColor);

		canvasStallTimer.setBrushColor(Canvas.TRANSPARENT);
		canvasStallTimer.setFont(font);
		canvasStallTimer.setTextColor(textColor);

		TestLog.fwLog("Exiting AppResultScreen: setColorFont");

    }

    private void drawExecutionProgressBar() {
    int barWidth = 400;
    int barHeight = 20;
    Point pt = new Point(xPoint - 30, yPoint);

    TestLog.fwLog("Entering AppResultScreen: drawExecutionProgressBar");

    Dimension dimension = new Dimension(barWidth, barHeight);
    progressDimension = new Dimension();

    c.setLineWidth(2);
    c.drawRect(pt, dimension);
    c.setBrushColor(Color.green);
    c.fillRect(pt, dimension);

    TestLog.fwLog("Exiting AppResultScreen: drawExecutionProgressBar");

    }

	public void showMessage(String message) {
		// if (message.length() > 0) {
		canvasMessage.fillRect(0, 0, 280, 30);
		canvasMessage.setBrushColor(Canvas.TRANSPARENT);
		canvasMessage.drawText(message, 50, 0);
		c.blitEx(canvasMessage, 0, 0, userMessageX2 - 20, 30, xPoint, userMessageY1, xPoint + 330, userMessageY2, 0, Canvas.BLITMODE_NO_TRANSPARENT);
		// }
		// c.fillRect(Environment.getScreenWidth()/4, 240,
		// Environment.getScreenWidth()/4+280, 300)
	}

	public void draw(String testStatus, String testID) {
		TestLog.fwLog("Entering AppResultScreen: draw");

    int index = testID.indexOf(".");
    int beginIndex = 0;
    String suiteName = testID.substring(beginIndex, index);
    String testName = testID.substring(index + 1);

    if (testStatus.equals("Finished")) {
        executeCount += 1;
    }

    setColorFont();

		canvasSuiteName.fillRect(0, 0, 280, 30);
		canvasSuiteName.drawText(suiteName, 0, 0);
		// TestLog.fwLog(" PRATAAPPPPPPPPPPPPPPPPPPPPPPPP          :::::::::: draw  "
		// + suiteName + " colonstring " + colonStringPostion + " y positio n "
		// + yPoint);
		c.blitEx(canvasSuiteName, 0, 0, 280, 30, colonStringPostion + 50, 100, colonStringPostion + 295, 130, 0, Canvas.BLITMODE_NO_TRANSPARENT);

		canvasTestName.fillRect(0, 0, 580, 60);
		canvasTestName.drawText(testName, 0, 2);
		int stringSize = font.stringWidth(testName);
		c.blitEx(canvasTestName, 0, 0, 280, 60, colonStringPostion + 50, 135, colonStringPostion + 295 , 195, 0, Canvas.BLITMODE_NO_TRANSPARENT);

		canvasTestStatus.fillRect(0, 0, 280, 40);
		canvasTestStatus.drawText(testStatus, 0, 2);
		c.blitEx(canvasTestStatus, 0, 0, 280, 40, colonStringPostion + 50, 181, colonStringPostion + 295, 221, 0, Canvas.BLITMODE_NO_TRANSPARENT);

    executionProgressBar();
    

    if (testStatus.equals("Finished")) {
        displaySummary();
    }
    }

    private void executionProgressBar() {

    int xPos = (Environment.getScreenWidth()) / 2;
    int barWidth = 400;
    int barHeight = 20;
    int step = barWidth / (TotalTestCount - previousTestCaseCount);
    String tTC = String.valueOf(TotalTestCount); // Total Test Count
    String eC = String.valueOf(executeCount); // Excecute count

    Point pt = new Point(xPoint - 30, yPoint);

		if (executeCount == TotalTestCount) {
			progressDimension.height = barHeight;
			progressDimension.width = barWidth;
			c.setBrushColor(Color.green);
		} else {
			progressDimension.height = barHeight;
			if ((executeCount - previousTestCaseCount) == 0) {
				progressDimension.width = barWidth;
				c.setBrushColor(Color.pink);
			} else {
				progressDimension.width = step * (executeCount - previousTestCaseCount);
				c.setBrushColor(Color.green);
			}
		}

    c.fillRect(pt, progressDimension);

    setColorFont();

		c.fillRect(colonStringPostion + 50, yPoint + 50, 100, 50); // Total test
																	// cases
		c.setTextColor(Color.white);
		c.drawText(tTC, colonStringPostion + 50, yPoint + 50);

		canvasProgressCount.fillRect(0, 0, 100, 30);
		if (eC.equals(tTC)) {
			c.setBrushColor(Canvas.TRANSPARENT);
			c.setTextColor(Color.yellow);
			c.fillRect(text_start_pos_x, yPoint + 80, 120, 33);
			statusLabel = "Finished";
			c.drawText(statusLabel, text_start_pos_x, yPoint + 80);
			// c.drawText(statusLabel, xPos - 150, yPoint + 80);
		}
		canvasProgressCount.drawText(eC + "/" + tTC, 0, 6);

		c.blitEx(canvasProgressCount, 0, 0, 280, 30, colonStringPostion + 50, 362, colonStringPostion + 310, 392, 0, Canvas.BLITMODE_NO_TRANSPARENT);

    }

    private void displaySummary() {
    TestLog.fwLog("Entering AppResultScreen: displaySummary");

    long count = RA.getStatusCount();
    int xPos = (Environment.getScreenWidth()) / 2;

    TestLog.fwLog("count is :" + count);
    short passCount = (short) (count & 0xffff);
    count = count >> 16;
    short failCount = (short) (count & 0xffff);
    count >>= 16;
    short errorCount = (short) (count & 0xffff);
    count >>= 16;
    short suiteCount = (short) count;

    setColorFont();
    /*
     * TestLog.fwLog("passcount is :"+passCount); TestLog.fwLog("failCount
     * is :"+failCount); TestLog.fwLog("errorCount is :"+errorCount);
     * TestLog.fwLog("suiteCount is :"+suiteCount);
     */

		c.fillRect(colonStringPostion + 50, yPoint + 140, 100, 25);
		String tPC = String.valueOf(passCount);
		c.setTextColor(Color.white);
		c.drawText(tPC, colonStringPostion + 50, yPoint + 140);

		c.fillRect(colonStringPostion + 50, yPoint + 170, 100, 30);
		String tFC = String.valueOf(failCount);
		c.setTextColor(Color.white);
		c.drawText(tFC, colonStringPostion + 50, yPoint + 170);

		c.fillRect(colonStringPostion + 50, yPoint + 200, 100, 25);
		String tEC = String.valueOf(errorCount);
		c.setTextColor(Color.white);
		c.drawText(tEC, colonStringPostion + 50, yPoint + 200);

    /*
     * It will be used in future. Please do not delete c.drawText("Suite",
     * xPos - 150, yPoint+230); c.drawText(" : ", xPos, yPoint+230);
     * c.fillRect( 410, 522, 100, 20); String tSC =
     * String.valueOf(suiteCount); c.drawText(tSC, xPos + 50, yPoint+230);
     */
    }

    public void setTestCaseCount(int count) {
        TotalTestCount = count;
    }
    
    /*
     * Changes for reboot Handling
     */
    public void setTestCaseCount(int count, int exCnt) {
        previousTestCaseCount = TotalTestCount;
        TotalTestCount = count;
        executeCount = exCnt;
    }

    public void setMasterConfigFileName(String fileName) {
        masterConfigFileName = fileName;
        c.setBrushColor(Canvas.TRANSPARENT);
        c.fillRect((screenWidth / 2) + 50, 220, 250, 30);
        c.setTextColor(Color.white);
        c.drawText(masterConfigFileName, colonStringPostion + 50, 220);
    }
    /*
     * private static void display() { TestLog.fwLog("FEC Inner : "+fecInner);
     * TestLog.fwLog("Frequence : "+freq); TestLog.fwLog("Symbol rate :
     * "+symbolRate); }
     */
}
