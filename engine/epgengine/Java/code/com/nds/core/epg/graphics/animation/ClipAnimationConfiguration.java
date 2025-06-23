/* ******************************************************************************
 * Copyright © 2011: NDS Limited                                                *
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
 *  Project Name 		:  VMEngine                                
 *  Task/Module Name 	:  AnimationEngine                 
 *  File Name 			:  ClipAnimationConfiguration.java 
 *  Author 			    :  Vamsi Palla                                 
 *  Originated 			:                                                  
 *  Description			:  Configuration for Clip animation. 
 ****************************************************************************** */

package com.nds.core.epg.graphics.animation;

import java.awt.Rectangle;


/** 
* The configuration class for Clip animations.
* 
* <P>
* Using clip animation, animation visible area is configured
*
* The specified <code>startCliptArea </code> and <code>endCliptArea</code> 
* represents the corresponding pixel area in the display to be considered for 
* the animation. The size and position of the rectangle gradually transforms 
* from <code>startDestRect</code> to <code>endDestRect</code> during the animation.
*
*  
*<H3>Example Code:</H3>
* 
* <PRE>
* 
*import com.nds.core.CoreApp;
*import com.nds.core.CoreFile;
*import com.nds.core.FileListener;
*
*import com.nds.core.daVinci.Canvas;
*import com.nds.core.daVinci.*;
*import com.nds.core.epg.graphics.animation.*;
*
*import java.io.IOException;
* 
*import java.awt.Color;
*import java.awt.Graphics;
*import java.awt.Rectangle;
*import java.awt.Toolkit;
*
*
*public class TestApp extends CoreApp implements FileListener, AnimationStatusListener
*{
*	public Graphics graphics = null;
*	public static CoreFile imagePNG = null;
*	private static Canvas  imageCanvas;	
*	public void start()
*	{
*		Rectangle rect = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
*		graphics = getOnScreenGraphicsArea(rect.x, rect.y, rect.width, rect.height);		
*		graphics.setColor(Color.BLUE);
*		graphics.fillRect(rect.x, rect.y, rect.width, rect.height);
*		Animation.installAnimationStatusListener(this, AnimationStatusListener.ANIMATION_STATUS_STOPPED);
*		imageAquisition("AnimationImage1.png", this);
*	}
*	public void stop()
*	{
*	}
*
*	public void animationStatusChanged(Animation animObj, int status)
*	{
*		System.out.println("animationStatusChanged():Animation status - "+status);		
*		switch (status)
*		{
*			case AnimationStatusListener.ANIMATION_STATUS_STARTED:
*						System.out.println("animationStatusChanged():Animation started !!!");
*					break;
*			case AnimationStatusListener.ANIMATION_STATUS_STOPPED:
*					System.out.println("animationStatusChanged():Animation completed/stopped !!!");
*					break;
*			default:
*					break;
*		}
*	}
*	
*	public void imageAquisition(String token, FileListener fListen)
*	{
*		System.out.println(">>imageAquisition() - image file name = "+token);
*
*		imagePNG = new CoreFile(token, fListen, FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED);
*		try
*		{
*			imagePNG.open();
*		}
*		catch(IOException e)
*		{
*			System.out.println("imageAquisition():Failed to acquire image data");
*		}
*		System.out.println("<<imageAquisition() - "+token);
*	}
*
*	public CoreFile getImageData()
*	{
*		return imagePNG;
*	}
*
*	public void fileStateChanged(CoreFile fileObj, int state)
*	{
*		System.out.println(">>fileStateChanged()   ");
*
*		if(state == FileListener.FILE_ACQUIRED)
*		{
*			System.out.println(" Image Acquisition successfully completed");
*			imageCanvas = new Canvas("DYNAMIC_MEMORY", getImageData());
*			moveAndClipAnimation();
*		}
*		else
*		{
*			System.out.println("fileStateChanged():: Image acquisition Failed, please provide PNG image with file name as AnimationImage1.png  ");
*		}
*
*		System.out.println("<<fileStateChanged()  ");
*	}
*
*
*
*	 public void moveAndClipAnimation()
*	{
*		int x = 10, y = 200;
*		MixedAnimationConfiguration mixedAnimCfgObj = new MixedAnimationConfiguration();
*		if(imageCanvas == null)
*			System.out.println("moveAndClipAnimation():No image data");
*		// Configuring basic properties in mixed animation object 
*		mixedAnimCfgObj.source = new AnimationSource(imageCanvas, new Rectangle(0, 0, imageCanvas.getAbsoluteWidth(), imageCanvas.getAbsoluteHeight()));
*		mixedAnimCfgObj.loopPlay = AnimationConfiguration.NO_LOOP_PLAY;
*		mixedAnimCfgObj.duration = 2000; /// 2 seconds
*		mixedAnimCfgObj.retainLastFrame  = true; // Show the last frame after completion
*		mixedAnimCfgObj.startX =  x;
*		mixedAnimCfgObj.startY =  y;
*		mixedAnimCfgObj.width =   100;
*		mixedAnimCfgObj.height =  100;
*		// *************************************************************
*		// Configuring parameters specific to Move animation only 
*		MoveAnimationConfiguration animMoveConf = new MoveAnimationConfiguration();
*		animMoveConf.endX = x + 200;
*		animMoveConf.endY = y;
*		// *******************************************************
*		// Configuring parameters specific to Clip animation only 
*		ClipAnimationConfiguration animClipConf = new ClipAnimationConfiguration();
*		animClipConf.startCliptArea = new Rectangle( x + 20, y + 10, 200, 50 );
*		animClipConf.endClipArea = new Rectangle( x + 20, y + 30, 200, 25 );
*		//
*		//  Applying Move and clip configuration on mixed animation object 
*		mixedAnimCfgObj.aniConfigList = new AnimationConfiguration[2];
*		mixedAnimCfgObj.aniConfigList[0] = animMoveConf;
*		mixedAnimCfgObj.aniConfigList[1] = animClipConf;
*		// *********************************************************
*		Animation mixedAnimObj   = new Animation();
*		configureAnimation(mixedAnimObj, mixedAnimCfgObj);
*		startAnimation(mixedAnimObj);
*	}
*
*	public void configureAnimation(Animation animObj, AnimationConfiguration animConf)
*	{
*		try{
*		animObj.configure(animConf);
*		System.out.println("Animation configured ");
*		}catch(Exception e){  System.out.println("Animation configuration Failed !!!");
*		}
*	}
*	public void startAnimation(Animation animObj)
*	{
*		try{
*		animObj.start();
*        	System.out.println("Animation started ");
*		}catch(Exception e){  System.out.println("Animation Start Failed !!!");
*		}
*
*	}
*
*}
*
* </PRE>
* </P>
*/ 


public class ClipAnimationConfiguration extends AnimationConfiguration 
{
    
    /**
     * The area in the display where the first clip(transition start) on the animation will be applied.
     */
     public Rectangle startCliptArea = null;

    /**
     * This is the end clip area  of animation transition.
     */
     public Rectangle endClipArea = null;
         
    
    
    public ClipAnimationConfiguration()
    {
        //Default constructor
        this.animationType = AnimationConfiguration.CLIP_ANIMATION;
    }
}
