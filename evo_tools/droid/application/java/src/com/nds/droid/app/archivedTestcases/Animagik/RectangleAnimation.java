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
 *  Task/Module Name		:  RectangleAnimation
 *  File Name           	:  RectangleAnimation.java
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


 
 public  class RectangleAnimation extends KeyHandlerTestCase implements  AnimationStatusListener{

        private TestCaseParam tcp = null;
        private static Animation animObj = null;
        private static int testStatus = PASS;
        private static boolean isPaused = false;
        private static AnimUtil animScreenObj = new AnimUtil();
        public  static RectangleAnimationConfiguration animConf = new RectangleAnimationConfiguration();;
        public static String testCasedescription = " TEST ";
        public static boolean  showInfo = true ;
        public static boolean s_retainLastFrame = false;
        public static int s_loopPlay = AnimationConfiguration.NO_LOOP_PLAY;  
        public static boolean s_isAnimationDestroyed = false;
        public static boolean s_isAnimationStopped = false;     
        public static TestCaseParam testCaseParam;
        public static int  showStatusWait = 1000;
        public static int infinitewait = 1000 * 100; 

        public boolean init(String SequenceId, TestCaseParam param) {

        testCaseParam = param;
        animObj = new Animation();
      

        /*******Acquiring Rectangle animation inputs from XML file*******/
        acquiringInputs(param);
        /************************************************************/


        /**************Display **************/
        displayParameters();
        /************************************/


        int listnerMask = AnimationStatusListener.ANIMATION_STATUS_STOPPED;
        Animation.installAnimationStatusListener(this, listnerMask);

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
        if(testStatus == PASS )
            str = "PASS";
        System.out.println("RectangleAnimation: "+testCasedescription+" - test case status - "+ str);        
    }

    public void animationStatusChanged(Animation animObj, int status)
    {
        s_isAnimationStopped = true;    
        AnimUtil.displayAnimationStatus("STOPPED");
    }



    public void displayParameters()
    {
        Color textColor = new Color(127, 127, 127, 255);


        /************** Initialise screen *************/        
        animScreenObj.InitScreen(); 
        /**********************************************/

        
       /************** display Rectangle animation specific configuration parameters ***************/
        String space = "  ";

        AnimUtil.drawText("TestCase -> ", "RECTANGLE", 0,  Color.WHITE);
        AnimUtil.drawText("Description :", testCasedescription, 1,  Color.WHITE);

        /**************** Display base animation configuration*********/
        String RetainFrame	=   String.valueOf(animConf.retainLastFrame);
        String LoopPlay     =   (animConf.loopPlay == 0) ?"NO_LOOP_PLAY":(animConf.loopPlay == 1)?"FORWARD_LOOP_PLAY":"REVERSE_LOOP_PLAY";
        String Duration     =   String.valueOf(animConf.duration);

        AnimUtil.drawText("RetainFrame :", RetainFrame, 3, textColor);
        AnimUtil.drawText("LoopPlay :", LoopPlay, 4, textColor);
        AnimUtil.drawText("Duration :", Duration, 5, textColor);
        /****************************************************************/
 
        Rectangle startDestRect= new Rectangle(animConf.startDestRect);
        Rectangle endDestRect  = new Rectangle(animConf.endDestRect);

        String startcolor           = String.valueOf(animConf.startColor);
        String endcolor             = String.valueOf(animConf.endColor);
        String startDestRect_x      = String.valueOf(startDestRect.x);
        String startDestRect_y      = String.valueOf(startDestRect.y);
        String startDestRect_width  = String.valueOf(startDestRect.width);
        String startDestRect_height = String.valueOf(startDestRect.height);

        String endDestRect_x        = String.valueOf(endDestRect.x);
        String endDestRect_y        = String.valueOf(endDestRect.y);
        String endDestRect_width    = String.valueOf(endDestRect.width);
        String endDestRect_height   = String.valueOf(endDestRect.height);
       

        AnimUtil.drawText("startColor :", startcolor, 7,textColor);

        AnimUtil.drawText("endColor :", endcolor,8,textColor);

        AnimUtil.drawText("Rectangle ", "x "+space+"y "+space+"w "+space+"h ", 9, textColor);

        AnimUtil.drawText("startDestRect :", startDestRect_x+space+startDestRect_y+space+startDestRect_width+space+startDestRect_height, 10, textColor);

        AnimUtil.drawText("endDestRect_x :", endDestRect_x+space+endDestRect_y+space+endDestRect_width+space+endDestRect_height, 11, textColor);
        /***********************************************************************************************/

        /************   display grid rectangle  *************/
        animScreenObj.displayTestGridRectangles();        
        /***************************************************/
        
    }


    public void configureAnimation(Animation Obj, RectangleAnimationConfiguration configObj)
    {

        try{
        Obj.configure(configObj);
        AnimUtil.displayAnimationStatus("Configured");        
        }catch(Exception e){
        System.out.println("RectangleAnimation: Failed to configure the Animation");
        }
    }    

    public void reConfigureAnimation(Animation Obj, RectangleAnimationConfiguration configObj)
    {

        try{
        Obj.reConfigure(configObj);
        AnimUtil.displayAnimationStatus("Re-Configured");        
        }catch(Exception e){
        System.out.println("RectangleAnimation: Failed to reConfigure the Animation");
        }
    }    
    

    public void repeatAnimation(Animation Obj, RectangleAnimationConfiguration configObj)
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
            System.out.println("RectangleAnimation: Failed to repeat the Animation, since the animation is paused");
        }
    }

    
    public void acquiringInputs(TestCaseParam param)
    {
        int x, y, width, height,start_R,start_G,start_B,start_A,end_R,end_G,end_B,end_A;
        

        /***********************   acquiring Animation Inputs  **************************/
        animConf.duration           = ParameterExtractor.getIntParamValue(param,"duration");
        animConf.retainLastFrame    = s_retainLastFrame;
        animConf.loopPlay           = s_loopPlay;

        start_R      = ParameterExtractor.getIntParamValue(param,"startColor_R");
        start_G      = ParameterExtractor.getIntParamValue(param,"startColor_G");
        start_B      = ParameterExtractor.getIntParamValue(param,"startColor_B");
        start_A      = ParameterExtractor.getIntParamValue(param,"startColor_A");
        Color color = new Color(start_R, start_G ,start_B, start_A);
        animConf.startColor = color;

        end_R      = ParameterExtractor.getIntParamValue(param,"endColor_R");
        end_G      = ParameterExtractor.getIntParamValue(param,"endColor_G");
        end_B      = ParameterExtractor.getIntParamValue(param,"endColor_B");
        end_A      = ParameterExtractor.getIntParamValue(param,"endColor_A");
        color  =  new Color(end_R, end_G, end_B, end_A);
        animConf.endColor = color;

        x       = ParameterExtractor.getIntParamValue(param,"startDestwindow_x");
        y       = ParameterExtractor.getIntParamValue(param,"startDestwindow_y");
        width   = ParameterExtractor.getIntParamValue(param,"startDestwindow_width");
        height  = ParameterExtractor.getIntParamValue(param,"startDestwindow_height");
        Rectangle rect = new Rectangle(x, y, width, height);
        animConf.startDestRect = rect;	

        x       = ParameterExtractor.getIntParamValue(param,"endDestwindow_x");
        y       = ParameterExtractor.getIntParamValue(param,"endDestwindow_y");
        width   = ParameterExtractor.getIntParamValue(param,"endDestwindow_width");
        height  = ParameterExtractor.getIntParamValue(param,"endDestwindow_height");
        rect = new Rectangle(x, y, width, height);
        animConf.endDestRect = rect;

        testCasedescription    = ParameterExtractor.getStringParamValue(param,"testCasedescription");
        /********************************************************************************/


        /****** update start and destination rectangle to track the animation **********/
        AnimUtil.updateGridRectangles( animConf.startDestRect, animConf.endDestRect);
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

            case com.nds.core.STBEvent.GREEN: /*** TestCase passed ***/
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
                                                    System.out.println("RectangleAnimation: Failed to "+ str +" the Animation");
                                                    }
                                                }
                                                else
                                                {
                                                    System.out.println("RectangleAnimation: The Animation is already stopped");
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
                                                System.out.println("RectangleAnimation: s_retainLastFrame - "+s_retainLastFrame);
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
 

