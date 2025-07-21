package com.nds.droid.app.testcases.Animagik;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.core.CoreFile;
import com.nds.core.FileListener;

import java.awt.Color;
import java.awt.Event;
import java.awt.Font;
import java.awt.Graphics;
import java.awt.Rectangle;
import java.awt.Toolkit;
import com.nds.core.awt.GraphicsImplementation;
import java.io.IOException;
import com.nds.core.epg.graphics.animation.*;
import com.nds.core.daVinci.*;





public class AnimUtil  {

    private  Rectangle rect = null; 

    public static AnimationConfiguration animationObj;
    private static int congifDisplayPosition_x = 0, congifDisplayPosition_y = 0;
    private static int wordSpace = 195, lineSpace = 25;
    private static int screenWidth = 720, screenHeight = 576;
    private static Color backGroundcolor = new Color(196, 188, 150, 255);
    private static Color textColor = new Color(127, 127, 127, 255);
    private static Canvas onScreen = new Canvas("VISIBLE_SCREEN", 0, 0, 719, 572);
    private static com.nds.core.daVinci.Font dvfontObj30 = null, dvfontObj = null;
    private static com.nds.core.daVinci.Font dvfontObj18 = null;
    private static Rectangle gridStartRect  = new  Rectangle(0, 0, 0, 0);
    private static Rectangle gridEndRect    = new  Rectangle(0, 0, 0, 0);
    
	/*********	Fill the screen with color and display instuctions	*********/
    public   void InitScreen()
    {
        rect = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
        dvfontObj30 = new com.nds.core.daVinci.Font("Star", 30);
        dvfontObj18 = new com.nds.core.daVinci.Font("Star", 18);
        congifDisplayPosition_x = 100;
        congifDisplayPosition_y = 50;        
        if(onScreen != null)
        {
            onScreen.setBrushColor(backGroundcolor);
            onScreen.fillRect(rect.x, rect.y, rect.width, rect.height);
            onScreen.setBrushColor(255, 255, 255, 255);
            onScreen.setFont(dvfontObj30);
            onScreen.setTextColor(Color.WHITE);
            displayInstruction();
        }
    }
	/*************************************************************************/
	
    /************* To draw the start and end rectangles(grid), to track animation visually ******************/
    public void displayTestGridRectangles()
    {
        drawGrid(gridStartRect);
        drawGrid(gridEndRect);        
    }

    public static void updateGridRectangles(Rectangle startRect, Rectangle endRect)
    {
        gridStartRect   =   startRect;
        gridEndRect     =   endRect;
    }

    public void drawGrid(Rectangle rect)
    {
        int x1, y1, x2, y2;
        int outLine = 20;
        int x = rect.x, y = rect.y, width = rect.width, height = rect.height;
        
        if( width != 0 && height != 0)
        {
            /*** Left side vertical line ***/
            x1 = x; y1 = y - outLine;
            x2 = x; y2 = y + height + outLine;
            onScreen.drawLine(x1, y1, x2, y2);
            /*******************************/

            /*** Right side vertical line ***/
            x1 = x + width - 1; y1 = y - outLine;
            x2 = x1;            y2 = y + height + outLine;
            onScreen.drawLine(x1, y1, x2, y2);
            /******************************/

            /*** Top horizantal line ****/
            x1 = x - outLine;           y1 = y ;
            x2 = x + width + outLine;   y2 = y1;
            onScreen.drawLine(x1, y1, x2, y2);
            /****************************/

            /*** Bottom horizantal line ***/
            x1 = x - outLine;           y1 = y + height - 1;
            x2 = x + width + outLine;   y2 = y1;
            onScreen.drawLine(x1, y1, x2, y2);
            /****************************/
        }
    }
    /*****************************************************************************************************/

    
    public void displayInstruction()
    {

        int x = 60, y = 540, width = 15, height = 15;
        int yOffset = 0, textWidgetInterSpace = 20, wordSpace = 50 ;
        int startAngle = 0, endAngle = 360;
        dvfontObj = onScreen.getFont();
        onScreen.setFont(dvfontObj18);

        onScreen.setBrushColor(Color.RED);
        onScreen.setTextColor(Color.BLACK);
        onScreen.fillArc(x, y, width, height, startAngle, endAngle);
        onScreen.drawText("FAIL" , x + textWidgetInterSpace, y - yOffset);

        x = x + wordSpace * 2;
        onScreen.setBrushColor(Color.GREEN);
        onScreen.fillArc(x, y, width, height, startAngle, endAngle);
        onScreen.drawText("PASS" , x + textWidgetInterSpace, y - yOffset);
        
        x = x + wordSpace * 2;
        onScreen.setBrushColor(Color.YELLOW);
        onScreen.fillArc(x, y, width, height, startAngle, endAngle);
        onScreen.drawText("PAUSE/RESUME" , x + textWidgetInterSpace, y - yOffset);	

        x = x + wordSpace*4;
        onScreen.setBrushColor(Color.BLUE);
        onScreen.fillArc(x, y, width, height, startAngle, endAngle);
        onScreen.drawText("Repeat Testcase" , x + textWidgetInterSpace, y - yOffset);

        x = 5;
        yOffset = 25;

        onScreen.drawText("Press [0].Destroy  " , x + textWidgetInterSpace, y - yOffset);

        x = x + wordSpace * 3;
        onScreen.drawText("[1].loopPlay  " , x + textWidgetInterSpace, y - yOffset);
        
        x = x + wordSpace * 5 / 2;
        onScreen.drawText("[2].Retain last frame " , x + textWidgetInterSpace, y - yOffset);	

        x = x + wordSpace * 4;
        onScreen.drawText("[Back].Stop animation  " , x + textWidgetInterSpace, y - yOffset);

        onScreen.setFont(dvfontObj);
    }

