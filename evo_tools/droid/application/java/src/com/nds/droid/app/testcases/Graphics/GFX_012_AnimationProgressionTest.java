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
 *  Project Name        	:  GRAPHICS DROID Automation
 *  Task/Module Name   :  Animation Progression Mode Test
 *  File Name           	:  GFX_012_AnimationProgressionTest.java
 *  Author              	:  Jegatheesan
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Graphics;
import java.awt.*;
import java.io.IOException;
import java.util.StringTokenizer;
import com.nds.core.Environment;
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.animation.*;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.KeyHandlerTestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import java.lang.Thread;
import com.nds.core.daVinci.planemanager.PlaneFactory;
import com.nds.core.daVinci.planemanager.*;


public class GFX_012_AnimationProgressionTest extends KeyHandlerTestCase implements AnimationStatusListener
{
        Animator animator;
        BasicAnimation basicAnimation = null;
        AnimationCfg animationConfig = null;
        AnimationDestination animDest = null;
        private static SurfacePlane plane  = null; //PlaneFactory.createSurfacePlane(new Point(0, 0), planeZIndex,  new Dimension(fullScreenArea.width, fullScreenArea.height), 0,  true,   false);     
        AnimationSource source = null;
        Rectangle srcArea = null;
        Canvas animationCanvas = null;
        AbstractEffect[] effectlist = null;
        MoveEffect moveEffect = null;   
        int endX = 600, endY = 100;
        Rectangle initialDisplay = null;
        int duration = 5000;//Animation duration 5 seconds(5000 milli seconds)  
        int loopPlay = 0;
        int progressionType = 0;
        int loopCount = 0;
        boolean retainLastFrame = true;
        boolean isAnimtorActive = false;
        boolean isTestCaseCompleted = false;
        Canvas animationPlaneCanvas = null;
        
        String testCaseName = new String("GFX_012_");// This is used to display test case name in debugs as prefix, ex:GFX_001_FillRectangle
        String animationState = new String(" _ _ _ _ _ _");
        String testCasedescription;
		static int testCaseSequenceCount = 1;
    
        private static int testStatus = PASS;
        private static int showStatusWait = 1000, wait3Seconds = 3000;
        com.nds.core.daVinci.Font f;
        private GraphicsUtil utilObj = new GraphicsUtil();
    
    
        /******* Animation Execution steps constants - begin********/
        public static final short CREATE_CONFIGURE_ANIMATION = 1;
        public static final short CREATE_ANIMAOR = 2;
        public static final short DISPLAY_INITIAL_FRAME_ANIMAOR = 3;
        public static final short START_ANIMATOR = 4;
        public static final short RESTART_ANIMATOR = 5; 
        public static final short STOP_ANIMATOR = 6;
        public static final short HIDE_ANIMATOR = 7;
        public static final short SHOW_ANIMATOR = 8;
        public static final short PAUSE_ANIMATOR = 9;
        public static final short RESUME_ANIMATOR = 10;
        public static final short DESTROY_ANIMATOR= 11;
        public static final short GAP_BETWEEN_EXECUTIONS = 12;
        /******* Animation Execution steps constants - end********/
        
        int stepIndex = 0;/*indexing the step, to cross verify with debugs whether the provided exection is happening or not*/
        int noOfAnimationexecutionSteps = 0;
        int listOfAnimationExecutionSteps[]; 
        int defaultDelay = 100;
    
