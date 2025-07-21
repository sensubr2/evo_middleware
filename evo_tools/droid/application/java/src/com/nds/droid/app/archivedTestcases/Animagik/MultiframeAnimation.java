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
 *  Task/Module Name		:  MultiframeAnimation
 *  File Name           	:  MultiframeAnimation.java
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
import com.nds.droid.app.testcases.Animagik.ImageList;
import com.nds.droid.framework.testapp.KeyHandlerTestCase;
import java.io.IOException;

 
 public  class MultiframeAnimation extends KeyHandlerTestCase implements FileListener, AnimationStatusListener{

        private TestCaseParam tcp 	= null;
        private static Animation animObj = null;
        private static int testStatus = PASS;
        private static boolean isPaused = false;
        private static AnimUtil animScreenObj = new AnimUtil();
        public static MultiFrameAnimationConfiguration animConf = new MultiFrameAnimationConfiguration();;
        public static String testCasedescription = " TEST ";
        public static boolean  showInfo = true ;
        public static Canvas imageCanvas;
        public static TestCaseParam testCaseParam;
        public static int executionWait = 1000 * 60;/* one minute */ 
        public static int fileAcquisitionWait = 1000 * 5, showStatusWait = 1000;
        public static int infinitewait = 1000 * 100; 
        public static boolean s_retainLastFrame = false;
        public static int s_loopPlay = AnimationConfiguration.NO_LOOP_PLAY;
        public static ImageList corefileList = null;
        public static int noOfImages = 0;
        public static int fileAcquisitionCounter = 0;
        public static ImageList imageCanvasList = null;
        public static boolean s_isAnimationDestroyed = false;
        public static boolean s_isAnimationStopped = false; 

        
        public boolean init(String SequenceId, TestCaseParam param) {

        testCaseParam = param;
        animObj = new Animation();
        corefileList = new ImageList();

        /******************* image acquisition and create canvas with image data ******************/
        noOfImages      = ParameterExtractor.getIntParamValue(param,"noOfImages");
        for(int i = 1; i <= noOfImages ; i++)
        {
        CoreFile imageFile = null;
            imageFile = new CoreFile("image"+i+".png", this, FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED);
            try
            {
                imageFile.open();
                corefileList.addImageObj((Object)imageFile);
                System.out.println("image"+i + " successfully opened");
            }
            catch(IOException e)
            {
                fileLoadError(imageFile);
            }
        }
        
        /*****************************************************************************************/


        /******* Acquiring multiframe animation inputs from XML file *******/
        acquiringInputs(param);
        /************************************************************/


        /************** Display **************/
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
        System.out.println("MultiframeAnimation: "+testCasedescription+" - test case status - "+ str);        
    }

    public void animationStatusChanged(Animation animObj, int status)
    {
        s_isAnimationStopped = true;    
        AnimUtil.displayAnimationStatus("STOPPED");
    }


    public void fileStateChanged(CoreFile fileObj, int state)
    {
        if(state == FileListener.FILE_ACQUIRED)
        {
            fileAcquisitionCounter++;
            System.out.println("image"+fileAcquisitionCounter+ " successfully acquired");            
            if( noOfImages <= fileAcquisitionCounter)
            {
                System.out.println("All images are acquired");
            
                createAndAssociateCanvasListToAnimation();
            }
                
        }
    }

    public void fileLoadError(CoreFile fileObj)
    {
        System.out.println("File acquisition failure - " + fileObj.getName());
    }


    public void createAndAssociateCanvasListToAnimation()
    {
        int width = 0, height = 0;
        imageCanvasList = new ImageList();
         animConf.sourceList = new AnimationSource[noOfImages];
        for(int index = 0; index < noOfImages ; index++)
        {
            System.out.println("image"+index+ " createAndAssociateCanvasListToAnimation ");            
            imageCanvas = new Canvas("DYNAMIC_MEMORY", (CoreFile)corefileList.elementAt(index));
            imageCanvasList.addImageObj((Object)imageCanvas);
            width = imageCanvas.getAbsoluteWidth();
            height = imageCanvas.getAbsoluteHeight(); 
            System.out.println("image"+index+ " width - "+width+"height - "+height);
            animConf.sourceList[index] = new AnimationSource((Canvas)imageCanvasList.elementAt(index), new Rectangle(0, 0, width, height));       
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

       /******* display multiframe animation specific configuration parameters **********/

        AnimUtil.drawText("TestCase -> ", "MultiFrame", 0, Color.WHITE);
        AnimUtil.drawText("Description :", testCasedescription, 1, Color.WHITE);

        /*****************************************************************************/        

        /************   display grid rectangle *************/
        animScreenObj.displayTestGridRectangles();
        /***************************************************/
    }


    public void configureAnimation(Animation Obj, MultiFrameAnimationConfiguration configObj)
    {

        try{
        Obj.configure(configObj);
        AnimUtil.displayAnimationStatus("Configured");        
        }catch(Exception e){
        System.out.println("MultiframeAnimation: Failed to configure the Animation");
        }
    }    

    public void reConfigureAnimation(Animation Obj, MultiFrameAnimationConfiguration configObj)
    {

        try{
        Obj.reConfigure(configObj);
        AnimUtil.displayAnimationStatus("Re-Configured");        
        }catch(Exception e){
        System.out.println("MultiframeAnimation: Failed to reConfigure the Animation");
        }
    }    
    

    public void repeatAnimation(Animation Obj, MultiFrameAnimationConfiguration configObj)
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
            System.out.println("MultiframeAnimation: Failed to repeat the Animation, since the animation is paused");
        }
    }

    public void acquiringInputs(TestCaseParam param)
    {
        /***********************   acquiring Animation Inputs  **************************/
        animConf.duration           = ParameterExtractor.getIntParamValue(param,"duration");
        animConf.startX             = ParameterExtractor.getIntParamValue(param,"startX");
        animConf.startY             = ParameterExtractor.getIntParamValue(param,"startY");
        animConf.retainLastFrame    = s_retainLastFrame;
        animConf.loopPlay           = s_loopPlay;
        animConf.width              = ParameterExtractor.getIntParamValue(param,"width");
        animConf.height             = ParameterExtractor.getIntParamValue(param,"height");


        testCasedescription         = ParameterExtractor.getStringParamValue(param,"testCasedescription");
        /********************************************************************************/


        /****** update start and destination rectangle to track the animation **********/
        AnimUtil.updateGridRectangles( new Rectangle(animConf.startX, animConf.startY, animConf.width , animConf.height), new Rectangle(0,0,0,0));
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
                                                    System.out.println("MultiframeAnimation: Failed to "+ str +" the Animation");
                                                    }
                                                }
                                                else
                                                {
                                                    System.out.println("MultiframeAnimation: The Animation is already stopped");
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
 