	/**********************Display Animation configuration information**************************************/
    public void displayBaseAnimationConfiguration(Object animConfig, int x, int y)
    {
        onScreen.setBrushColor(127, 127, 127, 255);
        onScreen.setTextColor(textColor);
        onScreen.setFont(dvfontObj18);
        congifDisplayPosition_x = x;
        congifDisplayPosition_y = y;
        animationObj = (AnimationConfiguration)animConfig;
        
        String duration, startX, startY, retainLastFrame, AnimationWidth, Animationheight, loopPlay;
        
        duration = String.valueOf(animationObj.duration);
        startX = String.valueOf(animationObj.startX);
        startY = String.valueOf(animationObj.startY);
        retainLastFrame = String.valueOf(animationObj.retainLastFrame);
        AnimationWidth = String.valueOf(animationObj.width);
        Animationheight = String.valueOf(animationObj.height);
        loopPlay = (animationObj.loopPlay == 0) ?"NO_LOOP_PLAY":(animationObj.loopPlay == 1)?"FORWARD_LOOP_PLAY":"REVERSE_LOOP_PLAY";


        drawText("RetainFrame :", retainLastFrame, 3, textColor);
        drawText("LoopPlay :", loopPlay, 4, textColor);
        drawText("Duration :", duration, 5, textColor);
        drawText("StartX :", startX, 6, textColor);
        drawText("StartY :", startY, 7, textColor);
        drawText("Animation Width :", AnimationWidth, 8, textColor);
        drawText("Animation height:", Animationheight, 9, textColor);
    }

    public static void drawText(String configParam, String configParamValue, int lineNo, Color textColor)
    {
        onScreen.setTextColor(textColor);

        if(configParam != null)
            onScreen.drawText(configParam, congifDisplayPosition_x, congifDisplayPosition_y + lineSpace * lineNo);

        if(configParamValue != null)
           onScreen.drawText(configParamValue, congifDisplayPosition_x + wordSpace, congifDisplayPosition_y + lineSpace * lineNo);
    }
	/*************************************************************************************************/

	/**********************Hide Animation configuration information**************************************/
    public void hideConfigurationParameters()
    {
        clearScreen();
        displayInstruction();  
        displayTestGridRectangles();        
    }
	/*************************************************************************************************/


	/**************** Toggle the retain last frame(true/false) parameter of animation ********************/
    public static boolean toggleRetainLastFrameofAnimation(boolean retainLastFrame)
    {
        String str = new String("None") ;

        retainLastFrame = retainLastFrame? false :true;

        if(retainLastFrame == true)
        {
            str = "Last frame retained ";

        }
        else
        {
            str = "Last frame not retained";
        }

        onScreen.fillRect( congifDisplayPosition_x, congifDisplayPosition_y + lineSpace * 3 , 400, 23);
        AnimUtil.drawText("RetainFrame", str, 3, textColor);
        

        return retainLastFrame;
    }

