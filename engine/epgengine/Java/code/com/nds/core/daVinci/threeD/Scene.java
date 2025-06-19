//[FEATURE_3D_UI_ENGINE_START]//
/* ******************************************************************************
 * Copyright © 2008: NDS Limited                                                
 *                                                                              
 * P R O P R I E T A R Y & C O N F I D E N T I A L                              
 *                                                                              
 * The copyright of this code and related documentation together with any other 
 * associated intellectual property rights are vested in NDS Limited and may not
 * be used except in accordance with the terms of the licence that you have     
 * entered into with NDS Limited. Use of this material without an express       
 * licence from NDS Limited shall be an infringement of copyright and any other 
 * intellectual property rights that may be incorporated with this material.    
 ********************************************************************************
 *                                                                             	
 *  Project Name        		:  3D                                             
 *  Task/Module Name    	:  Scene										
 *  File Name          		:  Scene.java      					                
 *  Author              		:                                                       
 *  Originated          		:									                  	
 *                                                                             	
 *  Description         		:  Load and render a 3D scene              	
 *                                                                             	
 ******************************************************************************* */

package com.nds.core.daVinci.threeD;

import com.nds.core.daVinci.Canvas;

/**
 * The 3D Scene is a model which contains a set of 3D objects and it properties in the form of geometry, materials, animations, texture references etc. 
 * Scene class provides interface to the scene objects and attributes, which can alter its properties and resources dynamically at  runtime. 
 * The animations contained the scene can be played using the Animation framework component. 
 * @see com.nds.core.daVinci.ThreeD.SceneManager
 * @see com.nds.core.daVinci.animation.ThreeDSceneAnimationCfg
 * @see com.nds.core.daVinci.animation.ThreeDAnimation
 */
public interface Scene
{
  /**
     * setVisible() controls the rendering of the scene. If the scene is made visible, then this scene will be considered in the 
     * corresponding associated GLScenePlane composition process thereby making it visible on the final output. 
     *
     * @param visibility_flag - Decides whether the scene needs to be rendered or not. 
     */	
	public void setVisible(boolean visibility_flag );
	
 /**
     * This API is used to dynamically update the materials associated to a geometry. A scene is a collection of geometry and each geometry 
     * will be associated with a material which contains reference to the texture. Some of the geometry have the static texture and 
     * some have dynamic texture which needs to be updated by the Application at different stages.  
     * A DavinciCanvas can be created and be used as a texture to a geometry. </p>
     * A rendering lock will be acquired during this call, which will prevent the scene from getting rendered while the dynamic data is being updated.
     *
     * @param matName - Name of the material for which the texture has to be updated.
     * @param canvas  -  Represents the dynamic content which needs to be mapped as a texture.
     */
	public void setAppTexture(String  matName, Canvas canvas);

}
//[FEATURE_3D_UI_ENGINE_END]//
