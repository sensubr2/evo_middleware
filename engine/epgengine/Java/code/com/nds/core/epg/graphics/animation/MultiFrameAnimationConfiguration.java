/* ******************************************************************************
 * Copyright © 2008: NDS Limited                                                *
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
 *                                                                             	*
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  AnimationEngine										*
 *  File Name           :  FadeAnimationConfiguration.java    					*
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Configuration for Multi-Frame animation.             *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:           $$Date:   Sep 20 2008 15:30:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.graphics.animation;

/**
 *  This data class represents the MultiFrame animation configuration.  
 * A list of Animation Sources can be set to a MultiFrame animation, 
 * where each frame would be rendered on Animation Plane one by one.  
 * The time interval between the frames, will be calculated wrt the
 * duration and total number of frames set.
 *
 * 
 * <P>
 * The parameters gives the application the flexibility to set the list of src canvas and
 * what position each and every frame has to be displayed with.
 * </P>
 *
 *
 * <H3>Example Code:</H3>
 * 
 * <PRE>
 *  import java.awt.*;
 *  import com.nds.core.epg.graphics.animation.*;
 *  
 *  public class MyAnimApp implements AnimationStatusListener
 *  {   
 *      private Canvas imageBuffer0 = null;
 *      private Canvas imageBuffer1 = null;
 *      private Canvas imageBuffer2 = null;
 *      
 *      public MyAnimApp()
 *      {
 *          //Creating an offscreen canvas for drawing animation source
 *          imageBuffer0 = new Canvas("OFFSCREEN_CANVAS", 0, 0, 99, 99);
 *          //Drawing a solid color filled rectangle
 *          imageBuffer0.setBrushColor(Color.RED);
 *          imageBuffer0.fillRect(0, 0, 100, 100);
 *
 *          //Creating an offscreen canvas for drawing animation source
 *          imageBuffer1 = new Canvas("OFFSCREEN_CANVAS", 100, 100, 199, 199);
 *          //Drawing a solid color filled rectangle
 *          imageBuffer1.setBrushColor(Color.GREEN);
 *          imageBuffer1.fillRect(100, 100, 100, 100);
 *
 *          //Creating an offscreen canvas for drawing animation source
 *          imageBuffer2 = new Canvas("OFFSCREEN_CANVAS", 200, 200, 299, 299);
 *          //Drawing a solid color filled rectangle
 *          imageBuffer2.setBrushColor(Color.YELLOW);
 *          imageBuffer2.fillRect(0, 0, 100, 100);
 *      }   
 *      
 *       public static void DoMultiFrameAnimation( )
 *       {
 *           Animation multiFrameAnimObj = new Animation();
 *           MultiFrameAnimationConfiguration multiFrameAnimConf     = new MultiFrameAnimationConfiguration();
 *       
 *           //Creating a multiframe configuration with array of src images 
 *
 *           multiFrameAnimConf.sourceList = new AnimationSource[3];
 *          multiFrameAnimConf.sourceList[0] = new AnimationSource(imageBuffer0,
 *                                        new Rectangle(0, 0,
 *                                                    imageBuffer0.getAbsoluteWidth(),
 *                                                   imageBuffer0.getAbsoluteHeight()));
 *
 *          multiFrameAnimConf.sourceList[1] = new AnimationSource(imageBuffer1,
 *                                        new Rectangle(0, 0,
 *                                                    imageBuffer1.getAbsoluteWidth(),
 *                                                   imageBuffer1.getAbsoluteHeight()));
 *          multiFrameAnimConf.sourceList[2] = new AnimationSource(imageBuffer2,
 *                                        new Rectangle(0, 0,
 *                                                    imageBuffer2.getAbsoluteWidth(),
 *                                                   imageBuffer2.getAbsoluteHeight()));
 *          //assign the general properties
 *           multiFrameAnimConf.duration         = 300; // 300 MilliSeconds
 *           multiFrameAnimConf.startX           = 50;
 *           multiFrameAnimConf.startY           = 50;
 *           multiFrameAnimConf.width            = 100; //output size on animation plane
 *           multiFrameAnimConf.height           = 100; //output size on animation plane
 *           multiFrameAnimConf.loopPlay         = true;
 *
 *               
 *           //Configuring the mixed animation
 *           multiFrameAnimObj.configure(multiFrameAnimConf);
 *      
 *           //Install the animation status listener
 *           Animation.installAnimationStatusListener(this, AnimationStatusListener.ANIMATION_STATUS_STOPPED | AnimationStatusListener.ANIMATION_STATUS_DESTROYED);
 *
 *           //Play the animation
 *           multiFrameAnimObj.start();
 *      }
 *  
 *      public void animationStatusChanged(Animation animObj, short status) 
 *      {
 *          switch (status) 
 *          {
 *              case AnimationStatusListener.ANIMATION_STATUS_STOPPED:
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
 */


public class MultiFrameAnimationConfiguration extends AnimationConfiguration 
{
	/*
	 * This parameters gives application to set the list of src canvas
	 * For MULTIFRAME_ANIMATION, AnimationSource of AnimationConfiguration class
	 * is considered as overridden(not used) 
	 */
	public AnimationSource sourceList[] = null;
	
	public MultiFrameAnimationConfiguration()
	{
		//Default constructor
		this.animationType = AnimationConfiguration.MULTIFRAME_ANIMATION; 
	}
}

