/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :   com.nds.core.StillPlane.CoreApp object implementation
*  File Name           :  StillPlane.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4.1.1  $$Author:   ruchid  $$Date:   Mar 07 2007 16:54:08  $
*
******************************************************************************/

package com.nds.core;

import java.awt.Color;
import com.nds.core.daVinci.Canvas;
import  java.awt.Rectangle;


/**
 * Low level Still plane access class.
 */

public final
class StillPlane
{
	private static boolean inprogress = false;
	private static boolean enabled = false;

	private static native void changeState( boolean enable );
	private static native void clear( int rgba, int x, int y, int w, int h );
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	private static native void background( int rgba );
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
	private static native boolean draw( byte[] data, int x, int y );
	private static native boolean draw( com.nds.core.CoreFile cf, int x, int y );
	public static native boolean draw(int resourcePoolID, byte resourceSchemaID, int ResourceID, int x, int y);
	private static native void	setCallback( stillPlaneEventHandler e );

	private static
	StillPlaneListener	theListener		=	null;

	static
	class stillPlaneEventHandler
	{
		void event( int code )
		{

			/* The flag "enabled" (which indicates whether iframe is enabled/disabled)
					  should be set/reset by EPG , it should not be set by default */
			/*if ( code == 0 ) enabled = true;*/
			inprogress = false;					/* Set completed here so listener can draw()	     */
			if ( theListener != null )
			{
				theListener.stillPlaneStatus( code );
			}
		}


		protected stillPlaneEventHandler() {
			/* Default Constructor */
		}
	}

	private static
	stillPlaneEventHandler	speh		=	null;

	/**
	 * Enable the still plane.
	 */
	public static
	void enable()
	{
		enabled = true;
		changeState(enabled);
	}

	/**
	 * Disable (switch off) the still plane.
	 */
	public static
	void disable()
	{
		enabled = false;
		changeState(enabled);
	}

	/**
	 * Return the current activation state of the still plane.
	 *
	 * @return
	 *      <code>true</code> if StillPlane is currently enabled.
	 *      <code>false</code> if StillPlane is currently disabled.
	 */
	public static
	boolean isEnabled()
	{
		return enabled;
	}

	/**
	 * Switch the activate state of the still plane.
	 * 
	 * @param newState
	 *            <code>true</code> to enable the plane, <code>false</code> to
	 *            disable it.
	 */
	public static void enable(boolean newState) {
		if (newState) {
			enable();
		} else {
			disable();
		}
	}


	/**
	 * Clear the Stillplane and fill with the given color.
	 */
	public static
	void clear( Color rgb )
	{
		clear( rgb.getRGB(), 0, 0, com.nds.core.Environment.getScreenWidth(), com.nds.core.Environment.getScreenHeight() );
	}

    /**
     * Clears the specified area and fills the same area with the given colors.
     */
	public static
	void clearRect(Color rgb, int x, int y, int w, int h)
	{
	    clear(rgb.getRGB(), x, y, w, h);
	}

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Set the current background color.
	 */
	public static
	void clearBackground( Color rgb )
	{
		background( rgb.getRGB() );
	}
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * Attempt to render an MPEG I-Frame file to the still plane.
	 *
	 * @param	data		The MPEG I-Frame data.
	 * @param	x			X coordinate of the TV top-left corner for this render.
	 * @param	y			Y coordinate of the TV top-right corner for this render.
	 * @param	listener	Event handler to receive status events. This parameter
	 *						can be <code>null</code>.
	 * @return  -true  if decode request is successful and application will be notified about the decode
	 *                   completion if listener is registered. See {@link  com.nds.core.stillPlaneListener} for
	 *                   status codes.<br>
	 *          -false if decoding is already in progress; try after completion of previous request.
	 */
	public static
	boolean draw( byte[] data, int x, int y, StillPlaneListener listener )
	{
		boolean rc = false;
		if ( inprogress == false )
		{

			theListener = listener;
			if ( speh == null )
			{
				speh = new stillPlaneEventHandler();
			}
			setCallback( speh );

			rc = draw( data, x, y );
			if ( rc == true )
			{
				inprogress = true;
			}
		}
		return rc;
	}