        public boolean init(String sequenceId, TestCaseParam param) 
          {
	    TestLog.debug(testCaseName+" init()");			  
            String str;
            utilObj.initScreen();
            plane = GraphicsUtil.getPlane();
            animDest = new AnimationDestination(plane);
            animationPlaneCanvas = GraphicsUtil.getCanvas();        
            animationPlaneCanvas.setBrushColor (Color.ORANGE);
            animationPlaneCanvas.fillRect( 0, 0, animationPlaneCanvas.getAbsoluteWidth(), animationPlaneCanvas.getAbsoluteHeight());
            f = new com.nds.core.daVinci.Font("default", 12);
            animationPlaneCanvas.setFont(f);
            animationPlaneCanvas.setTextColor( Color.black);
          
            animationCanvas = new Canvas ("DYNAMIC_MEMORY" ,0,0,100,100);
            animationCanvas.setBrushColor (Color.RED);
            animationCanvas.fillRect(0,0,100,100);
            srcArea = new Rectangle(0,0,100,100);
            
            source = new AnimationSource(animationCanvas, srcArea);
    
            str = Integer.toString(testCaseSequenceCount);
            testCaseName = testCaseName + str + "_MoveAnimation-ProgressionTest: ";
            testCaseSequenceCount++;
            stepIndex = 0;
    
        /**
         * Duration of the animation in milliseconds.
         * The engine will calculate the number of frames based on the duration.
         * Defaults to 0.
         */
    
        /*** start frame - start******/
        initialDisplay = new Rectangle(50, 100, 100, 100);
        endX = 500; endY = 100;
        /*** start frame - end******/
        /**
         * Indicates type of loop play.
         * Default value is set to NO_LOOP_PLAY.
         * @see #NO_LOOP_PLAY
         * @see #LOOP_PLAY_FORWARD
         * @see #LOOP_PLAY_TO_AND_FRO
         */
          loopPlay = AnimationCfg.LOOP_PLAY_FORWARD;
        /**
         * Indicates whether to retain the last frame of the animation on the screen
         * at the end of the animation (both explicit stop and normal end).
         * Defaults to true.
         */
          retainLastFrame = true;
        /**
         * This field indicates the type of acceleration effect applied on
         * animation.
         * Default value is set to PROGRESSION_TYPE_UNIFORM.
         * @see #PROGRESSION_TYPE_UNIFORM
         * @see #PROGRESSION_TYPE_DECELERATION
         * @see #PROGRESSION_TYPE_ACCELERATION
         * @see #PROGRESSION_TYPE_ACCELERATE_DECELERATE
         */
        progressionType = AnimationCfg.PROGRESSION_TYPE_ACCELERATE_DECELERATE;
        /**
         * Indicates the no. of times animation to repeat
         * Default value is set to 0. Default value is considered as infinite loop
         * counter on LOOP_PLAY_FORWARD or LOOP_PLAY_TO_AND_FRO. No effect on
         * NO_LOOP_PLAY.
         */
          loopCount = 1;
        /*******Acquiring move animation inputs from XML file*******/
        acquiringInputs(param);
        /****************************************************/
        TestLog.debug(testCaseName+testCasedescription);
        moveEffect = new MoveEffect(endX, endY);
        effectlist = new AbstractEffect[1];
        effectlist[0] = moveEffect; 
        animationPlaneCanvas.drawText(testCaseName+ testCasedescription, 100, 100);     
        TestLog.debug(testCaseName+"init finished");
        return true;
        }
    
    
        public void execute() {
	    TestLog.debug(testCaseName+" execute()");		
            for(int index = 0; index < noOfAnimationexecutionSteps ; index++)
            {
                executeAnimationStep(listOfAnimationExecutionSteps[index]); 
            }
            stall(duration + wait3Seconds);
            TestLog.debug(testCaseName+"execute finished");
        }
        
        public void unInit() {
	TestLog.debug(testCaseName+" unInit()");		
        if(animator != null)
	{
            destroyAnimator(animator);      
		animator = null;
	}
    
        String str = "Fail";
        setResult(testStatus);
        if(testStatus == PASS )
            str = "Pass";
        if(f != null)
            f.dispose();
        if(animationCanvas != null)
            animationCanvas.dispose();
        GraphicsUtil.hidePlane();
        stall(showStatusWait);
        TestLog.debug(testCaseName+"unInit finished");
        }
            

	public boolean Keydown(java.awt.Event e, int key) {	
	return true;
	}
		
        public void animationStatusChanged(AbstractAnimation animObj,int status)
        {
            if(status == AnimationStatusListener.ANIMATION_STATUS_STARTED)
            {
			TestLog.debug(testCaseName+"Animation Started "+status);
            }
            else if(status == AnimationStatusListener.ANIMATION_STATUS_STOPPED  )
            {
                TestLog.debug(testCaseName+" Animation Stopped "+status);
            }
		else if(status == AnimationStatusListener.ANIMATION_STATUS_PAUSED	)
		{
			TestLog.debug(testCaseName+" Animation Paused "+status);
		}
		else if(status == AnimationStatusListener.ANIMATION_STATUS_DESTROYED	)
		{
			TestLog.debug(testCaseName+" Animation Destroyed "+status);
		}
        }
    
       
       AnimationCfg createAnimationConfiguration(AbsAnimationSource source,
                AbstractEffect[] effectlist, int durationInMS,
                Rectangle initialDisplay, int loopPlayMode, int progressionType,
                int loopCount, boolean retainLastFrame,
                AbsAnimationDest destinationWindow)
       {
            AnimationCfg animationConfig = null;
            try{
                animationConfig = new AnimationCfg(source, effectlist, durationInMS, initialDisplay, loopPlayMode, progressionType, loopCount, retainLastFrame, destinationWindow);
            }catch(AnimationCfgException e)
            {
                testStatus = FAIL;
                TestLog.debug(testCaseName+"createAnimationConfiguration  failed!!!!!");    
            }
            return animationConfig;
       }
       
