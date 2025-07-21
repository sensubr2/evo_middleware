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
 *  Task/Module Name        :  GFX_002_DrawTextWithAllignment
 *  File Name               :  GFX_002_DrawTextWithAllignment.java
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


class DrawTextParams{
	int boundX,boundY,boundW,boundH; 
	int vallign,hallign ;                                                
	int  pointsize ;                                                                                                                                                                                  
	int noOfFontfiles ;                                                                                  
	int fontengineToBeUsed; 
	Color textcolor   ;   
	String stringfilename ;  
	String suffix ; 
	String [] fontfileName ; 
	String testCasedescription;
}


public class GFX_002_DrawTextWithAllignment extends TestCase implements FileListener {

    public static DrawTextParams paramInfo = null;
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
        System.out.println("[DV3_DT] Input SeqId[" + sequenceId + "]");

        testCaseParam = param;
        seqID = sequenceId;
        paramInfo = new DrawTextParams();
        /******* Acquiring  inputs from XML file *******/
        acquiringInputs(param, paramInfo);
        /************************************************************/
        for(int i=0;i< paramInfo.noOfFontfiles;i++)
        {
	        CoreFile cf1 = new CoreFile( paramInfo.fontfileName[i], this, FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED );
			try
			{
				cf1.open();			// do not close this file object (see java doc FontManager)
			}
			catch( Exception e )
			{
				TestLog.debug(" Cannot Open = " + paramInfo.fontfileName[i]);
				testStatus = FAIL;
			}
        }

		strngFile = new CoreFile(paramInfo.stringfilename, this, FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED);

		try
		{
            strngFile.open();	/* Requesting for acquiring the file */
        }
		catch( Exception e ){
			TestLog.debug("cannot open the config file"); 
		}
		testStatus = FAIL;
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
            displayWithVariousAlignment();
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

    private void acquiringInputs(TestCaseParam param, DrawTextParams paramInfo) {

        int alpha = 0;
        int red = 0;
        int green = 0;
        int blue = 0;

        TestLog.debug("[DV3_DT] Enter Fn[acquiringInputs]");
        /*********************** acquiring Inputs from XML **************************/
        paramInfo.boundX = ParameterExtractor.getIntParamValue(param, "X");
        paramInfo.boundY = ParameterExtractor.getIntParamValue(param, "Y");
        paramInfo.boundW = ParameterExtractor.getIntParamValue(param, "W");
        paramInfo.boundH = ParameterExtractor.getIntParamValue(param, "H");
        paramInfo.vallign = ParameterExtractor.getIntParamValue(param, "vallign");
        paramInfo.hallign = ParameterExtractor.getIntParamValue(param, "hallign");
        paramInfo.pointsize = ParameterExtractor.getIntParamValue(param, "pointsize");
        paramInfo.noOfFontfiles = ParameterExtractor.getIntParamValue(param, "noOfFontfiles");
        paramInfo.fontengineToBeUsed = ParameterExtractor.getIntParamValue(param, "fontengineToBeUsed");
        paramInfo.fontfileName = new String[20];
        alpha = ParameterExtractor.getIntParamValue(param, "RectColorA");
        red = ParameterExtractor.getIntParamValue(param, "RectColorR");
        green = ParameterExtractor.getIntParamValue(param, "RectColorG");
        blue = ParameterExtractor.getIntParamValue(param, "RectColorB");
        paramInfo.textcolor = new Color((alpha << 24) | (red << 16)
                | (green << 8) | blue);

        paramInfo.stringfilename = ParameterExtractor.getStringParamValue( param, "stringfilename");
        paramInfo.suffix = ParameterExtractor.getStringParamValue( param, "suffix");
        for(int i=0;i<paramInfo.noOfFontfiles ;i++)
        {
        	String s = "fontfileName"+"i";
        	paramInfo.fontfileName[i] = ParameterExtractor.getStringParamValue( param, "fontfileName0");
        	TestLog.debug("[DV3_DT] font file name[" + s + "]");
        }
        paramInfo.testCasedescription = ParameterExtractor.getStringParamValue( param, "testCasedescription");
        /*************************************************************/
        TestLog.debug("[DV3_DT] Input XPos[" + paramInfo.boundX + "]");
        TestLog.debug("[DV3_DT] Input YPos[" + paramInfo.boundY + "]");
        TestLog.debug("[DV3_DT] Input Width[" + paramInfo.boundW + "]");
        TestLog.debug("[DV3_DT] Input Height[" + paramInfo.boundH + "]");
        TestLog.debug("[DV3_DT] Input Text Color[" + paramInfo.textcolor + "]");
        TestLog.debug("[DV3_DT] string file name[" +  paramInfo.stringfilename + "]");
        TestLog.debug("[DV3_DT] suffix[" +  paramInfo.suffix + "]");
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
				else if (cf.getName().equals(paramInfo.fontfileName[0]))
				{
					FontManager.registerNewFont(  cf, paramInfo.fontfileName[0], 17, paramInfo.fontengineToBeUsed);
					TestLog.debug("registering font"+ paramInfo.fontfileName[0]);
				}
			}
	
	}
	

private void displayWithVariousAlignment()
{
	f1 = new com.nds.core.daVinci.Font(paramInfo.fontfileName[0],paramInfo.pointsize);
	onscreenCanvas.setFont(f1);
	onscreenCanvas.setTextColor(paramInfo.textcolor);
	Hashtable table =new Hashtable(2);
	table.put(TextAttribute.HALIGN,new Integer(paramInfo.hallign));
	table.put(TextAttribute.VALIGN,new Integer(paramInfo.vallign));
	onscreenCanvas.setTextAttributes(table);
	onscreenCanvas.drawRect( paramInfo.boundX, paramInfo.boundY, paramInfo.boundW,  paramInfo.boundH);
	onscreenCanvas.drawText(metString,  paramInfo.boundX,  paramInfo.boundY, paramInfo.boundW,  paramInfo.boundH,paramInfo.suffix);
}

    private void displayTestcaseInformation(String sequenceId, DrawTextParams paramInfo) {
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

