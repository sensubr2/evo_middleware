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
 *  File Name           :  RectangleAnimationConfiguration.java                     *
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

//TODO

package com.nds.core.epg.graphics.animation;

import  java.awt.Color;
import  java.awt.Rectangle;


/** 
* The configuration class for Rectangle animations.
* 
* <P>
* Using rectangle animation, a filled rectangle can be animated and controlled on the 
* display. 
*
* The specified <code>startDestRect </code> and <code>endDestRect</code> 
* represents the corresponding pixel area in the display to be considered for 
* the animation. The size and position of the rectangle gradually transforms 
* from <code>startDestRect</code> to <code>endDestRect</code> during the animation.
*
* The specified <code>startColor</code> and <code>endColor</code> are 
* used to generate the intermediate color of rectangle frames to 
* achieve color transistion effect during animation.  The Colors provided could
* have different translucency level (Alpha) for achieving Fade In/Out effect.
* 
* Since rectangle animation works with start and end configuration, for area and color, the following
* effects can be achieved - Fade In/Out rectangle, Zoom In/Out rectangle, Move rectangle 
* and the combination of all these.
* 
*<H3>Example Code:</H3>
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
*          ....
*      }   
*      
*      public void showRectangleAnimation()
*      {
*          
*          //Creating a Rectangle configuration object 
*          RectangleAnimationConfiguration animConf = new RectangleAnimationConfiguration(); *         
*          animConf.duration        = 3000; //3 seconds timeline
*          animConf.startDestRect   = new  Rectangle( 0, 0, 10, 100);   
*          animConf.endDestRect     = new  Rectangle( 0, 0, 100, 100);
*          animConf.startColor      = Color.RED; 
*          animConf.endColor        = Color.BLACK; //Keep endColor same as startColor for single color rectangle animation    
*          animConf.retainLastFrame = true; //Retains the last frame on the animation plane
*          
*          //Animation instance
*          Animation animObj = new Animation();
*          
*          //Configuring the animation
*          animObj.configure(animConf);
*          
*          //Install the animation status listener
*          Animation.installAnimationStatusListener(this , AnimationStatusListener.ANIMATION_STATUS_STOPPED);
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
*                          //animObj.destroy();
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


public class RectangleAnimationConfiguration extends AnimationConfiguration 
{
    
    /**
    * The area in the display where the first rectangle of the animation is shown.
    */
     public Rectangle startDestRect = null;

    /**
    * The area in the display where the last rectangle of the animation is shown.
    */
     public Rectangle endDestRect = null;
         
    
    /**
    * <code>startColor</code> represents the color of the first frame of rectangle the animation.
    */
    public Color startColor = null;

           
    /**
    * <code>endColor</code> represents the color of the last frame of the rectangle animation.
    * The start and end colors are used to generate the intermediate colors during the animation.
    */
    public Color endColor = null;

    
    
    public RectangleAnimationConfiguration()
    {
        //Default constructor
        this.animationType = AnimationConfiguration.RECTANGLE_ANIMATION;
    }
}