       void configureBasicAnimation(BasicAnimation basicAnimation, AnimationCfg animationConfig)
       {
        if(basicAnimation != null && animationConfig != null)
        {
            try{
            basicAnimation.configure(animationConfig);
		basicAnimation.setCallback(this, 0X3F); /* registered for all animation state and oob events*/
            }catch(AnimationException e)
            {
                testStatus = FAIL;      
                TestLog.debug(testCaseName+"configuring BasicAnimtion  failed!!!!!");   
            }
        }
       }
    
       void reconfigureBasicAnimation(BasicAnimation basicAnimation, AnimationCfg animationConfig)
       {
            try{
            basicAnimation.reConfigure(animationConfig, false);
            }catch(AnimationException e)
            {
                testStatus = FAIL;      
                TestLog.debug(testCaseName+"reconfiguring BasicAnimtion  failed!!!!!"); 
            }
       }
    
       Animator createAnimator(BasicAnimation basicAnimation)
       {
            Animator animator = null;
            if(basicAnimation != null)
            {
                try{
                animator = AnimatorFactory.createAnimator(basicAnimation);  
                isAnimtorActive = true;
                }catch(AnimationException e)
                {
                    testStatus = FAIL;          
                    TestLog.debug(testCaseName+"createAnimator  failed!!!!!");  
                }
            }
            return animator;
       }
       
        void diplayInitialFrame(Animator animator)
        {
            if(animator != null)
            {
                try {
                    animator.displayIntialFrame();
                } catch (AnimationException e) {
                    testStatus = FAIL;          
                    TestLog.debug(testCaseName+"diplayInitialFrame  failed!!!!!");  
                }
            }
        }
    
       void startAnimator(Animator animator)
       {
            if(animator != null)
            {
                try{
                animator.start();
                animationState = "Started";
                isAnimtorActive = true;
                } catch(AnimationException e)
                {
                    testStatus = FAIL;
                    TestLog.debug(testCaseName+"Animator start failed!!!!!");
                }      
            }
       }
    
       void pauseAnimator(Animator animator)
       {
           if(animator != null)
           {
                try{
                animator.pause();
                animationState = "Paused";
                isAnimtorActive = true;
                } catch(AnimationException e)
                {
                    testStatus = FAIL;
                    TestLog.debug(testCaseName+"Animator start failed!!!!!");
                }      
            }
       }
    
       void resumeAnimator(Animator animator)
       {
           if(animator != null)
           {
            try{
            animator.resume();
            animationState = "Resume";
            isAnimtorActive = true;
            } catch(AnimationException e)
            {
                testStatus = FAIL;
                TestLog.debug(testCaseName+"Animator resume failed!!!!!");
            }      
           }
       }
       
       void restartAnimator(Animator animator)
       {
           if(animator != null)
           {
            try{
            animator.restart();
            isAnimtorActive = true;
            animationState = "ReStarted";
            } catch(AnimationException e)
            {
                testStatus = FAIL;
                TestLog.debug(testCaseName+"Animator restart failed!!!!!");
            }      
           }
       }
    
       void stopAnimator(Animator animator)
       {
           if(animator != null)
           {
            try{
            animator.stop();
            animationState = "Stopped";
            isAnimtorActive = true;
            } catch(AnimationException e)
            {
                testStatus = FAIL;
                TestLog.debug(testCaseName+"Animator stop failed!!!!!");
            }      
           }
       }
       
       void hideAnimator(Animator animator)
       {
           if(animator != null)
           {
            try{
            animator.hide();
            animationState = "Hidden";
            isAnimtorActive = true;
            } catch(AnimationException e)
            {
                testStatus = FAIL;
                TestLog.debug(testCaseName+"Animator hide failed!!!!!");
            }      
           }
       }
    
