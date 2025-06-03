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
 *  Task/Module Name		:  MoveAnimation
 *  File Name           	:  MoveAnimation.java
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

 
 public  class MoveAnimation extends KeyHandlerTestCase implements FileListener, AnimationStatusListener{

        private TestCaseParam tcp 	= null;
        private static Animation animObj = null;
        private static int testStatus = PASS;
        private static boolean isPaused = false;
        private static AnimUtil animScreenObj = new AnimUtil();
        public static MoveAnimationConfiguration animConf = new MoveAnimationConfiguration();;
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


        /*******Acquiring move animation inputs from XML file*******/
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
        System.out.println("MoveAnimation: "+testCasedescription+" - test case status - "+ str);        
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
        int x = 200,  y = 100;
        /*****************Initialise screen and display base configuration*****************/
        animScreenObj.InitScreen();
        animScreenObj.displayBaseAnimationConfiguration(animConf, x, y);
        /***********************************************************************************/

       /******* display move animation specific configuration parameters **********/
        String endX = String.valueOf(animConf.endX);
        String endY = String.valueOf(animConf.endY);

        AnimUtil.drawText("TestCase -> ", "Move Animation", 0, Color.WHITE);
        AnimUtil.drawText("Description :", testCasedescription, 1, Color.WHITE);

        AnimUtil.drawText("endX :", endX, 10, textColor);
        AnimUtil.drawText("endY :", endY, 11, textColor);
        /*****************************************************************************/        

        /************   display grid rectangle *************/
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
        System.out.println("MoveAnimation: Failed to start the Animation");
        }

        stall(infinitewait);
    }

    public void configureAnimation(Animation Obj, MoveAnimationConfiguration configObj)
    {

        try{
        Obj.configure(configObj);
        AnimUtil.displayAnimationStatus("Configured");        
        }catch(Exception e){
        System.out.println("MoveAnimation: Failed to configure the Animation");
        }
    }    

    public void reConfigureAnimation(Animation Obj, MoveAnimationConfiguration configObj)
    {

        try{
        Obj.reConfigure(configObj);
        AnimUtil.displayAnimationStatus("Re-Configured");        
        }catch(Exception e){
        System.out.println("MoveAnimation: Failed to reConfigure the Animation");
        }
    }    
    

    public void repeatAnimation(Animation Obj, MoveAnimationConfiguration configObj)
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
            System.out.println("MoveAnimation: Failed to repeat the Animation, since the animation is paused");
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
            System.out.println("MoveAnimation: Failed to destroy the Animation");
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
            System.out.println("MoveAnimation: Failed to stop the Animation");
        }
    }



    public void acquiringInputs(TestCaseParam param, MoveAnimationConfiguration animConf )
    {
        /***********************   acquiring Animation Inputs  from XML **************************/
        animConf.duration           = ParameterExtractor.getIntParamValue(param,"duration");
        animConf.startX             = ParameterExtractor.getIntParamValue(param,"startX");
        animConf.startY             = ParameterExtractor.getIntParamValue(param,"startY");
        animConf.retainLastFrame    = s_retainLastFrame;
        animConf.loopPlay           = s_loopPlay;
        animConf.width              = ParameterExtractor.getIntParamValue(param,"width");
        animConf.height             = ParameterExtractor.getIntParamValue(param,"height");

        animConf.endX               = ParameterExtractor.getIntParamValue(param,"endX");
        animConf.endY               = ParameterExtractor.getIntParamValue(param,"endY");

        testCasedescription         = ParameterExtractor.getStringParamValue(param,"testCasedescription");
        /********************************************************************************/


        /****** update start and destination rectangle to track the animation **********/
        AnimUtil.updateGridRectangles( new Rectangle(animConf.startX, animConf.startY, animConf.width , animConf.height), new Rectangle(animConf.endX, animConf.endY, animConf.width , animConf.height));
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
                                                    System.out.println("MoveAnimation: Failed to "+ str +" the Animation");
                                                    }
                                                }
                                                else
                                                {
                                                    System.out.println("MoveAnimation: The Animation is already stopped");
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
                                                destroyAnimation(animObj);
                                     break;
                                     
            case com.nds.core.STBEvent.CANCEL:  /**** Stop Animation ****/
                                                stopAnimation(animObj);
                                     break;
        }

        return true;
    }

   

}
 
