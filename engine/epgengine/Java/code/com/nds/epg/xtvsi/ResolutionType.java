/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  ResolutionType.java                				*
 *  Author              :  SHIV KEDIA                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * Interface provides the event resolution types.Values are map to the xtvTypes.h
 *
 * @deprecated please use new class {@link #VideoFormatType.java}
 */
public interface ResolutionType {

    public static final int TYPE_NONE = 0x00;
    /**
     * This field will indicate  the event resolution type SD
     */
    public static final int TYPE_SD = 0x01;
    /**
     * This field will indicate  the event resolution type HD
     */
    public static final int  TYPE_HD = 0x02;
    /**
     * This field will indicate  the event resolution type 3D HD
     */
    public static final int  TYPE_3D_HD_FC = 0x03;
    /**
     * This field will indicate  the event resolution type UHD_4K
     */
    public static final int  TYPE_UHD_4K = 0x04;
    /**
     * This field will indicate  the event resolution type UHD_HDR
     */
    public static final int  TYPE_UHD_HDR = 0x05;
}
