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
 *  Project Name            :  GRAPHICS DROID Automation
 *  Task/Module Name        :  GFX_003_StringWidth
 *  File Name               :  GFX_003_StringWidth.java
 *  Author                  :  
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Graphics;
import java.awt.Rectangle;
import java.awt.Toolkit;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.daVinci.Canvas;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import java.awt.Color;
import com.nds.core.daVinci.Font;
import java.util.Hashtable;
import com.nds.core.daVinci.TextAttribute;
import com.nds.core.FontManager.*;


class StringWidthParams{                                     
	int  pointsize;                                                                                 
	int fontengineToBeUsed; 
	Color textcolor   ;   
	String stringfilename ;  
	String fontfileName ; 
	String testCasedescription;
}


public class GFX_003_StringWidth extends TestCase implements FileListener {

    public static StringWidthParams paramInfo = null;
    static int testStatus = PASS;
    private GraphicsUtil utilObj = new GraphicsUtil();
    public static int showStatusWait = 1000;
    public static int infinitewait = 1000 * 1000;
    public Rectangle fullScreenArea ;
    public static TestCaseParam testCaseParam;
    private String tcName = null;
    public Canvas onscreenCanvas = null;
    private String seqID = null;
	private byte[] strngFileData;
	private char[] strngData;
	CoreFile strngFile;
	String metString = null;
	com.nds.core.daVinci.Font f1;
  

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("[DV3_DT] Enter Fn[init]");
        fullScreenArea = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());        
        onscreenCanvas = new Canvas("VISIBLE_SCREEN", 0, 0, fullScreenArea.width - 1, fullScreenArea.height - 4);        
        TestLog.debug("[DV3_DT] Input SeqId[" + sequenceId + "]");

        testCaseParam = param;
        seqID = sequenceId;
        paramInfo = new StringWidthParams();
        /******* Acquiring  inputs from XML file *******/
        acquiringInputs(param, paramInfo);
        /************************************************************/
        CoreFile cf1 = new CoreFile( paramInfo.fontfileName, this, FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED );
		try
		{
			cf1.open();			// do not close this file object (see java doc FontManager)
		}
		catch( Exception e )
		{
			TestLog.debug(" Cannot Open = " + paramInfo.fontfileName);
			testStatus = FAIL;
		}

		strngFile = new CoreFile(paramInfo.stringfilename, this, FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED);

		try
		{
            strngFile.open();	/* Requesting for acquiring the file */
        }
		catch( Exception e ){
			TestLog.debug("cannot open the config file"); 
			testStatus = FAIL;
		}
        /************** Display Parameters**************/
        utilObj.initScreen();    
        utilObj.displayKeyInfo();        
        displayTestcaseInformation(seqID, paramInfo);
        /************************************/
        stall(5 * 1000);
        TestLog.debug("[DV3_DT] Exit Fn[init]");
        return true;
    }

    public void execute() {
        try{
            TestLog.debug("[DV3_DT] Enter Fn[execute]");
            displayString();
            testStatus = PASS;
            TestLog.debug("[DV3_DT] Exit Fn[execute]");
        }
        catch (Exception e)
        {
            testStatus = FAIL;
        }

        stall(1000);
    }

    public void unInit() {
        TestLog.debug("[DV3_DT] Enter Fn[unInit]");
        setResult(testStatus);    
        utilObj.initScreen();
        f1.dispose();
        onscreenCanvas.dispose();
        TestLog.debug("[DV3_DT] Exit Fn[unInit]");
    }    

    private void acquiringInputs(TestCaseParam param, StringWidthParams paramInfo) {

        int alpha = 0;
        int red = 0;
        int green = 0;
        int blue = 0;

        TestLog.debug("[DV3_DT] Enter Fn[acquiringInputs]");
        /*********************** acquiring Inputs from XML **************************/
        paramInfo.pointsize = ParameterExtractor.getIntParamValue(param, "pointsize");
        paramInfo.fontengineToBeUsed = ParameterExtractor.getIntParamValue(param, "fontengineToBeUsed");
  
        alpha = ParameterExtractor.getIntParamValue(param, "RectColorA");
        red = ParameterExtractor.getIntParamValue(param, "RectColorR");
        green = ParameterExtractor.getIntParamValue(param, "RectColorG");
        blue = ParameterExtractor.getIntParamValue(param, "RectColorB");
        paramInfo.textcolor = new Color((alpha << 24) | (red << 16)
                | (green << 8) | blue);

        paramInfo.stringfilename = ParameterExtractor.getStringParamValue( param, "stringfilename");
		paramInfo.fontfileName = ParameterExtractor.getStringParamValue( param, "fontfileName");
		TestLog.debug("[DV3_DT] font file name[" + paramInfo.fontfileName + "]");
        
        paramInfo.testCasedescription = ParameterExtractor.getStringParamValue( param, "testCasedescription");
        /*************************************************************/
        TestLog.debug("[DV3_DT] Input Text Color[" + paramInfo.textcolor + "]");
        TestLog.debug("[DV3_DT] string file name[" +  paramInfo.stringfilename + "]");
        TestLog.debug("[DV3_DT] Input TestCase Description[" + paramInfo.testCasedescription + "]");
        TestLog.debug("[DV3_DT] Exit Fn[acquiringInputs]");
    }
	public void fileStateChanged( CoreFile cf, int flags ){
			if ( flags == FILE_ACQUIRED ){
				if(cf.getName().equals(paramInfo.stringfilename))
				{
					
					try{
						int fileSize = cf.available();
					
					strngFileData = new byte[fileSize];
					cf.read(strngFileData, 0, fileSize);
	
					strngData= new char[strngFileData.length];
	
					for (int byteCnt = 2, charCnt = 0; byteCnt < fileSize; byteCnt += 2, charCnt++) {
						strngData[charCnt]  =(char) (((strngFileData[byteCnt+1] & 0xFF) << 8 ) | (strngFileData[byteCnt] & 0x00FF));
					}
	
					metString = new String(strngData);
					TestLog.debug("metString"+metString);
					}
					catch(Exception e)
					{
						TestLog.debug("metString"+metString);	
					}
				}
				else if (cf.getName().equals(paramInfo.fontfileName))
				{
					FontManager.registerNewFont(  cf, paramInfo.fontfileName, 17, paramInfo.fontengineToBeUsed);
					TestLog.debug("registering font"+ paramInfo.fontfileName);
				}
			}
	
	}
	

