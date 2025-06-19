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
*  Project Name        :
*  Task/Module Name    :  com.nds.core.awt.ImageInfo object implementation
*  File Name           :  ImageInfo.java
*  Author              :
*  Originated          :
*
******************************************************************************/
package com.nds.core.awt;

/**
 * This class implements the methods to get the image information
 *
 */
public
class ImageInfo
{
    public static final int IMAGE_TYPE_UNKNOWN          = 0;
    public static final int IMAGE_TYPE_PNG              = 1;
	public static final int IMAGE_TYPE_STILL_GIF		= 2;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    public static final int IMAGE_TYPE_ANIM_GIF         = 3;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    public static final int IMAGE_TYPE_JPEG             = 4;
    public static final int IMAGE_TYPE_MPEG2_IFRAME     = 5;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    public static final int IMAGE_TYPE_BMP              = 6;
	public static final int IMAGE_TYPE_NDS_BITMAP       = 7;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    public static final int IMAGE_TYPE_GIF              = 8;
	/* These image constants are in sync with the native constants in davinciapi_type.h*/
    protected int ImageType = IMAGE_TYPE_UNKNOWN;
    protected int width     = 0;
    protected int height    = 0;

    protected ImageInfo()
    {
        //Protecting the class construction
    }

    /**
     * Get the type of current Image.
     *
     * @return one of IMAGE_TYPE_* values for the image type.
     */
    public int getImageType()
    {
        return this.ImageType;
    }

    /**
     * Get the width of current Image in pixels.
     *
     * @return width of the current Image.
     */
    public int getImageWidth()
    {
        return this.width;
    }

    /**
     * Get the height of current Image in pixels.
     *
     * @return height of the current Image.
     */
    public int getImageHeight()
    {
        return this.height;
    }

}

