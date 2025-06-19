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
*  Task/Module Name    :  com.nds.core.daVinci.Canvas object implementation
*  File Name           :  Canvas.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.35.1.2  $$Author:   latishg  $$Date:   Feb 22 2007 20:25:48  $
*
******************************************************************************/

package com.nds.core.daVinci;

import java.awt.Color;
import java.awt.Dimension;
import java.awt.Point;
import java.awt.Rectangle;
import java.util.Hashtable;


/**
 * <p>Low level graphics : daVinci API (Canvas).</p>
 *
 * <p>This class describes a graphics rendering "surface" for use with daVinci.</p>
 *
 * <p>
 * A number of data types have been imported from <code>java.awt</code> to provide
 * a good "half-way-house" between the AWT standard, and the efficiency of using
 * the lower level graphics provided by daVinci.
 * <li><code>java.awt.Color</code></li>
 * <li><code>java.awt.Dimension</code></li>
 * <li><code>java.awt.Point</code></li>
 * <li><code>java.awt.Polygon</code></li>
 * <li><code>java.awt.Rectangle</code></li>
 * </p>
 *
 * <h3>Image format Support</h3>
 * <p>The canvas constructor which is used to decode Image files to a useable form
 * <code>Canvas(String type, byte[] data, int offset, int length)</code> supports
 * the following image file formats.
 * <table border="1" width="100%">
 * <tr>
 * <td>PNG - non-interlaced</td><td>4 and 8 bit color depths - with transparency</td>
 * </tr>
 * <tr>
 * <td>PNG - non-interlaced</td><td>24 bit color depths - no transparency</td>
 * </tr>
 * <tr>
 * <td>PNG - non-interlaced</td><td>32 bit color depths - with transparency</td>
 * </tr>
 * <tr>
 * <td>Windows BMP</td><td>8 bit color depths with RLE8 compression. Not supported for Fusion</td>
 * </tr>
 * <tr>
 * <td>Windows DIB</td><td>8 bit color depths with no compression</td>
 * </tr>
 * <tr>
 * <td>JPEG</td><td>24bit progressive and sequential encoded JPEGs supported. Arthimetic encoded JPEGs are not supported.</td>
 * </tr>
 * <tr>
 * <td>MPEG</td><td>MPEG Iframe are supported.</td>
 * </tr>
 * </table>
 * </p>
 *
 * <h3>BLITting limitations</h3>
 * <p>Currently, blitting operations which require rotation will fail as
 * an error.</p>
 *
 * <p>Blit operations have no effect if the source and destination areas don't fit entirely
 * within their display canvases - (no pixel clipping on blits). </p>
 *
 * <h3>A Note on XOR rendering</h3>
 * <p>XOR mode rendering is only applicable to graphics primitives. Canvas blits and copies
 * operate on pure pixels, ignoring any XOR setting.</p>
 *
 * <p>XOR mode is not supported.</p>
 *
 * <h3>Custom Palette Limitations</h3>
 * <p>
 * There is only one palette for all canvasses. Setting a custom palette in one canvas
 * will affect all canvasses and may cause undesirable results if existing canvasses
 * already contain graphics. It is recommended to set a custom palette before creating
 * and drawing to canvasses.
 * </p>
 * <p>For Fusion: Palette limitations do not apply.</p>
 *
 * <a name="canvastypes"><h3>Canvas types</h3></a>
 * <p>
 * The driver type to use for a surface is specified with a string
 * argument to the contructors.  Currently the allowable driver types
 * are:
 * <ul>
 * <li><code>"VISIBLE_SCREEN"</code> - a driver which allows access to the visible OSD area</li>
 * <li><code>"OFF_SCREEN"</code> - a driver which allows access to the second OSD plane</li>
 * <li><code>"DYNAMIC_MEMORY"</code> - a driver which creates an off-screen context in memory</li>
 * <li> Few of the canvas constructor which are allowing <code>VISIBLE_SCREEN </code> and <code> OFF_SCREEN
 * </code> as a type will allow plane names also. The canvas will be created on the specified plane and the memory
 * asscociated with plane will be used for this purpose and thus, no additional memory is required.<br/>
 * <b> IMPORTANT: </b> Currently feature plane is not available for interactives . </li>
 * </ul>
 * </p>
 *
 * <h3>Exceptions</h3>
 * <p>In addition to any exceptions marked within method descriptions - all
 * daVinci API calls are capable of throwing the following exceptions<p>
 *
 * <li>{@link java.lang.OutOfMemoryError}&nbsp;
 * Thrown if the daVinci engine cannot find enough memory to complete an operation.
 * </li>
 *
 * <li>{@link java.lang.IllegalArgumentException}&nbsp;
 * Thrown for a bad parameter, for instance a <code>null</code> reference when inappropriate,
 * a <code>negative</code> value which makes no sense (such as a pointSize), or a length which is too large.
 * </li>
 *
 * <li>{@link java.lang.Error}&nbsp;
 * Thrown by default when an error occurred which did not generate one of the above events.
 * </li>
 *
 */
public final
class Canvas
{
    /**
     * The underlying API's native code reference for this instance.
     */
    private
    int         nativeObjectReference       =   0;

    /**
     * Constant describing the length of the string for the error message.
     */
    private   int   ERROR_MESSAGE_STRING_LENTH       =   512;

    /* ******************************************************************** */

    /**
     * A generic constant used to select a "transparent" rendering mode for
     * operations where more than one possiblity exists. The constant controls the behavior
     * of text background rendering.
     *
     * @see #setTextMode
     */
    public static final int TRANSPARENT     =   0x00;

    /**
     * A generic constant used to select an "opaque" rendering mode for
     * operations where more than one possiblity exists. The constant controls the behavior
     * of text background rendering.
     *
     * @see #setTextMode
     */
    public static final int OPAQUE          =   0x01;

    /**
    *A generic constant used to select a text rendering mode where OSD
    *is overwritten with text. No blending would be done when this mode is selected.
    *This mode can also be used in combination with existing modes (TRANSPARENT and OPAQUE).
    *
    * @see #setTextMode
    */
    public static final int TEXT_MODE_NO_BLEND   =   0X02;



    /**
     * A generic constant used to select normal render option. This is the
     * default option for OPAQUE mode.
     *
     * @see #setTextMode
     */
    public static final int TEXT_MODE_OPTION_NORMAL         = 0x00;

    /**
     * A generic constant used only with "transparent" rendering mode for
     * operations where outline based font rendering is done. Using this
     * option with "Opaque" mode shall produce undefined behavior.This mode is
     * currently supported for Sinotype fonts only. Using this option with
     * any other type of fonts has no effect. This is the default option for
	 * transparent mode.
     *
     * @see #setTextMode
     */
    public static final int TEXT_MODE_OPTION_STROKE        = 0x10;

    /**
     * A generic constant used only with "transparent" rendering mode for
     * operations where multiple transparent levels for the font color is
     * used to achieve anti-aliasing. Using this option with "Opaque" mode
     * shall produce undefined behavior. It will be the responsibility of
     * the application to use this option correctly. This option is currently
     * supported for Sinotype fonts only. Using this option with any other
     * type of fonts has no effect.
     *
     * @see #setTextMode
     */
    public static final int TEXT_MODE_OPTION_MULTIPLE_ALPHA = 0x20;

    /**
     * A generic constant which indicates the default partition ID.  
     */
    public static final int DEFAULT_PARTITION_ID = 0x00;

    /**
     * A generic constant which indicates the default cache priority.  
     */
    public static final int DEFAULT_CACHE_PRIORITY = 0x00;
    
    /* ******************************************************************** */

    private native void constructor(String type, int x, int y, int width, int height);
    private native void constructor(String type, byte[] data, int offset, int length);
    private native void constructor(int ref);
    private native void constructor(String type, com.nds.core.CoreFile cf);
    private native void constructor(String type, com.nds.core.CoreFile cf,int width, int height);
    private native void constructor(String type, int resourcePoolID, byte resourceSchemaID, int ResourceID);
    private native void natCanvasNativeFinalizer();
    private native void constructor(String type, NativeImageData imageData);
    private native void constructor(String canvasType, String imageURL, int partitionID, int cachePriority);

    /* ******************************************************************** */

	/**
     * To find if canvas is of type "DYNAMIC_MEMORY", "OFF_SCREEN" or "ONSCREEN". If it is not these, it returns "OTHER" 
     */
	protected native String natGetCanvasType();
	
	/**
     * Returns the Canvas name, which is nothing but the type field of the Canvas during its creation from a plane.
     */
	protected native String natGetCanvasName();

	/**
     * To get the Area of the Canvas (Position, width and height)
     */
    protected native void natGetArea(Rectangle area);

    private
    Canvas(int nat)
    {
        try
        {
            constructor(nat);
        }
        catch(OutOfMemoryError e)
        {
            /* CQ23518 WG : Canvas objects use CMM memory therefore if an out of memory
               exception occurs then force a garbage collect and try again */
            System.gc();
            constructor(nat);
        }
    }

    /**
     * Construct a new rendering context.
     *
     * @param   type        The driver type.  See {@linkplain <a href="#canvastypes">overview</a> for supported values.}
     * @param   x           If the requested driver is a "screen" driver, this parameter
     *                      specifies the X coordinate of the top-left corner of the screen
     *                      portion to use as 0,0 for the new context. Other driver types
     *                      ignore this parameter.
     * @param   y           If the requested driver is a "screen" driver, this parameter
     *                      specifies the Y coordinate of the top-left corner of the screen
     *                      portion to use as 0,0 for the new context. Other driver types
     *                      ignore this parameter.
     * @param   width       Requested width in pixels of the new display area. For "screen"
     *                      displays this must fit within physical screen limitations or an
     *                      exception will occur.
     * @param   height      Requested height in pixels of the new display area. For "screen"
     *                      displays this must fit within physical screen limitations or an
     *                      exception will occur.
     */
    public
    Canvas(String type, int x, int y, int width, int height)
    {
        try
        {
            constructor(type, x, y, width, height);
        }
        catch(OutOfMemoryError e)
        {
            /* CQ23518 WG : Canvas objects use CMM memory therefore if an out of memory
               exception occurs then force a garbage collect and try again */
            System.gc();
            constructor(type, x, y, width, height);
        }
    }

    /**
     * A form of the generic constructor, with different parameters.
     *
     * @see com.nds.core.daVinci#Canvas(string,int,int,int,int)
     *
     * @param   type        The driver type.  See {@linkplain <a href="#canvastypes">overview</a> for supported values.}
     * @param   topLeft     Top left corner for display (if appropriate).
     * @param   size        Size of context.
     */
    public
    Canvas(String type, Point topLeft, Dimension size)
    {
        this(type, topLeft.x, topLeft.y, size.width, size.height);
    }

