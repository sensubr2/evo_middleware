/* ******************************************************************************
 *           Copyright (c) 2019       :  Synamedia                              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  VideoFormatType.java                                 *
 *  Author              :  Loganathan Ramdass                                   *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with various xtv system	        *
 ********************************************************************************/

package com.nds.epg.xtvsi;

/**
 * Interface provides the event video format types. Values are map to the xtvTypes.h
 */
public interface VideoFormatType {

	/**
	 * This field will indicate  the event video format type NONE
	 */
	public static final int TYPE_NONE = 0x00;

	/**
	 * This field will indicate  the event video format type SD
	 */
	public static final int TYPE_SD = 0x01;

	/**
	 * This field will indicate  the event video format type HD
	 */
	public static final int  TYPE_HD = 0x02;

	/**
	 * This field will indicate  the event video format type 3D HD
	 */
	public static final int  TYPE_3D_HD_FC = 0x03;

	/**
	 * This field will indicate  the event video format type UHD_4K
	 */
	public static final int  TYPE_UHD_4K = 0x04;

	/**
	 * This field will indicate  the event video format type UHD_HDR10
	 */
	public static final int  TYPE_UHD_HDR10 = 0x05;

	/**
	 * This field will indicate  the event video format type UHD_HDR10_PLUS
	 */
	public static final int  TYPE_UHD_HDR10_PLUS = 0x06;

	/**
	 * This field will indicate  the event video format type UHD_HLG
	 */
	public static final int  TYPE_UHD_HLG = 0x07;
}
