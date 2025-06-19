//[FEATURE_3D_UI_ENGINE_START]//
/* *****************************************************************************
 * Copyright © 2012: NDS Limited                                                
 *                                                                              
 * P R O P R I E T A R Y & C O N F I D E N T I A L                              
 *                                                                              
 * The copyright of this code and related documentation together with any other 
 * associated intellectual property rights are vested in NDS Limited and may not
 * be used except in accordance with the terms of the licence that you have     
 * entered into with NDS Limited. Use of this material without an express       
 * licence from NDS Limited shall be an infringement of copyright and any other 
 * intellectual property rights that may be incorporated with this material.    
 *******************************************************************************
 *                                                                             	
 *  Project Name        :  VMEngine                                             
 *  Task/Module Name    :  AnimationEngine										
 *  File Name           :  AbsThreeDAnimationCfg.java      				
 *  Author              :  barathirajab                                                     
 *  Originated          :									                  	
 *                                                                             	
 *  Description         :  Abstract class for 3D animaiton configuration.
 *                                                                             	
 ******************************************************************************* */

package com.nds.core.daVinci.animation;


/**
 * This class act as a base for all 3D animation configurations.
 * 
 */
public abstract class AbsThreeDAnimationCfg extends AbsAnimationCfg {


	protected AbsThreeDAnimationCfg() {
		// Default constructor
		configType = CONFIG_3D;		
	}

	

}
//[FEATURE_3D_UI_ENGINE_END]//