    /**
     * Construct a new rendering context and attempt to fill it's area with an image
     * as decoded from the passed image byte array.
     *
     * <p>
     * Only memory drivers such as DYNAMIC_MEMORY can support this form of constructor. Specifying any other
     * driver type will cause an exception.
     * </p>
     *
     * <p>
     * The size of the resulting context is derived from the size of the decoded image data.
     * If the image type / data, is not recognized, the resulting surface will have a size
     * of 0,0 pixels.
     * If the decoding of the Image fails, ImageException shall be thrown & for other types of
     * errors, IllegalArgumentException shall be thrown.
     * </p>
     *
     * @param   type        The driver type - must be a memory driver, currently only DYNAMIC_MEMORY is valid.  See {@linkplain <a href="#canvastypes">overview</a> for all values.}
     * @param   imageData    object to which holds byte array of image to be decoded.
     */
    public Canvas(String type, NativeImageData imageData) {
        type = type.toUpperCase();

        if ((imageData == null) || (type == null)) {
            throw new NullPointerException();
        }
        if (!type.equals("DYNAMIC_MEMORY")
                || imageData.getHandle() == NativeImageData.INVALID_HANDLE) {
            throw new IllegalArgumentException();
        }

        try {
            constructor(type, imageData);
        } catch (OutOfMemoryError e) {
            System.gc();
            constructor(type, imageData);
        } catch (IllegalArgumentException i) {
            /*
             * Check to see if its an image related error, else throw
             * IllegalArgumentException
             */
            System.gc();

            int iErrorCode = 1;
            final byte ExceptionMsg[] = new byte[ERROR_MESSAGE_STRING_LENTH];

            iErrorCode = GettheError(ExceptionMsg);

            if (iErrorCode == 0) // it's an Image error | OK = 0
            {
            	final String ExceptionStr = new String(ExceptionMsg);

            	final ImageException ie = new ImageException(ExceptionStr);
                throw ie;
            } else {
                throw new IllegalArgumentException();
            }
        }
    }

    /**
     * This constructor form defaults the top-left vertex to 0,0.
     *
     * @see com.nds.core.daVinci#Canvas(string,int,int,int,int)
     *
     * @param   type        The driver type.  See {@linkplain <a href="#canvastypes">overview</a> for supported values.}
     * @param   size        Size of context.
     */
    public Canvas(String type, Dimension size) {
        this(type, 0, 0, size.width, size.height);
    }

    /**
     * Construct a new rendering context and attempt to fill it's area with an image
     * as decoded from the passed binary data (maximum of 65534 bytes).
     * For larger data sizes, use the {@link #Canvas(String type, CoreFile cf)} constructor.
     *
     * <p>
     * Only memory drivers such as DYNAMIC_MEMORY can support this form of constructor. Specifying any other
     * driver type will cause an exception.
     * </p>
     *
     *<p>
     * For Fusion:All driver types are supported. See {@linkplain <a href="#canvastypes">overview</a> for supported driver types.}
     *</p>
     *
     * <p>
     * The size of the resulting context is derived from the size of the decoded image data.
     * If the image type / data, is not recognized, the resulting surface will have a size
     * of 0,0 pixels.
     * If the decoding of the Image fails, ImageException shall be thrown & for other types of
     * errors, IllegalArgumentException shall be thrown.
     * </p>
     *
     * @param   type        The driver type - must be a memory driver, currently only DYNAMIC_MEMORY is valid.  See {@linkplain <a href="#canvastypes">overview</a> for all values.}
     *                      For Fusion:All driver types are supported. See {@linkplain <a href="#canvastypes">overview</a> for all values.}
     * @param   data        An array holding the raw binary data for the image file to be decoded.
     * @param   offset      Offset into <code>data</code> for the first byte of the image file.
     * @param   length      Number of bytes from <code>data[offset]</code> which should be treated
     *                      as the data source (maximum of 65534, otherwise an IllegalArgumentException is thrown).
     */
    public
    Canvas(String type, byte[] data, int offset, int length)
    {
        type = type.toUpperCase();
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	if (!type.equals("DYNAMIC_MEMORY"))
       {
            throw new IllegalArgumentException("Illegal driver-type for a Canvas constructor using data/offset/length: only DYNAMIC_MEMORY is allowed.");
        }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

        if ((data == null) ||
            (offset < 0) || (length <= 0) ||
            (offset + length > data.length) || (length > 65534))
        {
            throw new IllegalArgumentException("Illegal argument to a Canvas constructor using data/offset/length.");
        }

        try
        {
            constructor(type, data, offset, length);
        }
        catch(OutOfMemoryError e)
        {
            /* CQ23518 WG : Canvas objects use CMM memory therefore if an out of memory
               exception occurs then force a garbage collect and try again */
            System.gc();
            constructor(type, data, offset, length);
        }
        catch(IllegalArgumentException i)
        {
            /* Check to see if its an image related error,
                else throw IllegalArgumentException */

            System.gc();

            int iErrorCode = 1;
            final byte ExceptionMsg[] = new byte[ERROR_MESSAGE_STRING_LENTH];

            iErrorCode = GettheError(ExceptionMsg);


            if (iErrorCode == 0) // it's an Image error | OK = 0
            {
            	final String ExceptionStr = new String(ExceptionMsg);
                //System.out.println(">>>>.. THREW AN IMAGE EXCEPTION :) "+ExceptionStr);
            	final ImageException ie = new ImageException(ExceptionStr);
                throw ie;
            }
            else
            {
                 //System.out.println(">>>>.. THREW AN IllegalArgumentException ");
                 throw new IllegalArgumentException("Illegal argument to a Canvas constructor");
            }

        }
    }

    /**
     * Construct a Canvas directly from data in a {@link com.nds.core.CoreFile}
     * (data may be larger than 65534 bytes).
     *
     * <p>
     * Only memory drivers such as DYNAMIC_MEMORY can support this form of constructor. Specifying any other
     * driver type will cause an exception.
     * </p>
     *
     *<p>
     * For Fusion:All driver types are supported. See {@linkplain <a href="#canvastypes">overview</a> for supported driver types.}
     *</p>
     *
     * <p>
     * The size of the resulting context is derived from the size of the decoded image data.
     * If the image type / data, is not recognized, the resulting surface will have a size
     * of 0,0 pixels.
     * If the decoding of the Image fails, ImageException shall be thrown & for other types of
     * errors, IllegalArgumentException shall be thrown.
     * </p>
     *
     * @param   type        The driver type - must be a memory driver, currently only DYNAMIC_MEMORY is valid.
     *                      For Fusion:All driver types are supported. See {@linkplain <a href="#canvastypes">overview</a> for all values.}
     * @param   cf          Acquired Image file.
     *
     */
    public Canvas(String type, com.nds.core.CoreFile cf)
    {
        try
        {
            constructor(type, cf);
        }
        catch(OutOfMemoryError e)
        {
            /* CQ23518 WG : Canvas objects use CMM memory therefore if an out of memory
               exception occurs then force a garbage collect and try again */
            System.gc();
            constructor(type, cf);
        }
        catch(IllegalArgumentException i)
        {
            /* Check to see if its an image related error,
                else throw IllegalArgumentException */

            System.gc();

            int iErrorCode = 1;
            final byte ExceptionMsg[] = new byte[ERROR_MESSAGE_STRING_LENTH];

            iErrorCode = GettheError(ExceptionMsg); // for structure based design

            if (iErrorCode == 0) // it's an Image error | OK = 0
            {
            	final String ExceptionStr = new String(ExceptionMsg);
                //System.out.println(">>>>.. THREW AN IMAGE EXCEPTION :) "+ExceptionStr);
            	final ImageException ie = new ImageException(ExceptionStr);
                throw ie;
            }
            else
            {
                 //System.out.println(">>>>.. THREW AN IllegalArgumentException ");
                 throw new IllegalArgumentException("Illegal argument to a Canvas constructor");
            }
        }
    }


	/**
     * Construct a Canvas for the given width and height from data in a {@link com.nds.core.CoreFile}
     * (data may be larger than 65534 bytes).
     *
     * <p>
     * Only memory driver  can support this form of constructor is ( DYNAMIC_MEMORY) . Specifying any other
     * driver type will cause an exception.Animated gif is also not supported.
     * </p>
     *
     * <p>
     * If the image type / data, is not recognized, the resulting surface will have a size
     * of 0,0 pixels.
     * If the decoding of the Image fails, ImageException shall be thrown & for other types of
     * errors, IllegalArgumentException shall be thrown.
     * </p>
     *
     * @param   type      The driver type - must be a memory driver, currently only DYNAMIC_MEMORY is valid.  See {@linkplain <a href="#canvastypes">overview</a> for all values.}
     * @param   cf          Acquired Image file.
     * @param   width     Requested width in pixels of the new display area. For "screen"
     *                            displays this must fit within physical screen limitations or an  exception will occur.
     * @param   height    Requested height in pixels of the new display area. For "screen"
     *                            displays this must fit within physical screen limitations or an  exception will occur.
     *
     */
    public Canvas(String type, com.nds.core.CoreFile cf, int width, int height)
    {
        type = type.toUpperCase();
        if (!type.equals("DYNAMIC_MEMORY"))
        {
            throw new IllegalArgumentException("Illegal driver-type for a Canvas constructor using corefile/width/height: only DYNAMIC_MEMORY is allowed.");
        }
        if ((width <= 0) || (height <= 0))
        {
            throw new IllegalArgumentException("Illegal argument to a Canvas constructor using corefile/width/height.");
        }
        try
        {
            constructor(type, cf, width, height);
        }
        catch(OutOfMemoryError e)
        {
            System.gc();
            constructor(type, cf,width,height);
        }
        catch(IllegalArgumentException i)
        {
            /* Check to see if its an image related error,
                else throw IllegalArgumentException */

            System.gc();

            int iErrorCode = 0;
            final byte bExceptionMsg[] = new byte[ERROR_MESSAGE_STRING_LENTH];

            iErrorCode = GettheError(bExceptionMsg); // for structure based design
            if (iErrorCode == 0) // it's an Image error | OK = 0
            {
            	final String sExceptionStr = new String(bExceptionMsg);
                final ImageException ie = new ImageException(sExceptionStr);
                throw ie;
            }
            else
            {
               throw new IllegalArgumentException("Illegal argument to a Canvas constructor");
            }
        }
    }


    /**
     * Create a new graphics context which is an exact clone of this. A cloned context
     * uses the same screen memory as the original, and initially inherits the same
     * clip, origin and color attributes.
     */
    public
    Canvas clone()
    {
        return new Canvas(nativeObjectReference);
    }

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
   /**
    * @deprecated Use the new constructor  {@link #Canvas(String type, int resourcePoolID, byte resourceSchemaID, int resourceID)}<br>
    * Constructor meant for Java EPG canvas (NOTE : ITV app shouldn't use this
    * for any purpose)
    *
    * @param type
    * @param resourceIDType
    * @param ResourceID
    */
	public Canvas(String type, byte resourceIDType, int ResourceID) {
	    this(type, -1 /* Resource pool ID doesn't exist for old GIRGIT_1_0 resource pool */, resourceIDType, ResourceID );
	}

