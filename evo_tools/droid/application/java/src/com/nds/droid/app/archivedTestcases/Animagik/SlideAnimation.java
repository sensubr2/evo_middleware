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
 *  Task/Module Name		:  SlideAnimation
 *  File Name           	:  SlideAnimation.java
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

 
 public  class SlideAnimation extends KeyHandlerTestCase implements FileListener, AnimationStatusListener{

        private TestCaseParam tcp 	= null;
        private static Animation animObj = null;
        private static int testStatus = PASS;
        private static boolean isPaused = false;
        private static AnimUtil animScreenObj = new AnimUtil();
        public static SlideAnimationConfiguration animConf = new SlideAnimationConfiguration();;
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


        /*******Acquiring slide animation inputs from XML file*******/
        acquiringInputs(param);
        /************************************************************/		


        /**************Display **************/
        displayParameters();
        /************************************/


        int listnerMask = AnimationStatusListener.ANIMATION_STATUS_STOPPED;
        Animation.installAnimationStatusListener(this, listnerMask);

        /**********Wait for some time, to ensure the image is acquired***********/
        stall(fileAcquisitionWait);
        /***********************************************************************/
        return true;

    }

    public void execute() {
        configureAnimation(animObj, animConf);
        AnimUtil.startAnimation(animObj);
        s_isAnimationStopped = false; 
        stall(infinitewait);
    }

    public void unInit() {
        String str = "FAIL";
        setResult(testStatus);
        AnimUtil.destroyAnimation(animObj);
        s_isAnimationDestroyed = true;
        isPaused = false;  
        AnimUtil.clearScreen();
        imageCanvas.dispose(); 
        if(testStatus == PASS )
            str = "PASS";
        System.out.println("SlideAnimation: "+testCasedescription+" - test case status - "+ str);        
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

        if(imageData != null)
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

    }


    public void displayParameters()
    {
        Color textColor = new Color(127, 127, 127, 255);
        int x = 50,  y = 50;
        String space = "  ";
        /*****************Initialise screen and display base configuration*****************/
        animScreenObj.InitScreen();
        animScreenObj.displayBaseAnimationConfiguration(animConf, x, y);
        /***********************************************************************************/

       /******* display slide animation specific configuration parameters **********/
        Rectangle viewport= new Rectangle(animConf.viewport);
        String slideAction = String.valueOf(animConf.slideAction);
        String slideDirection = String.valueOf(animConf.slideDirection);
        String viewport_x      = String.valueOf(viewport.x);
        String viewport_y      = String.valueOf(viewport.y);
        String viewport_width  = String.valueOf(viewport.width);
        String viewport_height = String.valueOf(viewport.height);


        AnimUtil.drawText("TestCase -> ", "SLIDE", 0, Color.WHITE);
        AnimUtil.drawText("Description :", testCasedescription, 1, Color.WHITE);

        AnimUtil.drawText("slideAction :", slideAction, 10, textColor);
        AnimUtil.drawText("slideDirection :", slideDirection, 11, textColor);
        AnimUtil.drawText("viewport :", viewport_x+space+viewport_y+space+viewport_width+space+viewport_height, 12, textColor);
        /*****************************************************************************/        

        /************   display grid rectangle *************/
        animScreenObj.displayTestGridRectangles();
        /***************************************************/
    }



    public void configureAnimation(Animation Obj, SlideAnimationConfiguration configObj)
    {

        try{
        Obj.configure(configObj);
        AnimUtil.displayAnimationStatus("Configured");        
        }catch(Exception e){
        System.out.println("SlideAnimation: Failed to configure the Animation");
        }
    }    

    public void reConfigureAnimation(Animation Obj, SlideAnimationConfiguration configObj)
    {

        try{
        Obj.reConfigure(configObj);
        AnimUtil.displayAnimationStatus("Re-Configured");        
        }catch(Exception e){
        System.out.println("SlideAnimation: Failed to reConfigure the Animation");
        }
    }    
    

    public void repeatAnimation(Animation Obj, SlideAnimationConfiguration configObj)
    {
        acquiringInputs(testCaseParam);
        if(isPaused == false)
        {
            /*  step1: stop the animation   */
            if(s_isAnimationStopped == false)
            {
                AnimUtil.stopAnimation(Obj);
                s_isAnimationStopped = true;
                isPaused = false;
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
            AnimUtil.startAnimation(Obj);
            s_isAnimationStopped = false;
            stall(infinitewait);
            AnimUtil.displayAnimationStatus("STARTED[Repeated]");
        }
        else
        {
            System.out.println("SlideAnimation: Failed to repeat the Animation, since the animation is paused");
        }
    }

    
    public void acquiringInputs(TestCaseParam param)
    {

    int x,y,width,height;
        /***********************   acquiring Animation Inputs  **************************/
        animConf.duration           = ParameterExtractor.getIntParamValue(param,"duration");
        animConf.startX             = ParameterExtractor.getIntParamValue(param,"startX");
        animConf.startY             = ParameterExtractor.getIntParamValue(param,"startY");
        animConf.retainLastFrame    = s_retainLastFrame;
        animConf.loopPlay           = s_loopPlay;
        animConf.width              = ParameterExtractor.getIntParamValue(param,"width");
        animConf.height             = ParameterExtractor.getIntParamValue(param,"height");

        animConf.slideAction        = ParameterExtractor.getIntParamValue(param,"slideAction");
        animConf.slideDirection     = ParameterExtractor.getIntParamValue(param,"slideDirection");
        x       = ParameterExtractor.getIntParamValue(param,"viewport_x");
        y       = ParameterExtractor.getIntParamValue(param,"viewport_y");
        width   = ParameterExtractor.getIntParamValue(param,"viewport_width");
        height  = ParameterExtractor.getIntParamValue(param,"viewport_height");
        Rectangle rect = new Rectangle(x, y, width, height);
        animConf.viewport = rect;	

        testCasedescription         = ParameterExtractor.getStringParamValue(param,"testCasedescription");
        /********************************************************************************/


        /****** update start and destination rectangle to track the animation **********/
        AnimUtil.updateGridRectangles( animConf.viewport, new Rectangle(0,0,0,0));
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
                                                    System.out.println("SlideAnimation: Failed to "+ str +" the Animation");
                                                    }
                                                }
                                                else
                                                {
                                                    System.out.println("SlideAnimation: The Animation is already stopped");
                                                }
                                            
                                     break;

            case com.nds.core.STBEvent.BLUE:/*** To repeat the testcase ***/
                                            repeatAnimation(animObj, animConf);
                                    break;
                                    
            case com.nds.core.STBEvent.ONE: /**** Toggle loop play ****/
                                          s_loopPlay = AnimUtil.toggleLoopPlay(s_loopPlay);
                                     break;
                                     
            case com.nds.core.STBEvent.TWO: /**** Toggle retainLastFrame ****/
                                            s_retainLastFrame = AnimUtil.toggleRetainLastFrameofAnimation(s_retainLastFrame);
                                     break;                                     
            case com.nds.core.STBEvent.ZERO:    /**** Destroy Animation ****/
                                                AnimUtil.destroyAnimation(animObj);
                                                s_isAnimationDestroyed = true;
                                                isPaused = false; 
                                     break;
                                     
            case com.nds.core.STBEvent.CANCEL:  /**** Stop Animation ****/
                                                AnimUtil.stopAnimation(animObj);
                                                s_isAnimationStopped = true;
                                                isPaused = false;
                                     break;
        }

        return true;
    }


}