       void showAnimator(Animator animator)
       {
           if(animator != null)
           {  
            try{
            animator.show();
            animationState = "Shown";
            isAnimtorActive = true;
            } catch(AnimationException e)
            {
                testStatus = FAIL;
                TestLog.debug(testCaseName+"Animator show failed!!!!!");
            }      
           }
       }
       
       void destroyAnimator(Animator animator)
       {
           if(animator != null)
           {
            try{
            animator.destroy();
            isAnimtorActive = false;
            animationState = "Destroyed";
            } catch(AnimationException e)
            {
                testStatus = FAIL;
                TestLog.debug(testCaseName+"Animator destroy failed!!!!!");
            }      
           }
       }
    
    
    void executeAnimationStep(int step)
    {
        stepIndex++;
        switch(step)
        {
            case CREATE_CONFIGURE_ANIMATION:
                    animationConfig = createAnimationConfiguration(source,
                                                                    effectlist,
                                                                    duration,
                                                                    initialDisplay,
                                                                    loopPlay,
                                                                    progressionType,
                                                                    loopCount,
                                                                    retainLastFrame,
                                                                    animDest);
                    /***Create Basic Animation  - *******/
                    basicAnimation = new BasicAnimation();
                    /**** configure basic animaton -  ****/
                    configureBasicAnimation(basicAnimation, animationConfig);
                    TestLog.debug(testCaseName+stepIndex+". executeAnimationStep = " + step +" CREATE_CONFIGURE_ANIMATION");
                break;
            case CREATE_ANIMAOR:
                    /** create Animator - ***/
                    animator = createAnimator(basicAnimation);
                TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" CREATE_ANIMAOR");         
                break;
            case DISPLAY_INITIAL_FRAME_ANIMAOR:
                diplayInitialFrame(animator);
                TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" DISPLAY_INITIAL_FRAME_ANIMAOR");          
                break;          
            case START_ANIMATOR:
                startAnimator(animator);
                TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" START_ANIMATOR");         
                break;          
            case RESTART_ANIMATOR:
                restartAnimator(animator);
                TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" RESTART_ANIMATOR");           
                break;          
            case STOP_ANIMATOR:
                stopAnimator(animator);
                TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" STOP_ANIMATOR");          
                break;          
            case HIDE_ANIMATOR:
                hideAnimator(animator);
                TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" HIDE_ANIMATOR");          
                break;          
            case SHOW_ANIMATOR:
                showAnimator(animator);
                TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" SHOW_ANIMATOR");          
                break;          
            case PAUSE_ANIMATOR:
                pauseAnimator(animator);
                TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" PAUSE_ANIMATOR");         
                break;          
            case RESUME_ANIMATOR:
                resumeAnimator(animator);
                TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" RESUME_ANIMATOR");            
                break;          
            case DESTROY_ANIMATOR:
                destroyAnimator(animator);
		animator = null;
		TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" DESTROY_ANIMATOR");			
                break;
            case GAP_BETWEEN_EXECUTIONS:
                /*find and add delay here*/
                delay(defaultDelay);
                TestLog.debug(testCaseName+stepIndex+".executeAnimationStep = " + step +" GAP_BETWEEN_EXECUTIONS - " + defaultDelay);           
                break;          
            default: TestLog.debug(testCaseName+"invalid Animation step = "+step);
        }
    }
    
    public void acquiringInputs(TestCaseParam param)
    {
        
        String str = " ";
        /***********************   acquiring Animation Inputs  from XML **************************/
        duration = ParameterExtractor.getIntParamValue(param,"duration");
        progressionType  = ParameterExtractor.getIntParamValue(param,"progressionType");
	loopPlay  = ParameterExtractor.getIntParamValue(param,"loopPlay");        
        loopCount = ParameterExtractor.getIntParamValue(param,"loopCount");
        testCasedescription = ParameterExtractor.getStringParamValue(param,"testCasedescription");
        noOfAnimationexecutionSteps = ParameterExtractor.getIntParamValue(param,"noOfAnimationexecutionSteps");
        defaultDelay = duration / noOfAnimationexecutionSteps;
        listOfAnimationExecutionSteps = new int[noOfAnimationexecutionSteps];
        for(int index = 0; index < noOfAnimationexecutionSteps; index++)
        {
            listOfAnimationExecutionSteps[index] = ParameterExtractor.getIntParamValue(param,"AnimationExecutionStep"+Integer.toString(index+1));
        }
    }
        public void delay(int milliseconds)
        {
		for(int i =0; i< 1000000; )
		{
			i++;
            }
	
        }
       
    }
    