    /**
     * Constructor meant for Java EPG to create canvas from Resourcepool data. (NOTE : ITV app shouldn't use this
     * for any purpose)
     *
     * <p>
     * Only memory drivers such as DYNAMIC_MEMORY can support this form of constructor. Specifying any other
     * driver type will cause an exception.
     * The size of the resulting context is derived from the size of the decoded image data.
     * </p>
     * <p>
     * If the decoding of the Image fails, ImageException shall be thrown & for other types of
     * errors, IllegalArgumentException shall be thrown.
     * </p>
     * @param type 				The driver type - must be a memory driver, currently only DYNAMIC_MEMORY is valid.  See {@linkplain <a href="#canvastypes">overview</a> for all values.}
     * @param resourcePoolID 	identifier of resource pool. Pass the constant <code>ResourcePoolConstants.RESOURCE_POOL_ID_GIRGIT_1_0</code> when using older GIRGIT_1_0 resource pool.
     * @param resourceSchemaID  resource type identifier. Valid types are GIRGIT_IMAGE and CUSTOM image resource.
     * @param resourceID 		identifier of the resource in resourcepool.
    */
    public Canvas(String type, int resourcePoolID, byte resourceSchemaID, int resourceID) {
         type = type.toUpperCase();
         if (!type.equals("DYNAMIC_MEMORY"))
         {
             throw new IllegalArgumentException("Illegal driver-type for a Canvas constructor using resource pool: only DYNAMIC_MEMORY is allowed.");
         }
         try
         {
             constructor(type, resourcePoolID, resourceSchemaID, resourceID);
         }
         catch (OutOfMemoryError e)
         {
             System.gc();
             constructor(type, resourcePoolID, resourceSchemaID, resourceID);
         }
         catch(IllegalArgumentException i)
         {
             /* Check to see if its an image related error,
                 else throw IllegalArgumentException */

             System.gc();

             int iErrorCode = 0;
             final byte bExceptionMsg[] = new byte[ERROR_MESSAGE_STRING_LENTH];

             iErrorCode = GettheError(bExceptionMsg); // for structure based design
             if (iErrorCode == 0) // it's an Image error | OK = 0
             {
            	 final String sExceptionStr = new String(bExceptionMsg);
                 final ImageException ie = new ImageException(sExceptionStr);
                 throw ie;
             }
             else
             {
                 throw new IllegalArgumentException("Illegal argument to a Canvas constructor");
             }
         }
    }

    /**
     * Constructor meant for Java EPG to create a new rendering context and fill its area with an 
     * image stored at the given URL. (NOTE : ITV app shouldn't use this
     * for any purpose)
     *
     * <p>
     * Only Canvas of DYNAMIC_MEMORY type can support this form of constructor. 
     * Specifying any other canvas type will cause an exception.
     * The size of the resulting canvas is derived from the size of the decoded image data.
     * </p>
     * <p>
     * If the decoding of the Image fails, ImageException shall be thrown and for other types of
     * errors, IllegalArgumentException shall be thrown.
     * </p>
     * <p>
     * As of now , local files with the scheme names file://, ffs://, bfs:// and hdd:// are supported. Specifying scheme  
     * name other than  this will result in IllegalArgumentException.
     * </p> 
     * @param canvasType 	The driver type - must be a memory driver, currently only DYNAMIC_MEMORY is valid.  
     *                                   See {@linkplain <a href="#canvastypes">overview</a> for all values.}
     * @param imageURL 	image URL will be referred to get the image from the respective location.
     * @param partitionID      partitionID  indicates the partition under which images to be cached.
     *                                   Default value to be passed is DEFAULT_PARTITION_ID , if no dedicated 
     *                                   partition is required.
     * @param cachePriority 	priority for caching.Value of zero means not to be considerd for 
     *                                   caching any non-zero value indicates the priority to be considered for 
     *                                   caching.
    */
    public Canvas(String canvasType, String imageURL, int partitionID, int cachePriority)
    {
	    canvasType = canvasType.toUpperCase();
        if (!canvasType.equals("DYNAMIC_MEMORY"))
        {
            throw new IllegalArgumentException("Illegal driver-type for a Canvas constructor using resource pool: only DYNAMIC_MEMORY is allowed.");
        }

        if(!((imageURL.indexOf("ffs://") == -1) || (imageURL.indexOf("bfs://") == -1) || (imageURL.indexOf("hdd://") == -1) || (imageURL.indexOf("file://") == -1)))
        {
            throw new IllegalArgumentException("URL TYPE Illegal driver-type for a Canvas constructor: only ffs://, bfs://, hdd:// and file:// are supported.");
        }
                 
        try
        {
            constructor(canvasType, imageURL, partitionID, cachePriority);
        }       
        catch (OutOfMemoryError e)
        {
            System.gc();
            constructor(canvasType, imageURL, partitionID, cachePriority);
        }
        catch(IllegalArgumentException i)
        {
            /* Check to see if its an image related error, else throw IllegalArgumentException */

            System.gc();
    
            int iErrorCode = 0;
            final byte bExceptionMsg[] = new byte[ERROR_MESSAGE_STRING_LENTH];

            iErrorCode = GettheError(bExceptionMsg); // for structure based design
            if (iErrorCode == 0) // it's an Image error | OK = 0
            {
                final String sExceptionStr = new String(bExceptionMsg);
                final ImageException ie = new ImageException(sExceptionStr);
                throw ie;
            }
            else
            {
                throw new IllegalArgumentException("Illegal argument to a Canvas constructor");
            }
        }                     

    }
	
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//


    /********************************************************************* */
     /* Native Call for checking error related to Image operation & blitEx.*/
     public native int GettheError(byte o_Errorbuf[]);

    /**
     * Translate the current origin.
     *
     * @param   x       New relative X coordinate to use for origin X == 0
     * @param   y       New relative Y coordinate to use for origin Y == 0
     */
    public native void translateOrigin(int x, int y);

    /**
     * Translate the current origin.
     *
     * @param   pt      Point describing the new relative coordinate to use for origin X == 0, Y==0
     */
    public
    void translateOrigin(Point pt)
    {
        translateOrigin(pt.x, pt.y);
    }

    /**
     * Clear any current clip area and return it's bounds to the limits of the
     * original canvas.
     */
    public native void clearClip();

    /**
     * Set a clip area to the given device coordinates.
     *
     * @param   x   X coordinate of the top-left corner of the new clip area. Relative to user origin.
     * @param   y   Y coordinate of the top-left corner of the new clip area. Relative to user origin.
     * @param   w   Width of new clip area. Must be positive.
     * @param   h   Height of new clip area. Must be positive.
     */
    public native void setClip(int x, int y, int w, int h);

    /**
     * Set a clip area to the given device coordinates.
     *
     * @param   pt  Point describing the top-left coordinate of the new clip area. Relative to user origin.
     * @param   sz  Size of clip area. Both width and height must be positive.
     */
    public
    void setClip(Point pt, Dimension sz)
    {
        setClip(pt.x,pt.y,sz.width,sz.height);
    }

    /**
     * Set a clip area to the given device coordinates.
     *
     * @param   r   Describes the position and size of the new clip area relative
     *              to the user origin. The rectangle must be specified with positive
     *              width and height.
     */
    public
    void setClip(Rectangle r)
    {
        setClip(r.x, r.y, r.width, r.height);
    }

    /**
     * Modify a canvas's clip area. If there is a clip area present, the new one will be the
     * intersection between the current one and the specified bounds. If there is no clip
     * present, the clip will be set to the intersection between the device bounds and the
     * specified.
     *
     * @param   canvas      Canvas to operate on.
     * @param   x           X coordinate of the top-left pixel of the clip bound.
     * @param   y           Y coordinate of the top-left pixel of the clip bound.
     * @param   w           width of the clip bound.
     * @param   h           height of the clip bound.
     */
    public native void chainClip(int x, int y, int w, int h);

    /**
     * Get a contexts current clip area.
     *
     * @param   x       <code>Integer</code> class which on return will hold the user-origin
     *                  relative X coordinate for the top-left corner of the current clip area.
     * @param   y       <code>Integer</code> class which on return will hold the user-origin
     *                  relative Y coordinate for the top-left corner of the current clip area.
     * @param   w       <code>Integer</code> class which on return will hold the width of the
     *                  current clip area.
     * @param   h       <code>Integer</code> class which on return will hold the height of the
     *                  current clip area.
     * @return  <code>true</code> if the returned bounds are as a result of a user clip area
     *          having been previously set. If the return is <code>false</code> then the
     *          returned values are still valid, but were generated from the actual bounds
     *          of the graphics canvas rather than a user clip.
     */
    public native boolean getClip(Integer x, Integer y, Integer w, Integer h);

    /**
     * Get a graphics contexts' current clip area (if any).
     *
     * @see #getClip
     *
     * @return  If there is a user supplied clip area active, the return result is an
     *          instance of a <code>Rectangle</code> which describes the user-origin relative
     *          clip area. Otherwise <code>null</code> is returned.
     */
    public
    Rectangle getClip()
    {
    	final Integer x   =   new Integer(0);
    	final Integer y   =   new Integer(0);
        final Integer w   =   new Integer(0);
        final Integer h   =   new Integer(0);
        if (getClip(x,y,w,h) == true)
        {
            return new Rectangle(x.intValue(), y.intValue(), w.intValue(), h.intValue());
        } else
        {
            return null;
        }
    }

    /* ******************************************************************** */

    /**
     * Get the total width of this graphics context, regardless of any clipping
     * and ignoring any translation of the origin.
     *
     * @return  pixel width of context.
     */
    public native int getAbsoluteWidth();

    /**
     * Get the total height of this graphics context, regardless of any clipping
     * and ignoring any translation of the origin.
     *
     * @return  pixel height of context.
     */
    public native int getAbsoluteHeight();

    /**
     * Get the total size of the context, ignoring any translation and clipping.
     *
     * @return  dimension in pixels of the canvas.
     */
    public
    Dimension getAbsoluteSize()
    {
        return new Dimension(getAbsoluteWidth(), getAbsoluteHeight());
    }

    /* ******************************************************************** */

    /**
     * Set the pixel width of any lines to be rendered in this context.
     *
     * <p>Currently <code> width </code> must be positive. Extra pixels for lines
     * wider than single pixel, descend to the right and down.</p>
     *
     * @param   width       New line width.
     */
    public native void setLineWidth(int width);

    /**
     * Get the pixel width of any lines to be rendered in this context.
     *
     * @return  pixel width of any lines.
     */
    public native int getLineWidth();

    /* ******************************************************************** */

    /**
     * Set the color used for simple graphics primitives (lines etc.)
     *
     * @param   rgba    Color representation as a 32 bit number.
     *                  (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     *
     * @see java.awt.Color#getRGB
     */
    public native void setGraphicColor(int rgba);

