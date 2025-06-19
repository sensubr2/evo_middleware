/* ***************************************************************************
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Component Name            :  davinci/EPGE
*  Task/Module Name    :  Multi-font handling. com.nds.core.daVinci.MultiFont object implementation
*  File Name                 :  MultiFont.java
*  Author                      :  Avinash Monappa
*  Originated                :  24 Feb 2014
*  Description               :  Contains class used in the multifont implementation. 
*
******************************************************************************/

package com.nds.core.daVinci;

import java.awt.Dimension;

/*

Multifont class used to create the multifont object which is then set to the canvas using the setfont() method.

*/

public
class MultiFont
{
    private int nativeObjectReference = 0;
    private int pointSize = 0;
    private int ascent = 0;
    private int descent = 0;
    private FontCfg[] fontCfgObjArray = null;

    private native void natCreateMultiFont( FontCfg[] fontCfgObjs, int pointsize );
    private native void natMultiFontNativeFinalizer();
    private native void natGetStringDimension(String text, Integer resultWidth, Integer resultHeight);
    private native int natGetAscent();
    private native int natGetDescent();

    /**
      *
      *<p>Constructor: Takes two parameters:
      * Note: This API has dependency on Font Engine, hence it may not be supported on all platforms. Please check project configuration for the support.
      * </p>
      * @param   fontCfgObjs	   Array of FontCfg which contains the info about all the fonts.
      * @param   pointsize	   pointsize to be used for rendering.
      * @see com.nds.core.daVinci.FontCfg
      * <p>Note: Exception will be raised if :
      * 1. Input parameters are null or Pointsize is less than zero
      * 2. FontCfg contains Font other than Panorama font 
      * 3. Invalid Range is passed </p>
      */
    public
    MultiFont(FontCfg[] fontCfgObjs, int pointsize)
    {
        fontCfgObjArray = new FontCfg[fontCfgObjs.length];
        for(int i=0;i<fontCfgObjs.length;i++)
        {
            fontCfgObjArray[i] = new FontCfg(fontCfgObjs[i]);
        }
        
        natCreateMultiFont(fontCfgObjArray, pointsize);
    }

    /**
      *<p>getSize(): Gets the pointsize used for creating multifont object.
      * </p>
      *
      *  @return      pointsize.
      */
    public
    int getSize()
    {
        return this.pointSize;
    }
    
    /**
       *<p>getAscent(): Gets the max ascent of all the fonts included in the Multifont object.
      * </p>
      *
      *@return		pixel ascent.
      */
    public int getAscent()
    {
        return natGetAscent();
    }

    /**
       *<p>getDescent(): Gets the max descent of all the fonts included in the Multifont object.
      * </p>
      *
      *@return		pixel descent.
      */
    public int getDescent()
    {
        return natGetDescent();
    }

    /**
      *<p>getStringDimension(): Gets the String Dimension of the input string in the multifont context.
      *</p>
      *<p>Note: This API has dependency on Font Engine, hence it may not be supported on all platforms. Please check project configuration for the support.
      * Else Exception will be thrown
      * </p>
      * @param   text	   String whose dimensions are needed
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
    
    protected void finalize()
    {
        natMultiFontNativeFinalizer();
    }


    
}




