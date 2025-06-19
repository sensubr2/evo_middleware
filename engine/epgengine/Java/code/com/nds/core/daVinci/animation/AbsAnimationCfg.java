//[FEATURE_ANIMAGIK_V3_START]//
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
 *  File Name           :  AbsAnimationCfg.java      					
 *  Author              :  Uvaraja P                                            
 *  Originated          :									                  	
 *                                                                             	
 *  Description         :  Base class representing animation configuration.	    
 *
 ****************************************************************************** */

package com.nds.core.daVinci.animation;


/**
 * The <CODE>AnimationCfg</CODE> class represents the basic
 * configuration parameters for an Animation.
 * 
 * <P>
 * The configuration for a variety of animation will be different, and hence
 * specific configuration type should exist for different animations.
 * </P>
 * 
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 * 
 */
public abstract class AbsAnimationCfg {

	/**
	 * Configuration represents for the 2D animation  
	 */
	protected static final int CONFIG_NONE = 0;
	/**
	 * Configuration represents for the 2D animation  
	 */
	protected static final int CONFIG_2D = 1;

	/**
	 * Configuration represents for the 3D animation  
	 */
	protected static final int CONFIG_3D = 2;
	
	/**
	 * This method is used to get the type of the animation configuration
	 * 
	 * @return Type of the animation
	 */
	protected int configType = CONFIG_NONE;

}
//[FEATURE_ANIMAGIK_V3_END]//

