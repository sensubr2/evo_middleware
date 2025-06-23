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
 *  File Name           :  MixedAnimationConfiguration.java    					*
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Configuration for Mixed animation.            	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:           $$Date:   Sep 20 2009 22:18:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.graphics.animation;

/**
 * This data class represents the mixed animation configuration.  Multiple animation effects can be 
 * combined in a single animation by associating a list of Animation Configurations(FADE/MOVE/ZOOM/SLIDE/MULTIFRAME).<BR>
 * 
 * 
 * <P>
 * The actual animation behavior will be calculated by parsing the associated animation configuration list.  
 * Specific Configurations are retrieved w.r.t AnimationType and is based on the defined precedence.  
 * Supported mix of animations are -
 *   <UL>
 * 		<li>Combination of FADE/MOVE/ZOOM/MULTIFRAME are supported </li>
 * 		<li>Combination of FADE & Slide is supported </li>
 *   </UL>
 *</P>
 * <H3>Example:</H3>
 * 
 * <P>
 *
 * For Example, if we consider a Mixed Animation with Fade, Move, Slide, Zoom & Multiframe Configurations,
 * then the predence of attributes retrieved from each animation configuration will be as follows,
 *   <OL>
 * 		<li>General properties like StartX, StartY, Duration, RetainLastFrame flags are 
            referred from Mixed Animation Configuration </li>
 * 		<li>EndX and EndY from Move Animation Configuration </li>
 * 		<li>StartAlpha and EndAlpha values from Fade Animation Configuration </li>
 * 		<li>TargetWidth and TargetHeight values from Zoom Animation Configuration </li>
 * 		<li>SrcCanvasList from Multiframe Animation Configuration </li>
 * 		<li>Slide Viewport rect & Slide Type/Action from slide Animation Configuration </li>
 *   </OL>

 * </P>
 * 
 *
 * <H3>Example Code:</H3>
 * 
 * <PRE>
 *	import java.awt.*;
 *	import com.nds.core.epg.graphics.animation.*;
 *	
 *	public class MyAnimApp implements AnimationStatusListener
 *	{	
 *		private Canvas imageBuffer = null;
 *		
 *		public MyAnimApp()
 *		{
 *			//Creating an offscreen canvas for drawing animation source
 *			imageBuffer = new Canvas("OFFSCREEN_CANVAS", 100, 100, 100, 100);
 *			//Drawing a solid color filled rectangle
 *			imageBuffer.setBrushColor(Color.RED);
 *			imageBuffer.fillRect(0, 0, 100, 100);
 *		}	
 *		
 *		 public static void DoMultiFrameAnimation( )
 *		 {
 *			 Animation mixedAnimObj = new Animation();
 *			 MixedAnimationConfiguration mixedAnimConf	 = new MixedAnimationConfiguration();
 *		 
 *			 //Creating a mixed configuration object list 
 *			 //Assigning general properties	
 *			 mixedAnimConf.source = new AnimationSource(imageBuffer, 
 *														 new Rectangle(0, 0,
 *																	 imageBuffer.getAbsoluteWidth(),
 *																	 imageBuffer.getAbsoluteHeight()));
 *			 
 *		     mixedAnimConf.duration 		 = 300;
 *			 mixedAnimConf.startX			 = 280;
 *			 mixedAnimConf.startY			 = 400;
 *			 mixedAnimConf.width			 = imageBuffer.getAbsoluteWidth();
 *			 mixedAnimConf.height			 = imageBuffer.getAbsoluteHeight();
 *			 mixedAnimConf.retainLastFrame	 = true;
 *			 mixedAnimConf.loopPlay 		 = true;
 *
 *			 // Creating configuration list to accomadate Fade,Move&Zoom effect
 *			 mixedAnimConf.aniConfigList = new AnimationConfiguration[3]; // (Fade+Move+Zoom]
 *
 *			 // Create fade cfg
 *			 FadeAnimationConfiguration fadeAnimConf	 = new FadeAnimationConfiguration();
 *			 fadeAnimConf.startAlpha = 50;
 *			 fadeAnimConf.endAlpha = 255;
 *
 *			 // Create Zoom cfg
 *			 ZoomAnimationConfiguration zoomAnimConf	 = new ZoomAnimationConfiguration();
 *			 zoomAnimConf.anchorPoint = ZoomAnimationConfiguration.ANCHOR_POINT_CENTER;
 *			 zoomAnimConf.targetWidth = 200;
 *			 zoomAnimConf.targetHeight = 200;
 *		
 *			 // Create move cfg
 *			 MoveAnimationConfiguration moveAnimConf	 = new MoveAnimationConfiguration();
 *			 moveAnimConf.endX = 300;
 *			 moveAnimConf.endY = 300;
 *		
 *			 //Assigning(Mixing) the individual cfg onto Mixed Animation Configuration list
 *			 mixedAnimConf.aniConfigList[0] = fadeAnimConf;
 *			 mixedAnimConf.aniConfigList[1] = zoomAnimConf;
 *			 mixedAnimConf.aniConfigList[2] = moveAnimConf;
 *				 
 *			 //Configuring the mixed animation
 *			 multiMixedAnimObj.configure(mixedAnimConf);
 *		
 *			 //Install the animation status listener
 *			 Animation.installAnimationStatusListener(this, AnimationStatusListener.ANIMATION_STATUS_STOPPED | AnimationStatusListener.ANIMATION_STATUS_DESTROYED);
 *
 *			 //Play the animation
 *			 multiMixedAnimObj.start();
 *		}
 *	
 *		public void animationStatusChanged(Animation animObj, short status) 
 *		{
 *			switch (status) 
 *			{
 *				case AnimationStatusListener.ANIMATION_STATUS_STOPPED:
 *							
 *						    //Destroy the animation, to free resources
 *						    animObj.destroy();
 *							break;
 *				default:
 *							break;
 *			}
 *		}
 *	}
 *
 * </PRE>
 * 
 * The configuration class for Mixed Animation.
 * 
 * <P>
 * The parameters gives the application the flexibility to configure and combine multiple animation effects. 
 * </P>
 */ 

public class MixedAnimationConfiguration extends AnimationConfiguration 
{
	/*
	 * The application can set the list of different 
	 * AnimationConfigurations(FADE/MOVE/ZOOM/SLIDE/MULTIFRAME) for a single animation.
	 * General properties are referred from <CODE>MixedAnimationConfiguration</CODE>
	 * and effect specific properties are reffered from respective animation configuration.
	 */
	public AnimationConfiguration aniConfigList[] = null;
	
	public MixedAnimationConfiguration()
	{
		//Default constructor
		this.animationType = AnimationConfiguration.MIXED_ANIMATION; 
	}
}