    /**
     * Set the color used for simple graphics primitives (lines etc.)
     *
     * @param   c       A color instance.
     *
     * @see java.awt.Color#Color
     */
    public
    void setGraphicColor(Color c)
    {
        setGraphicColor(c.getRGB());
    }

    /**
     * Set the color used for simple graphics primitives (lines etc.)
     *
     * @param   red     Red component of color. 0 .. 255
     * @param   green   Green component of color. 0 .. 255
     * @param   Blue    Blue component of color. 0 .. 255
     * @param   alpha   Alpha component of color. 0 .. 255
     */
    public
    void setGraphicColor(int red, int green, int blue, int alpha)
    {
        setGraphicColor((alpha << 24) | (red << 16) | (green << 8) | blue);
    }

    /**
     * Get the color used for simple graphics primitives (lines etc.)
     *
     * @return  Color representation as a 32 bit number. (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     *
     * @see java.awt.Color#getRGB
     */
    public native int  getGraphicColorRGBA();

    /**
     * Get the color used for simple graphics primitives (lines etc.)
     *
     * @return  A <code>java.awt.Color</code> object.
     *
     * @see java.awt.Color#Color
     */
    public
    Color getGraphicColor()
    {
        return new Color(getGraphicColorRGBA(), true);
    }

    /* ******************************************************************** */

    /**
     * Set the color used for filled graphics primitives (rectangles, polygons etc.)
     *
     * @param   rgba    Color representation as a 32 bit number.
     *                  (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     *
     * @see java.awt.Color#getRGB
     */
    public native void setBrushColor(int rgba);

    /**
     * Set the color used for filled graphics primitives (rectangles, polygons etc.)
     *
     * @param   c       A color instance.
     *
     * @see java.awt.Color#Color
     */
    public
    void setBrushColor(Color c)
    {
        setBrushColor(c.getRGB());
    }

    /**
     * Set the color used for filled graphics primitives (rectangles, polygons etc.)
     *
     * @param   red     Red component of color. 0 .. 255
     * @param   green   Green component of color. 0 .. 255
     * @param   Blue    Blue component of color. 0 .. 255
     * @param   alpha   Alpha component of color. 0 .. 255
     */
    public
    void setBrushColor(int red, int green, int blue, int alpha)
    {
        setBrushColor((alpha << 24) | (red << 16) | (green << 8) | blue);
    }

    /**
     * Get the color used for filled graphics primitives (rectangles, polygons etc.)
     *
     * @return  Color representation as a 32 bit number. (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     *
     * @see java.awt.Color#getRGB
     */
    public native int  getBrushColorRGBA();

    /**
     * Get the color used for filled graphics primitives (rectangles, polygons etc.)
     *
     * @return  A <code>java.awt.Color</code> object.
     *
     * @see java.awt.Color#Color
     */
    public
    Color getBrushColor()
    {
        return new Color(getBrushColorRGBA(), true);
    }

    /* ******************************************************************** */

    /**
     * Set the color used for text foreground.
     *
     * @param   rgba    Color representation as a 32 bit number.
     *                  (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     *
     * @see java.awt.Color#getRGB
     */
    public native void setTextColor(int rgba);

    /**
     * Set the color used for text foreground.
     *
     * @param   c       A color instance.
     *
     * @see java.awt.Color#Color
     */
    public
    void setTextColor(Color c)
    {
        setTextColor(c.getRGB());
    }

    /**
     * Set the color used for text foreground.
     *
     * @param   red     Red component of color. 0 .. 255
     * @param   green   Green component of color. 0 .. 255
     * @param   Blue    Blue component of color. 0 .. 255
     * @param   alpha   Alpha component of color. 0 .. 255
     */
    public
    void setTextColor(int red, int green, int blue, int alpha)
    {
        setTextColor((alpha << 24) | (red << 16) | (green << 8) | blue);
    }

    /**
     * Get the color used for text foreground.
     *
     * @return  Color representation as a 32 bit number. (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     *
     * @see java.awt.Color#getRGB
     */
    public native int  getTextColorRGBA();

    /**
     * Get the color used for text foreground.
     *
     * @return  A <code>java.awt.Color</code> object.
     *
     * @see java.awt.Color#Color
     */
    public
    Color getTextColor()
    {
        return new Color(getTextColorRGBA(), true);
    }

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /* ******************************************************************** */

    /**
     * Set the color used for text drop shadow effects.
     *
     * @param   rgba    Color representation as a 32 bit number.
     *                  (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     *
     * @see java.awt.Color#getRGB
     * @see Font#setDropShadow
     */
    public native void setTextShadowColor(int rgba);

    /**
     * Set the color used for text drop shadow effects.
     *
     * @param   c       A color instance.
     *
     * @see java.awt.Color#Color
     * @see Font#setDropShadow
     */
    public
    void setTextShadowColor(Color c)
    {
        setTextShadowColor(c.getRGB());
    }

    /**
     * Set the color used for text drop shadow effects.
     *
     * @param   red     Red component of color. 0 .. 255
     * @param   green   Green component of color. 0 .. 255
     * @param   Blue    Blue component of color. 0 .. 255
     * @param   alpha   Alpha component of color. 0 .. 255
     * @see Font#setDropShadow
     */
    public
    void setTextShadowColor(int red, int green, int blue, int alpha)
    {
        setTextShadowColor((alpha << 24) | (red << 16) | (green << 8) | blue);
    }

    /**
     * Get the color used for text drop shadow effects.
     *
     * @return  Color representation as a 32 bit number. (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     *
     * @see java.awt.Color#getRGB
     * @see Font#setDropShadow
     */
    public native int  getTextShadowColorRGBA();

    /**
     * Get the color used for text drop shadow effects.
     *
     * @return  A <code>java.awt.Color</code> object.
     *
     * @see java.awt.Color#Color
     * @see Font#setDropShadow
     */
    public
    Color getTextShadowColor()
    {
        return new Color(getTextShadowColorRGBA(), true);
    }
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    /* ******************************************************************** */

    /**
     * Set the color used for text area backgrounds when text mode is set
     * to OPAQUE.
     *
     * @param   rgba    Color representation as a 32 bit number.
     *                  (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     *
     * @see java.awt.Color#getRGB
     * @see #setTextMode
     * @see #getTextMode
     */
    public native void setTextBackColor(int rgba);

    /**
     * Set the color used for text area backgrounds when text mode is set
     * to OPAQUE.
     *
     * @param   c       A color instance.
     *
     * @see java.awt.Color#Color
     * @see #setTextMode
     * @see #getTextMode
     */
    public
    void setTextBackColor(Color c)
    {
        setTextBackColor(c.getRGB());
    }

    /**
     * Set the color used for text area backgrounds when text mode is set
     * to OPAQUE.
     *
     * @param   red     Red component of color. 0 .. 255
     * @param   green   Green component of color. 0 .. 255
     * @param   Blue    Blue component of color. 0 .. 255
     * @param   alpha   Alpha component of color. 0 .. 255
     *
     * @see #setTextMode
     * @see #getTextMode
     */
    public
    void setTextBackColor(int red, int green, int blue, int alpha)
    {
        setTextBackColor((alpha << 24) | (red << 16) | (green << 8) | blue);
    }

    /**
     * Get the color used for text area backgrounds when text mode is set
     * to OPAQUE.
     *
     * @return  Color representation as a 32 bit number. (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     *
     * @see java.awt.Color#getRGB
     * @see #setTextMode
     * @see #getTextMode
     */
    public native int  getTextBackColorRGBA();

    /**
     * Get the color used for text area backgrounds when text mode is set
     * to OPAQUE.
     *
     * @return  A <code>java.awt.Color</code> object.
     *
     * @see java.awt.Color#Color
     * @see #setTextMode
     * @see #getTextMode
     */
    public
    Color getTextBackColor()
    {
        return new Color(getTextBackColorRGBA(), true);
    }

    /* ******************************************************************** */

    /**
     * Set the current text rendering mode for this context. All subsequent
     * text render operations will use the new mode. When rendering in OPAQUE
     * mode, the bounding rectangle of a text operation is prefilled with
     * the current text background color.
     *
     * @param   mode        New mode to use.
     *
     * @see     #OPAQUE
     * @see     #TRANSPARENT
     * @see     #TEXT_MODE_NO_BLEND
     * @see     #setTextBackColor
     */
    public native void setTextMode(int mode);

    /**
     * Get the current text rendering mode.
     * @return  Rendering mode being employed for text in this context.
     *
     * @see     #setTextMode
     */
    public native int  getTextMode();

    /* ******************************************************************** */

    /**
     * Set the current font to be used in this device context.
     * @param   f   Instance of the daVinci Font to use for future text operations.
     */
    public native void setFont(Font f);

    /*Note: This API is deprecated. The new Multifont feature will serve this functionality.*/
	/* native api for setting font list */
    /*
	private native void natSetFontList(Font[] fonts);
	*/

    /**
      * Set the current font to be used in this device context. Sets the first font from the input font list.
      * @param   fonts       list of font. Only the first font will be set to Canvas.     
      * <p> <B>NOTE:</B> This API is deprecated. The new Multifont feature will serve this functionality.</p>
      */
	 
	public void setFont(Font[] fonts)
	{
		if (fonts.length > 0)
		{
			setFont(fonts[0]); 
            /*natSetFontList(fonts); //Old implementation */
		}
	}
	
   /**
     * native api for set multifont.
     */
    private native void natSetMultiFont(MultiFont multiFontObj);

    /**
     * Set the MultiFont object for the canvas.
     * @param   multiFontObj:   Instance of the MultiFont to use for future text operations.
     */
    public void setFont(MultiFont multiFontObj)
    {
        natSetMultiFont(multiFontObj);
    }

	 /* native api for getting font list */
    /* private native Font[] natGetFontList();*/
     
     /**
      * Get a reference of the current font that is being used in this device context.
      * @return  An  array of <code>java.awt.Font</code> object with the current font as its first element.
      * <p> <B>NOTE:</B> This API is deprecated since set fontlist is not being used. The new Multifont feature serve that functionality..</p>
      */
    
    public Font[] getFontList()
    {
        Font[] firstFont = new Font[1]; 
        firstFont[0] = getFont(); 
        return firstFont; 
        /*return natGetFontList(); // Old Implementation */
    }
    


    /* ******************************************************************** */

    /**
     * Set the color to use for future XOR drawing masks. When XOR mode is enabled
     * all render operations are subject to it.
     * <p>When writing a color which matches the current XOR color, the current foreground
     * color is actually used.</p>
     * <p>When writing a color which matches the foreground color the current XOR color is used.</p>
     * <p>All other colors are changed in a manner such that performing the same draw operation will return the colors back to normal.</p>
     * <p><i>Note that this is an extremely time-consuming operation and should only be used for small screen areas when necessary.</i></p>
     *
     * @param   rgba    Color representation as a 32 bit number.
     *                  (Bits 24-31 are alpha, 16-23 are red, 8-15 are green, 0-7 are blue).
     */
    public native void setXORMode(int rgba);

