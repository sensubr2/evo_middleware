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

package com.nds.core.daVinci.threeD.internal;

import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.threeD.Scene;

public class SceneImpl implements Scene {
	private int sceneHandle;
	private int scnMgrHandle;

	private static int INVALID_TAG = 0xFFFFFFFE;

	private native void natSetVisible(boolean visibility_flag, int sceneHandle);

	private native void natSetAppTexture(String matName, Canvas canvas,
			int sceneHandle);

	public void setVisible(boolean visibility_flag) {
		natSetVisible(visibility_flag, sceneHandle);
	}

	public void setAppTexture(String matName, Canvas canvas) {
		natSetAppTexture(matName, canvas, sceneHandle);
	}

}
//[FEATURE_3D_UI_ENGINE_END]//