private void displayString()
{
	int stringWidth = 0;
	f1 = new com.nds.core.daVinci.Font(paramInfo.fontfileName,paramInfo.pointsize);
	onscreenCanvas.setFont(f1);
	onscreenCanvas.setTextColor(paramInfo.textcolor);
	stringWidth = f1.stringWidth(metString);
	onscreenCanvas.drawText(metString, 100,  100, stringWidth,  "...");
	onscreenCanvas.drawText("string width is "+stringWidth, 100,  200);
}

    private void displayTestcaseInformation(String sequenceId, StringWidthParams paramInfo) {
        String testCaseName = sequenceId + paramInfo.testCasedescription;
        int xPos = 0;
        int yPos = 40;
        TestLog.debug("[DV3_DT] Enter Fn[displayTestcaseInformation]");
        Font dvfontObj30 = new Font("Star", 30);
        onscreenCanvas.setFont(dvfontObj30);
        onscreenCanvas.setTextColor(Color.WHITE);
        int tempWidth = dvfontObj30.stringWidth(testCaseName);
        xPos = (fullScreenArea.width - tempWidth) / 2;
        onscreenCanvas.drawText(testCaseName, xPos, yPos);
        tcName = testCaseName;
        TestLog.debug("[DV3_DT] Exit Fn[displayTestcaseInformation]");
    }

}