	/**
	 * Set the color to use for future XOR drawing masks. When XOR mode is
	 * enabled all render operations are subject to it.
	 * <p>
	 * When writing a color which matches the current XOR color, the current
	 * foreground color is actually used.
	 * </p>
	 * <p>
	 * When writing a color which matches the foreground color the current XOR
	 * color is used.
	 * </p>
	 * <p>
	 * All other colors are changed in a manner such that performing the same
	 * draw operation will return the colors back to normal.
	 * </p>
	 * <p>
	 * <i>Note that this is an extremely time-consuming operation and should
	 * only be used for small screen areas when necessary.</i>
	 * </p>
	 *
	 * @param c
	 *            A color instance.
	 */
	public void setXORMode(Color c) {
		if (c == null) {
			unsetXORMode();
		} else {
			setXORMode(c.getRGB());
		}
	}

    /**
     * Remove any current XOR mode settings and return the canvas to normal rendering mode.
     *
     * @see #setXORMode
     */
    public native void unsetXORMode();

    /* ******************************************************************** */

    /**
     * Copy a given area of a Canvas to a new location.
     *
     * @param   x       X coordinate of a vertex for the source rectangle.
     * @param   y       Y coordinate of a vertex for the source rectangle.
     * @param   w       Width of the source rectangle (can be negative).
     * @param   h       Height of the source rectangle (can be negative).
     * @param   dx      Number of x-pixels to shift when copying (negative = left, positive = right)
     * @param   dy      Number of y-pixels to shift when copying (negative = up, positive = down)
     */
    public native void copyArea(int x, int y, int width, int height, int dx, int dy);

    /* ******************************************************************** */

    /**
     * Draw a line between the two given points using the current line color and line width
     * settings.
     *
     * @param   x1      X coordinate of the start vertex.
     * @param   y1      Y coordinate of the start vertex.
     * @param   x2      X coordinate of the end vertex.
     * @param   y2      Y coordinate of the end vertex.
     */
    public native void drawLine(int x1, int y1, int x2, int y2);

    /**
     * Draw a line between the two given points using the current line color and line width
     * settings.
     *
     * @param   start   Coordinates of the start vertex.
     * @param   end     Coordinates of the end vertex.
     */
    public
    void drawLine(Point start, Point end)
    {
        drawLine(start.x, start.y, end.x, end.y);
    }

    /**
     * Draw a number of lines in the current line color and line width, taking points
     * from arrays of data.
     *
     * @param   xpoints     Array of X coordinates for each vertex in the list.
     * @param   ypoints     Array of Y coordinates for each vertex in the list.
     * @param   npoints     Number of points in the coordinate lists.
     * @param   close       If <code>true</code> this routine will render a final line
     *                      which connects the last and first vertex. Otherwise no
     *                      such closure will take place.
     */
    public native void polyLine(int[] xpoints, int[] ypoints, int npoints, boolean close);

    /**
     * Draw a rectangle in the current line color and using the current line width settings.
     *
     * @param   x       X coordinate of the first vertex.
     * @param   y       Y coordinate of the first vertex.
     * @param   width   Width of the rectangle area. (can be negative)
     * @param   height  Height of the rectangle area. (can be negative)
     */
    public native void drawRect(int x, int y, int width, int height);

    /**
     * Draw a rectangle in the current line color and using the current line width settings.
     *
     * @param   pt      Coordinates of the first vertex.
     * @param   size    Dimensions of the rectangle.
     */
    public
    void drawRect(Point pt, Dimension size)
    {
        drawRect(pt.x, pt.y, size.width, size.height);
    }

    /**
     * Draw a rectangle in the current line color and using the current line width settings.
     *
     * @param   r       Describes the rectangle area to render.
     */
    public
    void drawRect(Rectangle r)
    {
        drawRect(r.x, r.y, r.width, r.height);
    }

    /**
    * Draw an arc, which will fit in the rectangle provided .
    *
    * <p>
    * The arc will start from <code>startAngle</code> and ends at
    *  <code>arcAngle</code> . Angles should be specified in degrees.
    * Whaterer the current coler is set that will be used to draw an arc.
    * Positive value means an anti clockwise direction
    * while a negative value means  clockwise direction.
    * <p>
    * Zero degrees means 3 o'clock position
    * <p>
    * The center of the arc will be calculated from the rectangle whose origin
    * is (<i>x</i>,<i>y</i>) and <code>width</code> and
    *  <code>height</code> specifies the size of the rectangle.
    * <p>
    * @param        x              <i>x</i> coordinate of the first vertex where the arc is
    *                                    to be drawn (Upper Left Corner).
    * @param        y               <i>y</i> coordinate of the first vertex where the arc is
    *                                    arc to be drawn (Upper Left Corner).
    * @param        width         width of the arc .
    * @param        height        height of the arc.
    * @param        startAngle  angle where arc will begin.
    * @param        arcAngle    the angle where arc will finish relative to the start angle.
    */
   public native void drawArc(int x, int y, int width, int height, int startAngle, int arcAngle);

    /* ******************************************************************** */

    /**
     * Draw a filled polygon in the current brush color, taking points
     * from arrays of data.
     *
     * <p>Points must describe a convex polygon.</p>
     *
     * @param   xpoints     Array of X coordinates for each vertex in the list.
     * @param   ypoints     Array of Y coordinates for each vertex in the list.
     * @param   npoints     Number of points in the coordinate lists.
     */
    public native void polygon(int[] xpoints, int[] ypoints, int npoints);

    /**
     * Fill a rectangle in the current brush color.
     *
     * @param   x       X coordinate of the first vertex.
     * @param   y       Y coordinate of the first vertex.
     * @param   width   Width of the rectangle area. (can be negative)
     * @param   height  Height of the rectangle area. (can be negative)
     */
    public native void fillRect(int x, int y, int width, int height);

    /**
     * Fill a rectangle in the current brush color.
     *
     * @param   pt      Coordinates of the first vertex.
     * @param   size    Dimensions of the rectangle.
     */
    public
    void fillRect(Point pt, Dimension size)
    {
        fillRect(pt.x, pt.y, size.width, size.height);
    }

    /**
     * Fill a rectangle in the current brush color.
     *
     * @param   r       Describes the rectangle area to render.
     */
    public
    void fillRect(Rectangle r)
    {
        fillRect(r.x, r.y, r.width, r.height);
    }

    /**
     * Fill a rectangle with color 0 (zero), a "clear color".
     *
     * @param   x       X coordinate of the first vertex.
     * @param   y       Y coordinate of the first vertex.
     * @param   width   Width of the rectangle area. (can be negative)
     * @param   height  Height of the rectangle area. (can be negative)
     */
    public native void clearRect(int x, int y, int width, int height);

    /**
     * Fill a rectangle with color 0 (zero), a "clear color".
     *
     * @param   pt      Coordinates of the first vertex.
     * @param   size    Dimensions of the rectangle.
     */
    public
    void clearRect(Point pt, Dimension size)
    {
        clearRect(pt.x, pt.y, size.width, size.height);
    }

    /**
     * Fill a rectangle with color 0 (zero), a "clear color".
     *
     * @param   r       Describes the rectangle area to render.
     */
    public
    void clearRect(Rectangle r)
    {
        clearRect(r.x, r.y, r.width, r.height);
    }

   /**
    * Fills an arc, which will fit in the rectangle provided .
    *
    * <p>
    * The arc will start from <code>startAngle</code> and ends at
    * <code>arcAngle</code> . Angles should be specified in degrees.
    * Whaterer the current coler is set that will be used to draw an arc.
    * Positive value means an anti clockwise direction
    * while a negative value means clockwise direction.
    * <p>
    * Zero degrees means 3 o'clock position
    * <p>
    * The center of the arc will be calculated from the rectangle whose origin
    * is (<i>x</i>,<i>y</i>) and <code>width</code> and
    *  <code>height</code> specifies the size of the rectangle.
    * <p>
    * @param	   x         <i>x</i> coordinate of the first vertex where the arc is
    *                                 to be drawn (Upper Left Corner).
    * @param	   y         <i>y</i> coordinate of the first vertex where the arc is
    *                                 arc to be drawn (Upper Left Corner).
    * @param   width         width of the arc .
    * @param   height        height of the arc.
    * @param   startAngle  angle where arc will begin.
    * @param   arcAngle    the angle where arc will finish relative to the start angle.
    */
   public native void fillArc(int x, int y, int width, int height, int startAngle, int arcAngle);

    /* ******************************************************************** */

    /**
     * This bitflag is used for blit operations. It specifies that the source
     * coordinates should be treated as relative to the device bounds origin
     * (ignoring any translation or clip area on the canvas used to represent
     * the image.)
     */
    public static final int BLITMODE_SRC_NO_TRANSLATE   =   1;

    /**
     * This bitflag is used for blit operations. It's meaning is that the
     * <code>param1</code> parameter passed to the blit describes an RGBA color
     * value to use in place of transparent pixels. For true color, use
     * BLITMODE_TRANSPARENT_BLEND
     */
    public static final int BLITMODE_HAS_BACKGROUND     =   2;

    /**
     * This bitflag is used for blit operations. It's meaning is that the
     * blit performs a pure "copy" operation without doing any transparent
     * pixel handling. This is the fastest method of copying and is primarily
     * designed for copying an "offscreen" image to the visible screen for
     * double-buffered graphics.
     */
    public static final int BLITMODE_NO_TRANSPARENT     =   4;

    /**
     * This bitflag is used for blit operations. It's meaning is that the
     * blit should ignore any clip rectangle on the source and use device
     * bounds only.
     * @see #setClip
     */
    public static final int BLITMODE_SRC_NO_CLIP        =   8;

    /**
     * This bitflag is used for blit operations; It's meaning is that the
     * blit should be done in "mask-mode", where transparent pixels in the
     * source have no effect, and opaque source pixels are converted to the
     * color in the blitParam.
     */
    public static final int BLITMODE_MASK               =   16;

    /**
     * This bitflag is used for blit operations; It's meaning is that this
     * blit mode is to support Alpha Blending.
     * This mode is available only for true colour(argb 32).
     */
    public static final int BLITMODE_TRANSPARENT_BLEND	=   32;

	/**
	* This blitflag is used for blit operations; It means that the specified alpha value should
	* be used to adjust alpha value while copying from source to destination.
	* This mode takes an alpha value in the range of 0 to 255 as blitParam, where 0 means
	* full transparency and 255 means opaque. The specified alpha will not be applied for fully
	* transparent pixels in the source. This mode is available only for
	* true colour(argb 32) and ARGB4444.
	*/
    public static final int BLITMODE_ADJUST_ALPHA   = 128;
    
