/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  ServiceFilterConstants.java
 *  Author              :  Ramarao
 *  Originated          :
 *
 ******************************************************************************/
 
package com.nds.epg.globalsearch;

public interface ServiceFilterConstants {

	/**
	 * Service Type mask unknown.
	 */
	public static final int SVC_TYPE_UNKNOWN_MASK = 0x00000000;

	/**
	 * Service type mask for digital tv service.
	 */
	public static final int SVC_TYPE_DIGITAL_TV_MASK = 0x00000001;

	/**
	 * Service type mask for digital radio service.
	 */
	public static final int SVC_TYPE_DIGITAL_RADIO_MASK = 0x00000002;

	/**
	 * Service type mask for tele text.
	 */
	public static final int SVC_TYPE_TELE_TEXT_MASK = 0x00000004;

	/**
	 * Service type mask for nvod reference service.
	 */
	public static final int SVC_TYPE_NVOD_REF_MASK = 0x00000008;

	/**
	 * Service type mask for nvod time shifted service.
	 */
	public static final int SVC_TYPE_NVOD_SHIFTED_MASK = 0x00000010;

	/**
	 * Service type mask for mosaic service.
	 */
	public static final int SVC_TYPE_MOSAIC_MASK = 0x00000020;

	/**
	 * Service type mask for PAL coded service.
	 */
	public static final int SVC_TYPE_PAL_CODED_MASK = 0x00000040;

	/**
	 * Service type mask for SECAM coded service.
	 */
	public static final int SVC_TYPE_SECAM_CODED_MASK = 0x00000080;

	/**
	 * Service type mask for D_D2_MAC service.
	 */
	public static final int SVC_TYPE_D_D2_MAC_MASK = 0x00000100;

	/**
	 * Service type mask for FM radio service.
	 */
	public static final int SVC_TYPE_FM_RADIO_MASK = 0x00000200;

	/**
	 * Service tyoe mask for NTSC coded service.
	 */
	public static final int SVC_TYPE_NTSC_CODED_MASK = 0x00000400;

	/**
	 * Service type mask for data broadcast service.
	 */
	public static final int SVC_TYPE_DATA_BROADCAST_MASK = 0x00000800;

	/**
	 * Service type mask for interactive URL service.
	 */
	public static final int SVC_TYPE_URL_MASK = 0x00001000;

	/**
	 * Service type mask for pure interactive service.
	 */
	public static final int SVC_TYPE_PURE_INTERACTIVE_MASK = 0x00002000;

	/*
	 * Service type mask for Recordable interactive.
	 */
	public static final int SVC_TYPE_RECORDABLE_INTERACTIVE_MASK = 0x00004000;

	/*
	 * Service type mask for SD digital TV.
	 */
	public static final int SVC_TYPE_AVC_SD_DIGITAL_TV_MASK = 0x00008000;

	/*
	 * Service type mask for AVC SD NVOD Shift.
	 */
	public static final int SVC_TYPE_AVC_SD_NVOD_SHIFT_MASK = 0x00010000;

	/*
	 * Service type mask for AVC SD NVOD REF.
	 */
	public static final int SVC_TYPE_AVC_SD_NVOD_REF_MASK = 0x00020000;

	/*
	 * Service type mask for AVC HD Digital TV.
	 */
	public static final int SVC_TYPE_AVC_HD_DIGITAL_TV_MASK = 0x00040000;

	/*
	 * Service type mask for AVC HD NVOD Shift.
	 */
	public static final int SVC_TYPE_AVC_HD_NVOD_SHIFT_MASK = 0x00080000;

	/*
	 * Service type mask for AVC HD NVOD Ref.
	 */
	public static final int SVC_TYPE_AVC_HD_NVOD_REF_MASK = 0x00100000;

	/*
	 * Service type mask for Multi feed services.
	 */
	public static final int SVC_TYPE_MULTIFEED_MASK = 0x00200000;

	/*
	 * Service type mask for MPEG2 HD Digital TV.
	 */
	public static final int SVC_TYPE_MPEG2_HD_DIGITAL_TV_MASk = 0x01000000;

	/**
	 * Service type mask for 3D AVC HD Frame Compatible Digital TV.
	 */
	public static final int SVC_TYPE_3D_AVC_HD_FRAME_COMPATIBLE_DIGITAL_TV_MASK = 0x02000000;

	/**
	 * Service type mask for 3D AVC HD Frame Compatible NVOD Time-Shifted.
	 */
	public static final int SVC_TYPE_3D_AVC_HD_FRAME_COMPATIBLE_NVOD_TIME_SHIFT_MASK = 0x04000000;

	/**
	 * Service type mask for 3D AVC HD Frame Compatible NVOD Reference.
	 */
	public static final int SVC_TYPE_3D_AVC_HD_FRAME_COMPATIBLE_NVOD_REFERENCE_MASK  = 0x08000000;

	/**
	 * Service type mask for user defined service types 0xFA
	 * {@link DVBService#SVC_TYPE_PRIVATE_02}.
	 */
	public static final int SVC_TYPE_PRIVATE_02_MASK  = 0x10000000;

	/*
	 * Service type mask for mask all the service.
	 */
	public static final int SVC_TYPE_ALL_MASK = 0xffffffff; 
}
