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
*  Task/Module Name    :  com.nds.core.awt.NDSToolkit object implementation
*  File Name           :  NDSToolkit.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   Couls  $$Date:   08 Apr 2002 09:03:38  $
*
******************************************************************************/

package com.nds.core.awt;

import java.awt.Dimension;
import java.awt.HeadlessException;
import java.awt.Image;
import java.awt.Toolkit;
import java.awt.image.ImageObserver;

import com.nds.core.STBException;


/**
 * This class implements the default (and only) AWT Toolkit as found in
 * <code>java.awt.Toolkit</code>. Please see AWT documentation for comments.
 *
 * <p>This is a porting interface - user applications should not call directly
 * any methods in this class</p>
 */

public
class NDSToolkit extends Toolkit
{
    /* Constants used locally to map the Error code from JNI return */

    private static final int JNI_ERROR = -1;

    /*

    public final static int SD_OSD_OUTPUT  = 1;
    public final static int HD_OSD_OUTPUT  = 2;

    private static native boolean natEnableOSDOutput(int osdOutput, boolean enable);
    private static native boolean natIsOSDOutputEnabled(int osdOutput);
    */

    private static native boolean setDisplayResolution(int inputResolution);
    private static native int natgetUserPrefDisplayResolution();
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    private static native int natIsScreenSaverEnabled();
    private static native int natGetScreenSaverTimeOut();
    private static native int natGetScreenSaverType();
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    public
    Dimension getScreenSize() throws HeadlessException
    {
        return new Dimension( com.nds.core.Environment.getScreenWidth(), com.nds.core.Environment.getScreenHeight() );
    }

    /*
    / **
     * <P>This method shall be used to configure the OSD output behavior.
     * This method shall not be invoked when the input resolution is in SD.</P>
     *
     * @param osdOutput   int (Input)
     *                                      Possible Values are:
     *                                      <OL>
     *                                      <LI><B>HD_OSD_OUTPUT</B></LI>
     *                                      <LI><B>SD_OSD_OUTPUT</B></LI>
     *                                      </OL>
     * @param enable      boolean (Input)
     *                                      Possible Values are:
     *                                      <OL>
     *                                      <LI><B>true</B></LI>
     *                                      <LI><B>false</B></LI>
     *                                      </OL>
     *                                      <P> If the osdOutput value is HD_OSD_OUTPUT and enable is true
     *                                      then HD_OSD_OUTPUT shall be enabled.
     *                                      If the enable is false then HD_OSD_OUTPUT shall be disabled. </P>
     *
     *                                      <P> If the osdOutput value is SD_OSD_OUTPUT and enable is true
     *                                      then SD_OSD_OUTPUT shall be enabled.
     *                                      If the enable is false then SD_OSD_OUTPUT shall be disabled. </P>
     *
     *                                      <P> <I> When the osdOutput is disabled then the same will be cleared automatically.</I></P>
     * @return            boolean (Output)  <P> The method returns true if the output port configuration has
     *                                           been successful. In case of failure, the method returns false. </P>
     * <P> <I> Note: There will be a minor performance impact when downscaling from HD to SD output. </I> </P>
     * /

    public
    boolean enableOSDOutput(int osdOutput, boolean enable)
    {
        return natEnableOSDOutput (osdOutput, enable);
    }

    / **
     * <P>This method shall be used to know whether an OSD output is currently enabled.</P>
     *
     * @param       int (input)         Possible return Values are:
     *                                  <OL>
     *                                  <LI> <B>SD_OSD_OUTPUT</B></LI>
     *                                  <LI> <B>HD_OUTPUT_PORT</B></LI>
     *                                  </OL>
     * @return      boolean (output)    <P> The method returns true when the corresponding
     *                                   osdOutput is enabled. It returns false when the
     *                                   corresponding osdOutput is disabled.</P>
     *
     * /
    public
    boolean isOSDOutputEnabled (int osdOutput)
    {
        return natIsOSDOutputEnabled (osdOutput);
    }
    */

    /**
     * Sets the OSD input resolution.
     *
     * The OSD resolution configuration is applicable only in STB platforms that support HD.
     *
     * @param inputResolution   OSD resolution. The following configurations are supported -
     *                          RESOLUTION_SD          - For setting SD Resolution.
     *                          RESOLUTION_HD_1280X720 - For setting HD Resolution.
     *
     * @return                  <code>boolean</code> True if the setting was successful, otherwise returns False.
     */
    public
    boolean setInputResolution(int inputResolution)
    {
        return setDisplayResolution(inputResolution);
    }

    public
    int getScreenResolution() throws HeadlessException
    {
        return 72;
    }
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    public
    void sync()
    {
    }
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    public
    int checkImage(Image image,int width,int height,ImageObserver observer)
    {
        return  java.awt.image.ImageObserver.WIDTH |
                java.awt.image.ImageObserver.HEIGHT |
                java.awt.image.ImageObserver.PROPERTIES |
                java.awt.image.ImageObserver.ALLBITS;
    }