	/**
	 * This blitflag is used for blit operations. Provide copy support in
	 * multiples of source dimension. For example source 10*10 can be
	 * proportionally rescaled to dest 50*50.
	 * Odd multiples are not supported.
	 * Example source 5*5 to destination 15*10 will not work
	 */
	public static final int BLITMODE_COPY_MULTIPLES = 256;
    
    /**
     * Perform a blit operation from the given source canvas.
     *
     * <p>Scaling to fit from the source to destination rectangles is automatic.<p>
     * <p>The blit is performed such that the first vertex in the source rectangle
     * maps directly to the first vertex in the destination rectangle.</p>
     *
     * @param   sx1     X coordinate of the first vertex of the source rectangle.
     * @param   sy1     Y coordinate of the first vertex of the source rectangle.
     * @param   sx2     X coordinate of the second vertex of the source rectangle (diagonally opposite to the first).
     * @param   sy2     Y coordinate of the second vertex of the source rectangle (diagonally opposite to the first).
     * @param   dx1     X coordinate of the first vertex of the destination rectangle.
     * @param   dy1     Y coordinate of the first vertex of the destination rectangle.
     * @param   dx2     X coordinate of the second vertex of the destination rectangle (diagonally opposite to the first).
     * @param   dy2     Y coordinate of the second vertex of the destination rectangle (diagonally opposite to the first).
     * @param   param1  Extra blit parameter. It's meaning is dependant on the value of <code>blitMode</code>.
     * @param   blitMode    A bitmask of <code>BLITMODE_xxx</code> parameters which control the blit operation.
     *
     * @see #BLITMODE_SRC_NO_TRANSLATE
     * @see #BLITMODE_HAS_BACKGROUND
     * @see #BLITMODE_NO_TRANSPARENT
     * @see #BLITMODE_SRC_NO_CLIP
     * @see #BLITMODE_MASK
     * @see #BLITMODE_TRANSPARENT_BLEND
     * @see #BLITMODE_ADJUST_ALPHA
     */
     public native void blit(Canvas source, int sx1, int sy1, int sx2, int sy2, int dx1, int dy1, int dx2, int dy2, int param1, int blitMode);

    /**
     * Perform a blit operation from the given source canvas and returns non zero value for an animated imageTAG.
     *
     * <p>Scaling to fit from the source to destination rectangles is automatic.<p>
     * <p>The blit is performed such that the first vertex in the source rectangle
     * maps directly to the first vertex in the destination rectangle.</p>
     *
     * If the BlitEx operation fails, BlitException shall be thrown & for other types of
     * errors, Error shall be thrown.<BR>
     *
     * <p>Following are the BlitException for Animated GIF: <BR>
     * ERR_DAVINCI_NOMEM: &nbsp;&nbsp;                          If buffer allo1cated is NULL, because no memory is there. <BR>
     * ERR_DAVINCI_BADPARAM: &nbsp;&nbsp;                       If the parameter is not a valid one.<BR>
     * ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED: &nbsp;&nbsp;    Cannot support rotation.<BR>
     * ERR_DAVINCI_BLIT_SOURCE_SIZE_ERROR: &nbsp;&nbsp;         Occurs when the size of the source is not fit.<BR>
     * OK: &nbsp;&nbsp;                                         If blit results successful.<p>
     *
     *
     * @param   sx1     X coordinate of the first vertex of the source rectangle.
     * @param   sy1     Y coordinate of the first vertex of the source rectangle.
     * @param   sx2     X coordinate of the second vertex of the source rectangle (diagonally opposite to the first).
     * @param   sy2     Y coordinate of the second vertex of the source rectangle (diagonally opposite to the first).
     * @param   dx1     X coordinate of the first vertex of the destination rectangle.
     * @param   dy1     Y coordinate of the first vertex of the destination rectangle.
     * @param   dx2     X coordinate of the second vertex of the destination rectangle (diagonally opposite to the first).
     * @param   dy2     Y coordinate of the second vertex of the destination rectangle (diagonally opposite to the first).
     * @param   param1  Extra blit parameter. It's meaning is dependant on the value of <code>blitMode</code>.
     * @param   blitMode    A bitmask of <code>BLITMODE_xxx</code> parameters which control the blit operation.
     *
     * @see #BLITMODE_SRC_NO_TRANSLATE
     * @see #BLITMODE_HAS_BACKGROUND
     * @see #BLITMODE_NO_TRANSPARENT
     * @see #BLITMODE_SRC_NO_CLIP
     * @see #BLITMODE_MASK
     * @see #BLITMODE_TRANSPARENT_BLEND
     * @see #BLITMODE_ADJUST_ALPHA
     *
     *
     * @see com.nds.core.daVinci.Canvas#handleImageOperations(byte imageOperationID, int imageTAG)
     * @see com.nds.core.daVinci.Canvas#getImageStatus(int imageTAG)
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     * @return non-zero if successful.
     */
    public int blitEx(Canvas source,
                             int sx1,
                             int sy1,
                             int sx2,
                             int sy2,
                             int dx1,
                             int dy1,
                             int dx2,
                             int dy2,
                             int param1,
                             int blitMode)
     {
        int ret_status = 0;
        try
        {
            //System.out.println("^^^^^^^^ Before BLITEX call ^^^^^^^^");
            ret_status = natBlitEx(source, sx1, sy1, sx2, sy2, dx1, dy1, dx2, dy2, param1, blitMode);

        }
        catch(Error e) //Exception class is not caught here
        {
            //System.out.println("^^^^^^^^ Caught an BLITEX Exception ^^^^^^^^"+ e);

            int iErrorCode = 1;
            final byte ExceptionMsg[] = new byte[ERROR_MESSAGE_STRING_LENTH];

            iErrorCode = GettheError(ExceptionMsg);

            if (iErrorCode == 0) // it's an Image error | OK = 0
            {
            	final String ExceptionStr = new String(ExceptionMsg);
                //System.out.println(">>>>.. THREW AN BLIT EXCEPTION :) "+ExceptionStr);

            	final BlitException ie = new BlitException(ExceptionStr);
                throw ie;
            }
            else
            {
                 //System.out.println(">>>>.. THREW AN ErrorException ");
                 throw new Error();
            }
        }

        return ret_status;
     }

    private native int natBlitEx(Canvas source, int sx1, int sy1, int sx2, int sy2, int dx1, int dy1, int dx2, int dy2, int param1, int blitMode);

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /* ************************************************************************************************************* */

    /**
     * Perform an image handling operation after bliting an animated image.
     * The following operations may be performed on an animated image.
     *
     * <li>Show</li>
     * <li>Hide</li>
     * <li>Start</li>
     * <li>Stop</li>
     * <li>Animate-once</li>
     * <li>Destroy</li> <BR>
     *
     * <BR><B><U>Note: Once the Gif image is destroyed then the Dynamic Memory canvas containing the image data can not
     * be reused for blitting.</U></B><BR>
     *
     * <BR><BR><B><U>Note: This method throws ImageException if image tag or operation id is
     * invalid. Also, it throws same exception when invalid state change is requested. For example
     * ImageException shall be thrown if an application tries to start animation of an
     * image that is already animating. Applications must be written carefully and
     * exceptions should be caught whereever required.</U></B><BR><BR>
     *
     *
     * @param   imageOperationId     It performs various image operations specified in the interface AnimatedImageOperations.
     * @param   imageTAG             It is used to performs  various image operations for an image.
     *
     *
     * @see com.nds.core.daVinci.Canvas#blitEx(Canvas source, int sx1, int sy1, int sx2, int sy2, int dx1, int dy1, int dx2, int dy2, int param1, int blitMode)
     * @see com.nds.core.daVinci.Canvas#getImageStatus(int imageTAG)
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     *
     * @see com.nds.core.daVinci.AnimatedImageConstants#OPERATION_SHOW
     * @see com.nds.core.daVinci.AnimatedImageConstants#OPERATION_HIDE
     * @see com.nds.core.daVinci.AnimatedImageConstants#OPERATION_START
     * @see com.nds.core.daVinci.AnimatedImageConstants#OPERATION_STOP
     * @see com.nds.core.daVinci.AnimatedImageConstants#OPERATION_DESTROY
     * @see com.nds.core.daVinci.AnimatedImageConstants#OPERATION_ANIMATE_ONCE
     *
     */
    public void handleImageOperations(byte imageOperationID, int imageTAG) throws ImageException
    {
    	final int retVal = nativeHandleImageOperations(imageOperationID, imageTAG);
        if (retVal != 0)
        {
        	final ImageException ie = new ImageException(retVal);
            throw ie;
        }
    }

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    private native int nativeHandleImageOperations(byte imageOperationID, int imageTAG);

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
   /************************************************************************************************************** */

    /**
     * Invoke this method to get animated Image status after bliting an animated Image.
     *
     * It returns animated image status to the application. Image status values are defined in AnimatedImageConstants interface.
     *
     * @param   imageTAG        Image tag to identity the Animated GIF.
     *
     * @see com.nds.core.daVinci.Canvas#blitEx(Canvas source, int sx1, int sy1, int sx2, int sy2, int dx1, int dy1, int dx2, int dy2, int param1, int blitMode)
     * @see com.nds.core.daVinci.Canvas#handleImageOperations(byte imageOperationID, int imageTAG)
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     *
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_DECODE_ERROR
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_DESTROYED
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_HIDDEN
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_INITIALISED
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_SHOWN
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_STARTED
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_STOPPED
     *
     */
    public native int getImageStatus(int imageTAG);

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    /**************************************************************************************************************** */

    /**
     * Exchange the "VISIBLE_SCREEN" and "OFF_SCREEN" OSD planes.
     * <p>DYNAMIC memory canvases are unaffected.</p>
     * <p>This call swaps the physical video memory, it does not affect the actual canvas
     * objects themselves. i.e. drawing to an "OFF_SCREEN" canvas, then performing "flip",
     * will show the video memory that used to be the target of the original canvas, the
     * canvas object will now map to the "old" video memory.</p>
     * <p>This method is defined to supported "double buffered" full screen graphics.
     */
    public static native void screenFlip();

    /* ******************************************************************** */

    /**
     * Render a line of text. The current font and text render modes are
     * applied.
     *
     * @param   text        Text string to render.
     * @param   x           X coordinate of the top-left corner of the bounding area.
     * @param   y           Y coordinate of the top-left corner of the bounding area.
     */
    public native void drawText(String text, int x, int y);

    /* ******************************************************************** */
    private native void drawTextTruncated(String text, int x, int y, int fitWidth, String suffix);
    private native void natGetStringDimension(String text, Integer resultWidth, Integer resultHeight);

