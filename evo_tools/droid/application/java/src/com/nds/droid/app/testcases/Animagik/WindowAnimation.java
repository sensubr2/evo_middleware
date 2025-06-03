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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  WindowAnimation
 *  File Name           	:  WindowAnimation.java
 *  Author              	:  
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Animagik;
 

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.core.CoreFile;
import com.nds.core.FileListener;

import java.awt.*;


import com.nds.core.daVinci.Canvas;
import com.nds.core.epg.graphics.animation.*;
import com.nds.droid.app.testcases.Animagik.AnimUtil;
import com.nds.droid.framework.testapp.KeyHandlerTestCase;


 
 public  class WindowAnimation extends KeyHandlerTestCase implements FileListener, AnimationStatusListener{

        private TestCaseParam tcp = null;
        private static Animation animObj = null;
        private static int testStatus = PASS;
        private static boolean isPaused = false;
        private static AnimUtil animScreenObj = new AnimUtil();
        public  static WindowAnimationConfiguration animConf = new WindowAnimationConfiguration();;
        public static String testCasedescription = " TEST ";
        public static boolean  showInfo = true ;
        public static Canvas imageCanvas;
        public static TestCaseParam testCaseParam;
        public static CoreFile imageData = null;
        public static int executionWait = 1000 * 60;/* one minute */ 
        public static int fileAcquisitionWait = 1000 * 5, showStatusWait = 1000;
        public static int infinitewait = 1000 * 100; 
        public static boolean s_retainLastFrame = false;
        public static int s_loopPlay = AnimationConfiguration.NO_LOOP_PLAY;
        public static boolean s_isAnimationDestroyed = false;
        public static boolean s_isAnimationStopped = false;        


        public boolean init(String SequenceId, TestCaseParam param) {

        testCaseParam = param;
        animObj = new Animation();

        String imageName;

        /******************* image acquisition and create canvas with image data ******************/
        if(imageData == null)
        {
            imageName = ParameterExtractor.getStringParamValue(param,"imageName");
            animScreenObj.imageAquisition(imageName, this);
        }
        else
        {
            createAndAssociateCanvasToAnimation();
        }
        /*****************************************************************************************/


        /*******Acquiring window animation inputs from XML file*******/
        acquiringInputs(param, animConf);
        /************************************************************/


        /**************Display **************/
        displayParameters();
        /************************************/


        int listnerMask = AnimationStatusListener.ANIMATION_STATUS_STOPPED;
        Animation.installAnimationStatusListener(this, listnerMask);

        /********** Wait for some time, to ensure the image is acquired ***********/
        stall(fileAcquisitionWait);
        /*************************************************************************/
        return true;

    }

    public void execute() {
        configureAnimation(animObj, animConf);
        startAnimation(animObj);
    }

    public void unInit() {
        String str = "FAIL";
        setResult(testStatus);
        destroyAnimation(animObj);
        AnimUtil.clearScreen();
        imageCanvas.dispose(); 
        if(testStatus == PASS )
            str = "PASS";
        System.out.println("WindowAnimation: "+testCasedescription+" - test case status - "+ str);        
    }

    public void animationStatusChanged(Animation animObj, int status)
    {
        s_isAnimationStopped = true;    
        AnimUtil.displayAnimationStatus("STOPPED");
    }


    public void fileStateChanged(CoreFile fileObj, int state)
    {
        int width = animConf.width, height = animConf.height;

        if(state == FileListener.FILE_ACQUIRED)
        {
            imageData = animScreenObj.getImage();
            System.out.println("Image acquisition successful");
        }

        createAndAssociateCanvasToAnimation();        
        fileAcquisitionWait = 1;
        stall(fileAcquisitionWait);
    }


    public void createAndAssociateCanvasToAnimation()
    {
        int width = 0, height = 0;

        if(imageData != null)/* if image acquisition is successful*/
        {
            imageCanvas = new Canvas("DYNAMIC_MEMORY", imageData);
            width = imageCanvas.getAbsoluteWidth();
            height = imageCanvas.getAbsoluteHeight();
            animConf.source = new AnimationSource(imageCanvas, new Rectangle(0, 0, width, height));
            System.out.println("Image canvas created successful");
        }
        else
        {
            width  = 100;
            height = 100;
            Canvas offscreenCanvas = new Canvas("OFF_SCREEN", 0, 0, width, height);
            int x = 0, y = 0;
            offscreenCanvas.setBrushColor(Color.RED);
            offscreenCanvas.fillRect(new Point(x, y), new Dimension(width/2, height) );
            offscreenCanvas.setBrushColor( Color.GREEN);
            offscreenCanvas.fillRect(new Point(x + width/2, y), new Dimension(width/2, height) );
            animConf.source = new AnimationSource(offscreenCanvas, new Rectangle(x, y, width, height));
            System.out.println("ImageData is NULL ");
        }

        stall(1);
    }


    public void displayParameters()
    {
        Color textColor = new Color(127, 127, 127, 255);

        /************** Initialise screen *************/        
        animScreenObj.InitScreen();
        /**********************************************/


       /************** display window animation specific configuration parameters ***************/
        String space = "  ";

        AnimUtil.drawText("TestCase -> ", "Window Animation", 0,  Color.WHITE);
        AnimUtil.drawText("Description :", testCasedescription, 1,  Color.WHITE);

        /**************** Display base animation configuration*********/
        String RetainFrame	=   String.valueOf(animConf.retainLastFrame);
        String LoopPlay     =   (animConf.loopPlay == 0) ?"NO_LOOP_PLAY":(animConf.loopPlay == 1)?"FORWARD_LOOP_PLAY":"REVERSE_LOOP_PLAY";
        String Duration     =   String.valueOf(animConf.duration);

        AnimUtil.drawText("RetainFrame :", RetainFrame, 3, textColor);
        AnimUtil.drawText("LoopPlay :", LoopPlay, 4, textColor);
        AnimUtil.drawText("Duration :", Duration, 5, textColor);
        /****************************************************************/

        Rectangle startSrcRect = new Rectangle(animConf.startSourceWindow);
        Rectangle endSrcRect   = new Rectangle(animConf.endSourceWindow);
        Rectangle startDestRect= new Rectangle(animConf.startDestWindow);
        Rectangle endDestRect  = new Rectangle(animConf.endDestWindow);

        String startSrcRect_x       = String.valueOf(startSrcRect.x);
        String startSrcRect_y       = String.valueOf(startSrcRect.y);
        String startSrcRect_width   = String.valueOf(startSrcRect.width);
        String startSrcRect_height  = String.valueOf(startSrcRect.height);

        String endSrcRect_x         = String.valueOf(endSrcRect.x);
        String endSrcRect_y         = String.valueOf(endSrcRect.y);
        String endSrcRect_width     = String.valueOf(endSrcRect.width);
        String endSrcRect_height    = String.valueOf(endSrcRect.height);

        String startDestRect_x      = String.valueOf(startDestRect.x);
        String startDestRect_y      = String.valueOf(startDestRect.y);
        String startDestRect_width  = String.valueOf(startDestRect.width);
        String startDestRect_height = String.valueOf(startDestRect.height);

        String endDestRect_x        = String.valueOf(endDestRect.x);
        String endDestRect_y        = String.valueOf(endDestRect.y);
        String endDestRect_width    = String.valueOf(endDestRect.width);
        String endDestRect_height   = String.valueOf(endDestRect.height);

        AnimUtil.drawText("Rectangle ", "x "+space+"y "+space+"w "+space+"h ", 7, textColor);

        AnimUtil.drawText("startSrcRect :", startSrcRect_x+space+startSrcRect_y+space+startSrcRect_width+space+startSrcRect_height, 9, textColor);
        
        AnimUtil.drawText("endSrcRect :", endSrcRect_x+space+endSrcRect_y+space+endSrcRect_width+space+endSrcRect_height, 11, textColor);

        AnimUtil.drawText("startDestRect :", startDestRect_x+space+startDestRect_y+space+startDestRect_width+space+startDestRect_height, 13, textColor);
        
        AnimUtil.drawText("endDestRect_x :", endDestRect_x+space+endDestRect_y+space+endDestRect_width+space+endDestRect_height, 15, textColor);
        /***********************************************************************************************/

        /************   display grid rectangle  *************/
        animScreenObj.displayTestGridRectangles();        
        /***************************************************/
        
    }


    public void startAnimation(Animation Obj)
    {
        try{
        Obj.start();
        s_isAnimationStopped = false;                        
        AnimUtil.displayAnimationStatus("STARTED");            
        }catch(Exception e){
        System.out.println("WindowAnimation: Failed to start the Animation");
        }

        stall(infinitewait);
    }

    public void configureAnimation(Animation Obj, WindowAnimationConfiguration configObj)
    {

        try{
        Obj.configure(configObj);
        AnimUtil.displayAnimationStatus("Configured");        
        }catch(Exception e){
        System.out.println("WindowAnimation: Failed to configure the Animation");
        }
    }    

    public void reConfigureAnimation(Animation Obj, WindowAnimationConfiguration configObj)
    {

        try{
        Obj.reConfigure(configObj);
        AnimUtil.displayAnimationStatus("Re-Configured");        
        }catch(Exception e){
        System.out.println("WindowAnimation: Failed to reConfigure the Animation");
        }
    }    
    

    public void repeatAnimation(Animation Obj, WindowAnimationConfiguration configObj)
    {
        acquiringInputs(testCaseParam, configObj);
        if(isPaused == false)
        {
            /*  step1: stop the animation   */
            if(s_isAnimationStopped == false)
            {
                stopAnimation(Obj);
            }
            /*  step2: configure the animation
                If the animation is destroyed create and configure the animation 
                otherwise reconfigure the animation*/             
            if(s_isAnimationDestroyed == true)
            {
                s_isAnimationDestroyed = false;
                Obj = new Animation();
                animObj = Obj;
                configureAnimation(Obj, configObj);
            }
            else
            {
                reConfigureAnimation(Obj, configObj);
            }
            /*  step3: Start the animation   */            
            startAnimation(Obj);
            AnimUtil.displayAnimationStatus("STARTED[Repeated]");
        }
        else
        {
            System.out.println("WindowAnimation: Failed to repeat the Animation, since the animation is paused");
        }
    }

    public void destroyAnimation(Animation Obj)
    {
        try{
        Obj.destroy();
        s_isAnimationDestroyed = true;
        isPaused = false;        
        AnimUtil.displayAnimationStatus("DESTROYED");        
        }catch(Exception e){
            System.out.println("WindowAnimation: Failed to destroy the Animation");
        }
    }

    public void stopAnimation(Animation Obj)
    {
        try{
        Obj.stop();
        s_isAnimationStopped = true;
        isPaused = false;
        AnimUtil.displayAnimationStatus("STOPPED");        
        }catch(Exception e){
            System.out.println("WindowAnimation: Failed to stop the Animation");
        }
    }


    public void acquiringInputs(TestCaseParam param, WindowAnimationConfiguration animConf)
    {
        int x, y, width, height;

        /***********************   acquiring Animation Inputs from XML  **************************/
        animConf.duration           = ParameterExtractor.getIntParamValue(param,"duration");
        animConf.retainLastFrame    = s_retainLastFrame;
        animConf.loopPlay           = s_loopPlay;

        x       = ParameterExtractor.getIntParamValue(param,"startSrcwindow_x");
        y       = ParameterExtractor.getIntParamValue(param,"startSrcwindow_y");
        width   = ParameterExtractor.getIntParamValue(param,"startSrcwindow_width");
        height  = ParameterExtractor.getIntParamValue(param,"startSrcwindow_height");
        Rectangle rect = new Rectangle(x, y, width, height);
        animConf.startSourceWindow = rect;

        x       = ParameterExtractor.getIntParamValue(param,"endSrcwindow_x");
        y       = ParameterExtractor.getIntParamValue(param,"endSrcwindow_y");
        width   = ParameterExtractor.getIntParamValue(param,"endSrcwindow_width");
        height  = ParameterExtractor.getIntParamValue(param,"endSrcwindow_height");
        rect    = new Rectangle(x, y, width, height);
        animConf.endSourceWindow = rect;

        x       = ParameterExtractor.getIntParamValue(param,"startDestwindow_x");
        y       = ParameterExtractor.getIntParamValue(param,"startDestwindow_y");
        width   = ParameterExtractor.getIntParamValue(param,"startDestwindow_width");
        height  = ParameterExtractor.getIntParamValue(param,"startDestwindow_height");
        rect    = new Rectangle(x, y, width, height);
        animConf.startDestWindow = rect;

        x       = ParameterExtractor.getIntParamValue(param,"endDestwindow_x");
        y       = ParameterExtractor.getIntParamValue(param,"endDestwindow_y");
        width   = ParameterExtractor.getIntParamValue(param,"endDestwindow_width");
        height  = ParameterExtractor.getIntParamValue(param,"endDestwindow_height");
        rect    = new Rectangle(x, y, width, height);
        animConf.endDestWindow = rect;

        testCasedescription    = ParameterExtractor.getStringParamValue(param,"testCasedescription");
        /********************************************************************************/


        /****** update start and destination rectangle to track the animation **********/
        AnimUtil.updateGridRectangles( animConf.startDestWindow, animConf.endDestWindow);
        /*******************************************************************************/
    }


    public boolean Keydown(java.awt.Event e, int key)
    {

        switch(key)
        {

            case com.nds.core.STBEvent.RED: /*** TestCase failed ***/
                                            testStatus = FAIL;
                                            animScreenObj.displayTestCaseStatus(testStatus);
                                            stall(showStatusWait);
                                    break;

            case com.nds.core.STBEvent.GREEN:   /*** TestCase passed ***/
                                            testStatus = PASS;
                                            animScreenObj.displayTestCaseStatus(testStatus);
                                            stall(showStatusWait);
                                    break;

            case com.nds.core.STBEvent.YELLOW:  /*** To pause or resume animation ***/
                                                if(s_isAnimationDestroyed == false && s_isAnimationStopped == false)
                                                {
                                                    try{
                                                    isPaused = isPaused ? false : true ;
                                                    if(isPaused== true)
                                                    {
                                                        AnimUtil.displayAnimationStatus(" PAUSED ");
                                                        animObj.pause();
                                                        stall(infinitewait);
                                                    }
                                                    else
                                                    {
                                                        AnimUtil.displayAnimationStatus(" RESUMED ");
                                                        animObj.resume();
                                                    }
                                                    }catch(Exception exp){
                                                    String str = isPaused? "pause":"resume";
                                                    System.out.println("WindowAnimation: Failed to "+ str +" the Animation");
                                                    }
                                                }
                                                else
                                                {
                                                    System.out.println("WindowAnimation: The Animation is already stopped");
                                                }
                                            
                                     break;

            case com.nds.core.STBEvent.BLUE:    /*** To repeat the testcase ***/
                                                repeatAnimation(animObj, animConf);
                                     break;
                                    
            case com.nds.core.STBEvent.ONE: /**** Toggle loop play ****/
                                                 s_loopPlay = AnimUtil.toggleLoopPlay(s_loopPlay);
                                     break;
                                     
            case com.nds.core.STBEvent.TWO: /**** Toggle retainLastFrame ****/
                                                s_retainLastFrame = AnimUtil.toggleRetainLastFrameofAnimation(s_retainLastFrame);
                                                System.out.println("WindowAnimation: s_retainLastFrame - "+s_retainLastFrame);
                                     break;
                                     
            case com.nds.core.STBEvent.ZERO:    /**** Destroy Animation ****/
                                                destroyAnimation(animObj);
                                     break;
                                     
            case com.nds.core.STBEvent.CANCEL:  /**** Stop Animation ****/
                                                stopAnimation(animObj);
                                     break;
        }

        return true;
    }


}
 