    public
    Image createImage(byte[] imagedata,int imageoffset,int imagelength)
    {
        return new com.nds.core.awt.ImageImplementation( imagedata, imageoffset, imagelength );
    }

    public void beep()
    {
    }
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /* Native call to get the Current resolution */
    public int getUserPrefDisplayResolution()
    {
        return natgetUserPrefDisplayResolution();
    }
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Method to know whether Screen Saver is enabled or not
     *
     * @return boolean: true - If Screensaver is enabled
     *                  false otherwise.
     * @throws STBException
     *             If Screen Saver Settings could not be read from NVRAM.
     */
    public boolean isScreenSaverEnabled() throws STBException
    {
        boolean isEnabled = true;
        int ret = JNI_ERROR;

        ret = natIsScreenSaverEnabled();

        if(ret == JNI_ERROR) {
            throw new STBException(STBException.NVRAM_GET_FAILED);
        }

        if(ret == 0) {
            isEnabled = false;
        }

        return isEnabled;
    }

    /**
     * Gets the Screensaver Timeout duration from NVRAM.
     *
     * @return int: Timeout duration.
     * @throws STBException
     *             If Screen Saver Settings could not be read from NVRAM.
     */
    public int getScreenSaverTimeOut() throws STBException
    {
        int timeoutDuration = JNI_ERROR;

        timeoutDuration = natGetScreenSaverTimeOut();

        if(timeoutDuration == JNI_ERROR) {
            throw new STBException(STBException.NVRAM_GET_FAILED);
        }

        return timeoutDuration;
    }

    /**
     * Gets the Screensaver Type from NVRAM.
     *
     * @return int: Screensaver Type.
     * @throws STBException
     *             If Screen Saver Settings could not be read from NVRAM.
     */
    public int getScreenSaverType() throws STBException
    {
        int screenSaverType = JNI_ERROR;

        screenSaverType = natGetScreenSaverType();

        if(screenSaverType == JNI_ERROR) {
            throw new STBException(STBException.NVRAM_GET_FAILED);
        }

        return screenSaverType;
    }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    private static native int natgetImageInfo( byte[] data, int offset, int actualDataLength , Object obj);
    private static native int natgetImageInfo( int resourcePoolID, byte resourceSchemaID, int resourceID, Object obj);
    private static native int natgetImageInfo( com.nds.core.CoreFile cf, Object obj);

    /**
     * Gets the image info, from the given byte array
     *
     * @param   data        An array holding the raw binary data of the image file to be decoded.
     * @param   offset      Offset into <code>data</code> for the first byte of the image file.
     * @param   actualDataLength       Number of bytes from <code>data[offset]</code> which should be treated
     *                      as the data source.
     *
     * @return ImageInfo    Returns <code>imageinfo</code> details.
     */
    public static ImageInfo
    getImageInfo( byte[] data, int offset, int actualDataLength  )
    {
        if ((data == null) ||
            (offset < 0) || (actualDataLength  <= 0) ||
            (offset + actualDataLength  > data.length))
        {
            throw new IllegalArgumentException("Illegal argument to getImageInfo using data/offset/length.");
        }
        final ImageInfo obj = new ImageInfo();
        natgetImageInfo( data, offset, actualDataLength, obj );
        return obj;
    }

    /**
     * Gets the image info, from the given corefile
     *
     * @param   cf
     *
     * @return ImageInfo    Returns <code>imageinfo</code> details.
     */
    public static ImageInfo getImageInfo( com.nds.core.CoreFile cf)
    {
        if (cf == null)
        {
            throw new IllegalArgumentException("Illegal argument to getImageInfo using CoreFile.");
        }
        final ImageInfo obj = new ImageInfo();
        natgetImageInfo(cf , obj);
        return obj;
    }
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * @deprecated Use the new constructor  {@link #getImageInfo(int resourcePoolID, byte resourceSchemaID, int resourceID)}<br>
     * Gets the image information from the given image data
     *
     * @param resourceIDType    is the identifier for the images resource pool.
     * @param resourceID
     *
     * @return ImageInfo    Returns <code>imageinfo</code> details.
     */
    public static ImageInfo getImageInfo(byte resourceIDType, int resourceID)
    {
        return getImageInfo(-1 /* Resource pool ID doesn't exist for old GIRGIT_1_0 resource pool */, resourceIDType, resourceID);
    }


    /**
     * Gets the image information from the given image data
     *
     * @param resourcePoolID	identifier of resource pool. Pass the constant <code>ResourcePoolConstants.RESOURCE_POOL_ID_GIRGIT_1_0</code> when using older GIRGIT_1_0 resource pool.
     * @param resourceSchemaID	resource type identifier. Valid types are GIRGIT_IMAGE and CUSTOM image resource.
     * @param resourceID		identifier of the resource in resourcepool.
     *
     * @return ImageInfo    Returns <code>imageinfo</code> details.
     */
    public static ImageInfo getImageInfo(int resourcePoolID, byte resourceSchemaID, int resourceID)
    {
    	final ImageInfo obj = new ImageInfo();
        natgetImageInfo(resourcePoolID, resourceSchemaID, resourceID, obj);
        return obj;
    }
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}