    /**
     * Render a line of text. If text overflows the fitWidth supplied then text will
     * be truncated accordingly and the suffix will be shown after the text, in which case,
     * both truncated text and the suffix will be fit with-in the fit-width
	 * This method is available only on higher versions of Core Type(Greater than or equal to CORE_40)
	 * @see com.nds.core.Environment.CORE_31
	 * @see com.nds.core.Environment.CORE_40
     *
     *
     * @param   text        Text string to render.
     * @param   x           X coordinate of the top-left corner of the bounding area.
     * @param   y           Y coordinate of the top-left corner of the bounding area.
     * @param   fitWidth    Pixel width of the bounding-area in which the text to be drawn. fitWidth will be corrected internally, so that the string do not cross the canvas bounds.
     * @param   suffix      If <code>text</code> is too big to fit in the given <code>fitWidth</code>,
     *                      <code>suffix</code> shall be placed at the end of the string, denoting missing characters.
     *                      Suffix will be placed on the right hand side for left-to-right languages. For right-to-left (RTL) languages, for example, Hebrew and Arabic languages, the suffix shall be placed at the left hand side.
     *                      If both <code>text</code> and <code>suffix</code> are too big to fit in fitWidth, neither text nor suffix will be displayed.
     *                      <code>suffix</code> can a have a maximum of 3 characters.
	 */
    public void drawText(String text, int x, int y, int fitWidth, String suffix)
    {
        if (text.length() > 0)
            drawTextTruncated(text, x, y,  fitWidth, suffix);
    }

    /**
     * Render a line of text with alignment. If text overflows the boundWidth supplied then text will
     * be truncated accordingly and the suffix will be shown after the text, in which case,
     * both truncated text and the suffix will be fit with-in the fit-width
     * This method is available only on higher versions of Core Type(Greater than or equal to CORE_40)
     * @see com.nds.core.Environment.CORE_31
     * @see com.nds.core.Environment.CORE_40
     *
     *
     * @param   text        Text string to render.
     * @param   boundX      X coordinate of the top-left corner of the bounding area.
     * @param   boundY      Y coordinate of the top-left corner of the bounding area.
     * @param   boundWidth  Pixel width of the bounding-area in which the text to be drawn. fitWidth will be corrected internally, so that the string do not cross the canvas bounds.
     * @param   boundHeight Pixel height of the bounding-area in which the text to be drawn.
     * @param   suffix      If <code>text</code> is too big to fit in the given <code>fitWidth</code>,
     *                      <code>suffix</code> shall be placed at the end of the string, denoting missing characters.
     *                      Suffix will be placed on the right hand side for left-to-right languages. For right-to-left (RTL) languages, for example, Hebrew and Arabic languages, the suffix shall be placed at the left hand side.
     *                      If both <code>text</code> and <code>suffix</code> are too big to fit in fitWidth, neither text nor suffix will be displayed.
     *                      <code>suffix</code> can a have a maximum of 3 characters.
     */
    public void drawText(String text, int boundX, int boundY, int boundWidth, int boundHeight, String suffix)
    {
        int resultWidth = 0;
        int resultHeight = 0;
        final int[] styleList = new int[4];

        natGetTextAttributes(styleList);

        if(styleList[2] != TextAttribute.LEFT_ALIGN.intValue())
        {
        	final Integer width = new Integer(0);
            final Integer height = new Integer(0);

            natGetStringDimension(text, width, height);
            resultWidth = width.intValue();
            resultHeight = height.intValue();
        }

        /*TODO: If complex script we need to call natGetStringDimension*/
        if((styleList[3] != TextAttribute.TOP_ALIGN.intValue())
                    && (styleList[2] == TextAttribute.LEFT_ALIGN.intValue()))
        {
        	final Font fntObj = getFont();

            resultHeight = fntObj.getAscent() + fntObj.getDescent();
        }

        if(styleList[3] == TextAttribute.BOTTOM_ALIGN.intValue())
        {
            boundY += (boundHeight - resultHeight) - 1;
        }
        else if(styleList[3] == TextAttribute.CENTER_ALIGN.intValue())
        {
            boundY += (boundHeight - resultHeight) / 2 - 1;
        }


        if(resultWidth < boundWidth)
        {
            if(styleList[2] == TextAttribute.RIGHT_ALIGN.intValue())
            {
                boundX += (boundWidth - resultWidth) - 1;
            }
            else if(styleList[2] == TextAttribute.CENTER_ALIGN.intValue())
            {
                boundX += (boundWidth - resultWidth) / 2 - 1;
            }
        }

        drawText(text, boundX, boundY, boundWidth, suffix);
    }

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Get the total number of pixels in horizontal(width) and vertical(height) direction to display the given string.
	 *
	 * @param text		string for which dimension has to be calculated. String length should not be more than 4KB
	 *  <BR> <B>Note:</B> Usage of the API shall be restricted only for platforms where the support is being agreed upon (current scenario - only for Panorama Font Engine).<BR>
	 * @return	Returns the dimension object with width and height in pixels
	 */
	public Dimension getStringDimension(String text)
	{
		Dimension stringDimension = null;

		if (text.length() > 0)
		{
			final Integer width = new Integer(0);
			final Integer height = new Integer(0);

			natGetStringDimension(text, width, height);
			stringDimension = new Dimension(width.intValue(), height.intValue());
		}

		return stringDimension;
	}

    /* ******************************************************************** */

    /**
     * Set the variance allowed for color elements when doing a test for color equivilence.
     *
     * The default color allowance rules for a new unique canvas, are set to match the
     * closest color matching rules and are probably sufficient for all apps.
     *
     * @param   red     Range allowed for difference in RED component to match positive.
     * @param   green   Range allowed for difference in GREEN component to match positive.
     * @param   blue    Range allowed for difference in BLUE component to match positive.
     * @param   alpha   Range allowed for difference in ALPHA component to match positive.
     */
    public native void setColorTestAllowance(int red, int green, int blue, int alpha);

    /**
     * Get the variance allowed for color elements when doing a test for color equivilence.
     *
     * @param   red     On complete, stores the range allowed for difference in RED component to match positive.
     * @param   green   On complete, stores the range allowed for difference in GREEN component to match positive.
     * @param   blue    On complete, stores the range allowed for difference in BLUE component to match positive.
     * @param   alpha   On complete, stores the range allowed for difference in ALPHA component to match positive.
     */
    public native void getColorTestAllowance(Integer red, Integer green, Integer blue, Integer alpha);
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    /**
     * Check to see if the given pixel coordinates fall within the current clip bounds of a canvas.
     *
     * @param   x       X Coordinate to test.
     * @param   y       Y Coordinate to test.
     * @return  <code>true</code> if the pixel coordinates are valid, otherwise <code>false</code>.
     */
    public native boolean isPixelVisible(int x, int y);

    /**
     * Get the actual RGBA value for a given pixel. If the coordinates are offscreen, 0 is
     * returned. The actual RGBA pixel value may not be identical to the requested color
     * for a draw operation. The color used depends on any available palette entry (closest match).
     *
     * Therefore, to compare pixel values, the APIDavinci_TestPixel() routine should be used
     * and the allowable variance in color components set using APIDavinci_SetColorTestAllowance().
     *
     * @param   x           Origin biased, X coordinate to test.
     * @param   y           Origin biased, Y coordinate to test.
     * @return  RGBA color value.
     */
    public native int getPixelRGBA(int x, int y);

    /**
     * Get the actual RGBA value for a given pixel. If the coordinates are offscreen, 0 is
     * returned. The actual RGBA pixel value may not be identical to the requested color
     * for a draw operation. The color used depends on any available palette entry (closest match).
     *
     * Therefore, to compare pixel values, the pixelMatches() routine should be used
     * and the allowable variance in color components set using setColorTestAllowance().
     *
     * @param   x           Origin biased, X coordinate to test.
     * @param   y           Origin biased, Y coordinate to test.
     * @return  Color object describing pixel.
     */
    public
    Color getPixel(int x, int y)
    {
        return new Color(getPixelRGBA(x,y), true);
    }

    /**
     * Using color matching allowances, check to see if a canvas pixel at given coordinates can
     * be assumed to be a match for the supplied RGBA color value.
     *
     * @return
     *        <code>true</code> if matches
     *        <code>false</code> if does not match
     */
    public native boolean pixelMatchesRGBA(int x, int y, int rgba);

    /**
     * Using color matching allowances, check to see if a canvas pixel at given coordinates can
     * be assumed to be a match for the supplied Color.
     *
     * @return
     *        <code>true</code> if matches
     *        <code>false</code> if does not match
     */
    public
    boolean pixelMatches(int x, int y, Color c)
    {
        return pixelMatchesRGBA(x, y, c.getRGB());
    }

    /* ******************************************************************** */
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Remap the colors used in a canvas.
     *
     * <p>This is the fastest, least memory intensive, version of the <code>remap()</code> methods.</p>
     *
     * @param colorMap  An array consisting of <n> pairs of colors, specified
     *                  as 32bit ARGB values. The first of the pair is a current
     *                  source color, the second item of a pair is the color to
     *                  change to.
     */
    public native void remap(int[] colorMap);

    /**
     * Remap the colors used in a canvas.
     *
     * <p>The method <code>remap(int[] colorMap)</code> should be considered, as it is the most efficient implementation.</p>
     *
     * @param sourceRGBA    Source color specified as a 32bit ARGB value.
     * @param destRGBA      Color to map source pixels to.
     */
    public
    void remap(int sourceRGBA, int destRGBA)
    {
        int t[] = new int[2];
        t[0] = sourceRGBA;
        t[1] = destRGBA;
        remap(t);
    }

    /**
     * Remap the colors used in a canvas.
     *
     * <p>The method <code>remap(int[] colorMap)</code> should be considered, as it is the most efficient implementation.</p>
     *
     * @param source        Source Color() to change.
     * @param dest          Color to map source pixels to.
     */
    public
    void remap(Color source, Color dest)
    {
        remap(source.getRGB(), dest.getRGB());
    }

    /**
     * Remap the colors used in a canvas.
     *
     * <p>The method <code>remap(int[] colorMap)</code> should be considered, as it is the most efficient implementation.</p>
     *
     * @param   sourceColors        Array of 32bit ARGB values, pixels to change.
     * @param   destinationColors   Array of 32bit ARGB values, pixels to change to.
     *                              Pixels of color sourceColors[0] are changed to destinationColors[0], and so on.
     */
    public
    void remap(int[] sourceColors, int[] destinationColors)
    {
    	final int num = sourceColors.length;
        int t[] = new int[ num*2 ];
        for (int i = 0; i < num; i ++)
        {
            t[ (i*2)+0 ] = sourceColors[i];
            if (i < destinationColors.length)
            {
                t[ (i*2)+1 ] = destinationColors[i];
            } else {
                t[ (i*2)+1 ] = sourceColors[i];
            }
        }
        remap(t);
    }

