//[FEATURE_3D_UI_ENGINE_START]//
package com.nds.core.daVinci.animation;



public class ThreeDAnimationSrc extends AbsAnimationSource
{

	/**
	 * The 	matName specifies the name of the material for 
	 * which the given texture needs to be mapped. 	
	 */	
	private String matName = null; 

	/**
	 *  Texture created out of a Canvas 
	 */	
	private int texID = 0xFFFFFFFE;
	
	/**
	 * @param matName - The matName specifies the name of the material for 
	 * which the given texture needs to be mapped. 	
	 * @param texID - Texture created out of a Canvas 
	 * @see com.nds.core.daVinci.ThreeD.Scene#setAppTexture(String, com.nds.core.daVinci.Canvas)
	 * 
	 */	
	public ThreeDAnimationSrc(String matName, int texID)
	{
		//Default constructor
		this.matName = matName;
		this.texID = texID;
	}
}
//[FEATURE_3D_UI_ENGINE_END]//
