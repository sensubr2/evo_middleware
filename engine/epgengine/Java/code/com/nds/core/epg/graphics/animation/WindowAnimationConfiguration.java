/* ******************************************************************************
 * Copyright © 2009: NDS Limited                                                *
 *                                                                              *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                              *
 *                                                                              *
 * The copyright of this code and related documentation together with any other *
 * associated intellectual property rights are vested in NDS Limited and may not*
 * be used except in accordance with the terms of the licence that you have     *
 * entered into with NDS Limited. Use of this material without an express       *
 * licence from NDS Limited shall be an infringement of copyright and any other *
 * intellectual property rights that may be incorporated with this material.    *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  AnimationEngine                                      *
 *  File Name           :  WindoAnimationConfiguration.java                     *
 *  Author              :                                                       *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Configuration for Window animation.                  *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:   1.0  $$Author:           $$Date:   Sep 20 2008 15:30:00  $     *
 *                                                                              *
 ****************************************************************************** */


package com.nds.core.epg.graphics.animation;

import java.awt.Rectangle;


/**
 * The configuration class for Window animations.
 * 
 * <P>
 * Using the window animation, destination window of the animation can be transformed (moved, resized, 
 * etc.,). Source window of the animation can also be controlled in window animation. 
 * The specified <code>startSourceWindow</code> and 
 * <code>endSourceWindow</code> represents the pixel area of the <i>source 
 * Canvas</i> to be considered for the animation. The window to be considered for the
 * animation gradually transforms from <code>startSourceWindow</code> to <code>endSourceWindow</code> during 
 * the animation. 
 * Similarly, the specified <code>startDestWindow </code> and 
 * <code>endDestWindow</code> represent the corresponding pixel area in the 
 * display to be considered for the animation. The window to be considered for 
 * animation gradually transforms from <code>startDestWindow </code> to <code>endDestWindow</code> during 
 * the animation. 
 * 
 * <b> At any point of time during the animation, current frame of Source Window will be 
 * fitted (shrinked/stretched) into the current Destination Window.</b>
 *
 * The window animation provides flexibility to the application to produce a variety 
 * of animation effects like wipe, pan, shrink, stretch , zoom etc.,
 *
 *<H3>Example code:</H3>
 * 
 * <PRE>
 *  import java.awt.*;
 *  import com.nds.core.epg.graphics.animation.*;
 *  
 *  public class MyAnimApp implements AnimationStatusListener
 *  {   
 *      private Canvas imageBuffer = null;
 *      
 *      public MyAnimApp()
 *      {
 *          //Creating an offscreen canvas for drawing animation source
 *          imageBuffer = new Canvas("OFFSCREEN_CANVAS", 100, 100, 100, 100);
 *          //Drawing a solid color filled rectangle
 *          imageBuffer.setBrushColor(Color.RED);
 *          imageBuffer.fillRect(0, 0, 100, 100);
 *      }   
 *      
 *      public void showWipeAnimation()
 *      {
 *          
 *          //Creating a Window configuration object for wipe effect
 *          WindowAnimationConfiguration animConf = new WindowAnimationConfiguration();
 *          //Associating the imageBuffer canvas as the source for animation
 *          animConf.source             = new AnimationSource(imageBuffer, 
 *                                                  new Rectangle(0, 0, 100, 100));
 *          animConf.duration            = 3000; //3 seconds timeline
 *          animConf.startSourceWindow   = new  Rectangle( 0, 0, 10, 100);  
 *          animConf.endSourceWindow     = new  Rectangle( 0, 0, 100, 100);
 *          animConf.startDestWindow     = new  Rectangle (50, 50, 10, 100);
 *          animConf.endDestWindow       = new  Rectangle (50, 50, 100, 100);    
 *          animConf.retainLastFrame     = true; // Retains the last frame on the animation plane
 *          
 *          //Animation instance
 *          Animation animObj = new Animation();
 *          
 *          //Configuring the animation
 *          animObj.configure(animConf);
 *          
 *          //Install the animation status listener
 *          Animation.installAnimationStatusListener(this,AnimationStatusListener.ANIMATION_STATUS_STOPPED);
 *          
 *          //Play the animation
 *          animObj.start();
 *      }
 *  
 *      public void animationStatusChanged(Animation animObj, short status) 
 *      {
 *          switch (status) 
 *          {
 *              case AnimationStatusListener.ANIMATION_STATUS_STOPPED:
 *                          
 *                          //Destroy the animation, to free resources
 *                          animObj.destroy();
 *                          break;
 *              default:
 *                          break;
 *          }
 *      }
 *  }
 *
 * </PRE>

 
 * </P>
 */

public class WindowAnimationConfiguration extends AnimationConfiguration 
{
    /**
    * The area from source canvas that will be shown as a first 
    * frame of the animation.
    */
    public  Rectangle startSourceWindow = null;

    /**
    * The area from source canvas that will be shown as the last 
    * frame of the animation.
    */
    public Rectangle endSourceWindow = null;

    /**
    * The area in the animation plane where the first frame, the <code>startSourceWindow</code>, of the animation is shown.
    */
    public Rectangle startDestWindow = null;

    /**
    * The area in the animation plane where the last frame, the <code>endSourceWindow</code>, of the animation is shown.
    */
    public Rectangle endDestWindow = null;

    
    
    public WindowAnimationConfiguration()
    {
        // Default constructor
        this.animationType = AnimationConfiguration.WINDOW_ANIMATION;

    }
}