	/**
	 * Attempt to render an MPEG I-Frame file to the still plane.
	 *
	 * @param	cf		    {@link com.nds.core.CoreFile} containing the MPEG I-Frame data.
	 * @param	x			X coordinate of the TV top-left corner for this render.
	 * @param	y			Y coordinate of the TV top-right corner for this render.
	 * @param	listener	Event handler to receive status events. This parameter
	 *						can be <code>null</code>.
	 * @return  -true  if decode request is successful and application will be notified about the decode
	 *                   completion if listener is registered. See {@link  com.nds.core.stillPlaneListener} for
	 *                   status codes.<br>
	 *          -false if decoding is already in progress; try after completion of previous request.
	 */
	public static
	boolean draw( com.nds.core.CoreFile cf, int x, int y, StillPlaneListener listener )
	{
		boolean rc = false;
		if ( inprogress == false )
		{

			theListener = listener;
			if ( speh == null )
			{
				speh = new stillPlaneEventHandler();
			}
			setCallback( speh );

			rc = draw( cf, x, y );
			if ( rc == true )
			{
				inprogress = true;
			}
		}
		return rc;
	}
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * @deprecated Use the new constructor  {@link #draw(int resourcePoolID, byte resourceSchemaID, int resourceID, int x, int y, StillPlaneListener listener )}<br>
	 * Attempt to render an MPEG I-Frame file to the still plane.
	 *
	 * @param	resourceIDType  The MPEG I-Frame image resource file type.
	 * @param	ResourceID		The Id of the resource
	 * @param	x				X coordinate of the TV top-left corner for this render.
	 * @param	y				Y coordinate of the TV top-right corner for this render.
	 * @param	listener		Event handler to receive status events. This parameter
	 *							can be <code>null</code>.
	 * @return  -true  if decode request is successful and application will be notified about the decode
	 *                   completion if listener is registered. See {@link  com.nds.core.stillPlaneListener} for
	 *                   status codes.<br>
	 *          -false if decoding is already in progress; try after completion of previous request.
	 */

	public static
	boolean draw(byte resourceIDType, int ResourceID, int x, int y, StillPlaneListener listener )
	{
	    return draw(-1 /* Resource pool ID doesn't exist for old GIRGIT_1_0 resource pool */, resourceIDType, ResourceID, x, y, listener);
	}

	/**
	 * Attempt to render an MPEG I-Frame from resourcepool to the Stillplane.
	 * method Ment for Java EPG only. (NOTE : ITV app shouldn't use this for any purpose)
	 *
	 * @param   resourcePoolID  	identifier of resource pool. Pass the constant <code> ResourcePoolConstants.RESOURCE_POOL_ID_GIRGIT_1_0 </code> when using older GIRGIT_1_0 resource pool.
	 * @param	resourceSchemaID  	resource type identifier. Valid types are GIRGIT_IMAGE and CUSTOM image resource.
	 * @param	resourceID	 		identifier of the resource in resourcepool.
	 * @param	x				X coordinate of the TV top-left corner for this render.
	 * @param	y				Y coordinate of the TV top-right corner for this render.
	 * @param	listener		Event handler to receive status events. This parameter
	 *							can be <code>null</code>.
	 * @return  -true  if decode request is successful and application will be notified about the decode
	 *                   completion if listener is registered. See {@link  com.nds.core.stillPlaneListener} for
	 *                   status codes.<br>
	 *          -false if decoding is already in progress; try after completion of previous request.
	 */

	public static
	boolean draw(int resourcePoolID, byte resourceSchemaID, int resourceID, int x, int y, StillPlaneListener listener )
	{
		boolean rc = false;
		if ( inprogress == false )
		{

			theListener = listener;
			if ( speh == null )
			{
				speh = new stillPlaneEventHandler();
			}
			setCallback( speh );
			rc =draw(resourcePoolID, resourceSchemaID, resourceID, x, y);
			if ( rc == true )
			{
				inprogress = true;
			}
		}
		return rc;
	}
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	    /**
     * Attempt to cancel the inprogress MPEG I-Frame file draw to the still plane.
     *
     * This interface will be useful when the application wants to call the draw method
     * without waiting for the callback of earlier draw request.
     *
     * The Application can call the draw request consecutively, like.
     * sp.draw(data, 0,0, this);
     * sp.cancelDraw();
     * sp.draw(data1, 0,0, this);
     *
     * @return  true if the cancel the draw successfully, false if draw is not in progress.
     */

    public static
    boolean cancelDraw()
    {
        boolean rc = false;

        if(inprogress)
        {
            rc = true;
            inprogress = false;
            /*native will not give notification to Java for previous
            Draw method*/
            theListener = null;
        }
        return rc;
    }
	
 /**
     *
     * <p><strong>Note:</strong> This is a platform specific feature and is available only on select platforms. 
     * Please check with the respective project team for the status of the availability of this this functionality.  
     * A <code>FeatureNotSupportedException</code> shall be thrown on platforms that do not support this functionality.</p>
     * 
     * Perform a blit operation from the given source canvas to the still plane.
     *
     * <p>Scaling to fit from the source to destination rectangles is automatic.</p>
     * <p>The blit is performed such that the first vertex in the source rectangle
     * maps directly to the first vertex in the destination rectangle.</p>
     *
     * @param   source       The source canvas considered for blit.
     * @param   sourceArea   The area in source to be considered for blit.
     * @param   destArea     The area in destination to be considered for blit. Scaling will happen automatically as required.
     * @param   globalAlpha  A global alpha value to be applied for the blit operation. Applicable all the <code>blitModes</code>.
     * @param   blitMode     Specifies the type of blit operatoin. Only blitmode = BLITMODE_NO_TRANSPARENT is supported as of now. 
     * 
     * width and height should be greater than ZERO.
     * The result of the operation is undefied if part (or full) of source area, destination area or both lie outside the boundaries.
     * The boundary for source canvas is its width and height.
     * The boundary for stillplane is screen dimension.
     *
     * Allowed blit modes 
     * BLITMODE_NO_TRANSPARENT
     * BLITMODE_TRANSPARENT_BLEND
     *
     * @see #BLITMODE_NO_TRANSPARENT
     * @see #BLITMODE_TRANSPARENT_BLEND
     * 
     **/
    private native static void blitNative(Canvas source, int sX, int sY, int sW, int sH, int dX, int dY, int dW, int dH, int globalAlpha, int blitMode);
    public static void blit(Canvas source, Rectangle sourceArea, Rectangle destArea, int globalAlpha, int blitMode) throws FeatureNotSupportedException
    {
        blitNative(source, sourceArea.x, sourceArea.y, sourceArea.width, sourceArea.height, destArea.x, destArea.y, destArea.width, destArea.height, globalAlpha, blitMode);
    }

    public static final int STILLPLANE_ZORDER_INFRONT_OF_VIDEO = 1;
    public static final int STILLPLANE_ZORDER_BEHIND_VIDEO = 0;

    /**
    *
    * Note: This is a platform specific feature and is available on CDI Platforms only.
    * 
    * Set the Z-Order of the still plane. 
    * @param zOrder The zOrder relative to the Video Plane.
    *
    * Allowed zOrder values are as below
    * STILLPLANE_ZORDER_INFRONT_OF_VIDEO
    * STILLPLANE_ZORDER_BEHIND_VIDEO
    * 
    * When the zOrder is STILLPLANE_ZORDER_INFRONT_OF_VIDEO, video is seen through the transparent and transluced portions of the still plane.
    *
    **/
    private native static void setZOrderNative(int zOrder);
    public static void setZOrder(int zOrder)
    {
        setZOrderNative(zOrder);
    }
}