    /**
     * Remap the colors used in a canvas.
     *
     * <p>The method <code>remap(int[] colorMap)</code> should be considered, as it is the most efficient implementation.</p>
     *
     * @param colorMap  An array consisting of <n> pairs of colors, specified
     *                  as AWT Color objects. The first of the pair is a current
     *                  source color, the second item of a pair is the color to
     *                  change to.
     */
    public
    void remap(Color[] colorMap)
    {
    	final int n = colorMap.length;
        int t[] = new int[ n ];
        for (int i = 0; i < n; i ++)
        {
            t[i] = colorMap[i].getRGB();
        }
        remap(t);
    }

    /**
     * Remap the colors used in a canvas.
     *
     * <p>The method <code>remap(int[] colorMap)</code> should be considered, as it is the most efficient implementation.</p>
     *
     * @param   sourceColors        Array of AWT Color()'s, pixels to change.
     * @param   destinationColors   Array of AWT Color()'s, pixels to change to.
     *                              Pixels of color sourceColors[0] are changed to destinationColors[0], and so on.
     */
    public
    void remap(Color[] sourceColors, Color[] destinationColors)
    {
    	final int num = sourceColors.length;
        int t[] = new int[ num*2 ];
        for (int i = 0; i < num; i ++)
        {
            t[ (i*2)+0 ] = sourceColors[i].getRGB();
            if (i < destinationColors.length)
            {
                t[ (i*2)+1 ] = destinationColors[i].getRGB();
            } else {
                t[ (i*2)+1 ] = sourceColors[i].getRGB();
            }
        }
        remap(t);
    }

    /* ******************************************************************** */
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    private static native void setCustomPalette(int[] p);

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Set the visible screen palette.
     *
     * <p>255 colors are definable. The remaining color entry is used internally
     * and equates to fully transparent (IE RGBA = 0)
     * </p>
     * <p>
     * The palette entry is int encoded as argb consisting of the alpha component
     * in bits 24-31, the red component in bits 16-23, the green component in bits 8-15,
     * and the blue component in bits 0-7.
     * </p>
     * <p>
     * Since this is a static method, note that all canvasses will be affected by the
     * custom palette. Colours in existing canvasses are not remapped and this may mean
     * that colour indexes in existing canvasses point to completely different colours
     * in the custom palette. Not observing this restriction may result in blits between
     * old and new canvasses causing colour corruption.
     * </p>
     * @param   palette     Array of upto 255 color entries. Each entry is encoded
     *                      as a 32bit RGBA value.
     * </DD>
     * <p>The following example takes an NDS palette.8BP file and parses it to set the palette.</P>
     *
     * <code><pre>
     * // parse and set the custom 8bp palette file
     * public void setLoadedPalette(CoreFile cf)
     * {
     *      Color palette[] = new Color[255];
     *      int intpal[] = new int[255];
     *
     *      try
     *      {
     *          byte header[] = new byte[6];
     *          byte rgba[] = new byte[4];
     *          boolean bOK = false;
     *          int index;
     *
     *          FileInputStream fis = cf.getFileInputStream();
     *
     *          // Parse the 8bp file.
     *          // File format is header of 'NDS8BP', followed by 256 r,g,b,a values as bytes
     *
     *          if (fis.read(header)==6)
     *          {
     *              if ((header[0]=='N')
     *               && (header[1]=='D')
     *               && (header[2]=='S')
     *               && (header[3]=='8')
     *               && (header[4]=='B')
     *               && (header[5]=='P'))
     *              {
     *                  bOK = true;
     *              }
     *          }
     *
     *          //skip over first palette entry in 8bp file as it is always defaulted to fully transp by daVinci
     *          fis.skip(4);
     *
     *          if (bOK)
     *          {
     *              for (index = 0; index<255; index++)
     *              {
     *                  if (fis.read(rgba)==4)
     *                  {
     *                      // palette entry is int encoded as argb
     *                      // (consisting of the alpha component in bits 24-31, the red component in bits 16-23,
     *                      // the green component in bits 8-15, and the blue component in bits 0-7)
     *                      intpal[index] = (rgba[3] << 24) + (rgba[0] << 16) + (rgba[1] << 8) + rgba[2];
     *                  }
     *                  else
     *                  {
     *                      bOK = false;
     *                      break; // out of the for loop
     *                  }
     *              }
     *              if (bOK)
     *              {
     *                  System.out.println("Setting custom palette");
     *                  Canvas.customPalette(intpal);
     *
     *                  // reload the image
     *                  loadImage();
     *              }
     *              else
     *              {
     *                  System.out.println("Problem occured parsing 8bp palette file - giving up!");
     *                  return;
     *              }
     *          }
     *          else
     *          {
     *              System.out.println("Illegal 8bp palette file - giving up!");
     *              return;
     *          }
     *      }
     *      catch (IOException e)
     *      {
     *          e.printStackTrace();
     *      }
     *      catch (FileNotAcquiredException e)
     *      {
     *          e.printStackTrace();
     *      }
     *  }
     *</pre></code>
     */
    public static
    void customPalette(int[] palette)
    {
        int[] array = new int[255];     /* native code requires 255 entries */

        /* Default everything in the array */
        for (int i = 0; i < 255; i ++)
        {
            array[i] = 0;
        }

        /* Find out how many colors are supplied : clip to 255 */

        int range = palette.length;
        if (range > 255) range = 255;

        /* Copy supplied colors */

        for (int i = 0; i < range; i ++)
        {
            array[i] = palette[i];
        }

        /* Hit native code to change palette */
        setCustomPalette(array);
    }

    /**
     * Set the visible screen palette.
     *
     * <p>255 colors are definable. The remaining color entry is used internally
     * and equates to fully transparent (IE RGBA = 0)</p>
     * <p>
     * The palette entry is int encoded as argb consisting of the alpha component
     * in bits 24-31, the red component in bits 16-23, the green component in bits 8-15,
     * and the blue component in bits 0-7.
     * </p>
     * <p>
     * Since this is a static method, note that all canvasses will be affected by the
     * custom palette. Colours in existing canvasses are not remapped and this may mean
     * that colour indexes in existing canvasses point to completely different colours
     * in the custom palette. Not observing this restriction may result in blits between
     * old and new canvasses causing colour corruption.
     * </p>
     *
     * @param   palette     Array of upto 255 color entries. Each entry is encoded
     *                      as a java.awt.Color object.
     */
    public static
    void customPalette(Color[] palette)
    {
        int[] array = new int[255];     /* native code requires 255 entries */

        /* Default everything in the array */
        for (int i = 0; i < 255; i ++)
        {
            array[i] = 0;
        }

        /* Find out how many colors are supplied : clip to 255 */

        int range = palette.length;
        if (range > 255) range = 255;

        /* Copy supplied colors */

        for (int i = 0; i < range; i ++)
        {
            array[i] = palette[i].getRGB();
        }

        /* Hit native code to change palette */

        setCustomPalette(array);
    }

    /**
     * Restore the graphics palette to the original default. This default palette
     * provides reasonable color matching using a scaled web-safe style palette at
     * both 0% and 50% transparency.
     * <p>
     * Since this is a static method, note that all canvasses will be affected.
     * Colours in existing canvasses are not remapped and this may mean
     * that colour indexes in existing canvasses point to completely different colours
     * in the default palette. Not observing this restriction may result in blits between
     * old and new canvasses causing colour corruption.
     * </p>
     */
    public static
    void defaultPalette()
    {
        setCustomPalette(null); /* Passing NULL to native code means "put-the-palette-back" */
    }
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    /* Native interface for getting a reference to the current font. This is simply a
       pointer to a native font structure that has been represented as an integer. */
    private native Font getFontReference();

    /**
     * Get a reference of the current font that is being used in this device context.
     * @return  A <code>java.awt.Font</code> object
     */
    public Font getFont()
    {
        return getFontReference();
    }

    /* ******************************************************************** */

    /**
     * Destroys Canvas
     *
     */
    private native void natDispose();

    /**
     * <p>The method <code>dispose</code> disposes the canvas, so any internal memory
     * associated with the canvas will be freed immediately with out the intervension of garbage collector.
     * </p>
     * <p> Pre condition: None </p>
     * <p> Post condition: All the references to the canvas must be made null. This ensures that the disposed canvas is not re-used.</p>
     */
    public void dispose()
    {
            natDispose();
    }

    private native void natSetTextAttributes(int[] styleList);
    private native void natGetTextAttributes(int[] styleList);

    /**
     * Sets a new set of attributes to Canvas. All subsequent text render operations
     * will use the new text attributes in the canvas.
     * Any previously set attributes will be lost.
     * Parameters:attributes - The attributes to be added to the Canvas
     * @ See Also:Hashtable
     */
    public void setTextAttributes(Hashtable attributes)
    {
        int[] styleList = new int[6];  
        Integer valInt = (Integer)attributes.get(TextAttribute.UNDERLINE);
        if (valInt == null)
        {
            styleList[0] = TextAttribute.INVALID_ATTRIBUTE; /*Invalid Param*/
        }
	 else
        {
            styleList[0] = valInt.intValue(); /*Index zero contains UNDERLINE key value*/
        }
        final Boolean valBool = (Boolean)attributes.get(TextAttribute.STRIKETHROUGH);
        if (valBool == null)
        {
            styleList[1] = TextAttribute.INVALID_ATTRIBUTE; /*Invalid Param*/
        }
	 else
        {
            styleList[1] = valBool.booleanValue() ? 1 : 0; /*Index one contains STRIKETHROUGH key value*/
        }
        valInt = (Integer)attributes.get(TextAttribute.HALIGN);
        if (valInt == null)
        {
            styleList[2] = TextAttribute.INVALID_ATTRIBUTE; /*Invalid Param*/
        }
        else
        {
            styleList[2] = valInt.intValue(); /*Index two contains Horizontal Text alignment key value*/
        }
         valInt = (Integer)attributes.get(TextAttribute.VALIGN);
        if (valInt == null)
        {
            styleList[3] = TextAttribute.INVALID_ATTRIBUTE; /*Invalid Param*/
        }
        else
        {
            styleList[3] = valInt.intValue(); /*Index three contains Vertical Text alignment key value*/
        }
         valInt = (Integer)attributes.get(TextAttribute.UNDERLINE_POSITION);
        if (valInt == null)
        {
            styleList[4] = TextAttribute.INVALID_ATTRIBUTE; /*Invalid Param*/
        }
        else
        {
            styleList[4] = valInt.intValue(); /*Index four contains underline position key value*/
        }
         valInt = (Integer)attributes.get(TextAttribute.UNDERLINE_THICKNESS);
        if (valInt == null)
        {
            styleList[5] = TextAttribute.INVALID_ATTRIBUTE; /*Invalid Param*/
        }
        else
        {
			if (valInt.intValue() < 0)
			{
				throw new IllegalArgumentException("Underline Thickness can not be negetive");
 			}
			styleList[5] = valInt.intValue(); /*Index five contains underline thickness key value*/
        }
        natSetTextAttributes(styleList);
    }

    protected void finalize()
    {
	  natCanvasNativeFinalizer();
    }
}
