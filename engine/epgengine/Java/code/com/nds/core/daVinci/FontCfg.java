/* ***************************************************************************
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Component Name      :  davinci/EPGE
*  Task/Module Name    :  Multi-font handling. com.nds.core.daVinci.FontCfg object implementation
*  File Name                 :  FontCfg.java
*  Author                      :  Avinash Monappa
*  Originated                :  24 Feb 2014
*  Description               :  Contains class used in the multifont implementation. 
*
******************************************************************************/
package com.nds.core.daVinci;

/**
 * The FontCfg class defines the font configuration which would be set into MultiFont, 
 * This cfg defines which font to fetch with runtime properties. 
 *
 */

public
class FontCfg
{
    private String faceName = null;
    private Range[] unicodeRange = null;
    private int[] scriptSupported = null;

    /**
      *Constructor: Takes the name of the font as input. 
      */
    public
    FontCfg(String faceName)
    {
        this.faceName = faceName;
    }

    /**
      *Constructor: Used to create a copy from the given FontCfg object.
      * @see com.nds.core.daVinci.MultiFont#MultiFont(FontData[] fontDataObjs, int pointsize)
      */
    protected
    FontCfg(FontCfg fontCfg)
    {
        this.faceName = new String(fontCfg.faceName);
        if(fontCfg.scriptSupported != null)
            setScript(fontCfg.scriptSupported);
        if(fontCfg.unicodeRange != null)
            setUnicodeRange(fontCfg.unicodeRange);
    }

    /**
     * <p>setScript(): Used to set the list of scripts to the Font.
     * Note: This API has dependency on Font Engine, hence it may not be supported on all platforms. Please check project configuration for the support.
     * </p>
     * @param   scriptID       list of script's which would use this Font on text rendering.
     * @see com.nds.core.daVinci.FontScript
     * @see com.nds.core.daVinci.MultiFont#MultiFont(FontData[] fontDataObjs, int pointsize)
     */
    public
    void setScript(int[] scriptID)    
    {
        this.scriptSupported = new int[scriptID.length];
        for(int i=0; i<scriptID.length; i++)
        {   
            this.scriptSupported[i] = scriptID[i];
        }
    }

    /**
        * setUnicodeRange(): Used to set the unicode range value which the font will render
        * <p>Note: This API has dependency on Font Engine, hence it may not be supported on all platforms. Please check project configuration for the support.
        * </p>
        *<p>Note: 
        *1. The start value should be less than the end value.
        *2. They should not less than zero.
        *3. They should not be overlapping with the other unicode ranges in the multifont object. 
        *   Even the end points should not be common. They should be completely mutually exclusive.
        *Else exception will be thrown during creation of MultiFont.
        *</p>
        * @param   range    list of ranges which this font will render
        * @see com.nds.core.daVinci.Range
        * @see com.nds.core.daVinci.MultiFont#MultiFont(FontData[] fontDataObjs, int pointsize)
        */
    public
    void setUnicodeRange(Range[] range)    
    {
        this.unicodeRange = new Range[range.length];
        for(int i=0;i<range.length;i++)
        {
            this.unicodeRange[i] = new Range(range[i]);
        }
    }
}