	/*******************************************************************************************************/


	/****** Toggle the loop play(NO_LOOP_PLAY/FORWARD_LOOP_PLAY/REVERSE_LOOP_PLAY) parameter of animation ********/
    public static int toggleLoopPlay(int loopPlay)
    {
        String str = new String("None") ;

        loopPlay = loopPlay + 1;
        loopPlay = loopPlay % 3;

        if(loopPlay == 0)
        {
            str = "No Loop Play ";

        }
        else if(loopPlay == 1)
        {
            str = "Forward Loop Play";
        }
        else
        {
            str = "Reverse Loop Play";
        }

        onScreen.fillRect( congifDisplayPosition_x, congifDisplayPosition_y + lineSpace * 4 + 5 , 400, 23);
        AnimUtil.drawText("LoopPlay", str, 4, textColor);

        
        return loopPlay;
    }
 
	/*****************************************************************************************************/


	/********************** Aquiring image ****************************/
    private static CoreFile imagePNG;

    public void imageAquisition(String token, FileListener fListen)
    {

        imagePNG = new CoreFile(token, fListen, FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED);
        try
        {
            imagePNG.open();
        }
        catch(IOException e)
        {
            System.out.println("Failed to acquire image data");
        }
    }

   

    public CoreFile getImage()
    {
        return imagePNG;
    }
	/***********************************************************/


	/*************** To display testcase status(Pass/Fail) ********************/
    public static void  displayTestCaseStatus(int testStatus)
    {

        dvfontObj = onScreen.getFont();
        onScreen.setFont(dvfontObj30);

        com.nds.core.daVinci.Font dvfontObj50 = new com.nds.core.daVinci.Font("Star", 50);
        String str = null;
        int x = 150, y = 425;

        if(testStatus == 1)
        {
            str = "PASS";
        }
        else
        {
            str = "FAIL";
        }
        onScreen.setBrushColor(backGroundcolor);
        onScreen.setTextColor(textColor);        
        onScreen.fillRect(x,y -20 , 400, 50);
        onScreen.drawText("Test Result   :", x, y);
        onScreen.drawText(str, x + wordSpace, y);

        onScreen.setFont(dvfontObj);
    }
    /******************************************************************************/


    /*************** To display animation status (Started/Paused/Resumed/Stopped/Destroyed) *********/
    public static void displayAnimationStatus(String str)
    {
        dvfontObj = onScreen.getFont();
        onScreen.setFont(dvfontObj30);
        com.nds.core.daVinci.Font dvfontObj50 = new com.nds.core.daVinci.Font("Star", 50);
        int x = 150, y = 475;

        onScreen.setBrushColor(backGroundcolor);
        onScreen.setTextColor(textColor);
        onScreen.fillRect(x,y -20 , 400, 50);
        onScreen.drawText("Animation Status  :", x, y);
        onScreen.drawText(str, x + wordSpace, y);

        onScreen.setFont(dvfontObj);
    }
    /*************************************************************************************/

    /*************** To start animation ************************************************************/
    public static void startAnimation(Animation Obj)
    {
    try{
    Obj.start();                        
    AnimUtil.displayAnimationStatus("STARTED");            
    }catch(Exception e){
    System.out.println(" Failed to start the Animation");
    }

    }
    /*************************************************************************************************/

    /*************** To stop animation ************************************************************/
    public static void stopAnimation(Animation Obj)
    {
    try{
    Obj.stop();
    AnimUtil.displayAnimationStatus("STOPPED");        
    }catch(Exception e){
    System.out.println(" Failed to stop the Animation");
    }
    }
    /*************************************************************************************************/
    
    /*************** To destroy animation ************************************************************/
    public static void destroyAnimation(Animation Obj)
    {
    try{
    Obj.destroy();       
    AnimUtil.displayAnimationStatus("DESTROYED");        
    }catch(Exception e){
    System.out.println(" Failed to destroy the Animation");
    }
    }
    /*************************************************************************************************/
    public static  void clearScreen()
    {
        onScreen.setBrushColor(backGroundcolor);
        onScreen.fillRect(0, 0, 719, 572);
    }
}







