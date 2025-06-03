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
 *  Task/Module Name        :  GFX_001_FillRectangle
 *  File Name               :  GFX_001_FillRectangle.java
 *  Author                  :  
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Graphics;
import java.awt.Rectangle;
import java.awt.Toolkit;
import com.nds.core.daVinci.Canvas;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import java.awt.Color;
import com.nds.core.daVinci.Font;


class FillRectParams{
int x, y, width, height;
Color FillRectClr;
String testCasedescription;
}


public class GFX_001_FillRectangle extends TestCase {

    public static FillRectParams paramInfo = null;

    static int testStatus = PASS;
    private GraphicsUtil utilObj = new GraphicsUtil();
    public static int showStatusWait = 1000;
    public static int infinitewait = 1000 * 1000;
    public Rectangle fullScreenArea ;
    public static TestCaseParam testCaseParam;
    public Canvas onscreenCanvas = null;
    private String tcName = null;
    private String seqID = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("[DV3_DT] Enter Fn[init]");
        fullScreenArea = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());        
        onscreenCanvas = new Canvas("VISIBLE_SCREEN", 0, 0, fullScreenArea.width - 1, fullScreenArea.height - 4);        
        TestLog.debug("[DV3_DT] Input SeqId[" + sequenceId + "]");

        testCaseParam = param;
        seqID = sequenceId;
        paramInfo = new FillRectParams();
        /******* Acquiring  inputs from XML file *******/
        acquiringInputs(param, paramInfo);
        /************************************************************/
        /************** Display Parameters**************/
        utilObj.initScreen();    
        utilObj.displayKeyInfo();        
        displayTestcaseInformation(seqID, paramInfo);
        /************************************/
        TestLog.debug("[DV3_DT] Exit Fn[init]");
        return true;
    }

    public void execute() {
        try{
            TestLog.debug("[DV3_DT] Enter Fn[execute]");
            fillTestCase(paramInfo);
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
        onscreenCanvas.dispose();
        TestLog.debug("[DV3_DT] Exit Fn[unInit]");
    }    

    public void acquiringInputs(TestCaseParam param, FillRectParams paramInfo) {

        int alpha = 0;
        int red = 0;
        int green = 0;
        int blue = 0;

        TestLog.debug("[DV3_DT] Enter Fn[acquiringInputs]");
        /*********************** acquiring Inputs from XML **************************/
        paramInfo.x = ParameterExtractor.getIntParamValue(param, "X");
        paramInfo.y = ParameterExtractor.getIntParamValue(param, "Y");
        paramInfo.width = ParameterExtractor.getIntParamValue(param, "W");
        paramInfo.height = ParameterExtractor.getIntParamValue(param, "H");

        alpha = ParameterExtractor.getIntParamValue(param, "RectColorA");
        red = ParameterExtractor.getIntParamValue(param, "RectColorR");
        green = ParameterExtractor.getIntParamValue(param, "RectColorG");
        blue = ParameterExtractor.getIntParamValue(param, "RectColorB");
        paramInfo.FillRectClr = new Color((alpha << 24) | (red << 16)
                | (green << 8) | blue);

        paramInfo.testCasedescription = ParameterExtractor.getStringParamValue( param, "testCasedescription");
        /*************************************************************/
        TestLog.debug("[DV3_DT] Input XPos[" + paramInfo.x + "]");
        TestLog.debug("[DV3_DT] Input YPos[" + paramInfo.y + "]");
        TestLog.debug("[DV3_DT] Input Width[" + paramInfo.width + "]");
        TestLog.debug("[DV3_DT] Input Height[" + paramInfo.height + "]");
        TestLog.debug("[DV3_DT] Input Fill Rect Color[" + paramInfo.FillRectClr + "]");
        TestLog.debug("[DV3_DT] Input TestCase Description[" + paramInfo.testCasedescription + "]");
        TestLog.debug("[DV3_DT] Exit Fn[acquiringInputs]");
    }

    void fillTestCase(FillRectParams paramInfo)
    {
        TestLog.debug("[DV3_DT] Enter Fn[fillTestCase]");
        onscreenCanvas.setBrushColor(paramInfo.FillRectClr);
        onscreenCanvas.fillRect(paramInfo.x, paramInfo.y, paramInfo.width, paramInfo.height);                    
        TestLog.debug("[DV3_DT] Exit Fn[fillTestCase]");
    }

    private void displayTestcaseInformation(String sequenceId, FillRectParams paramInfo) {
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

