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
 *  Project Name        :  NDS Core EPG Engine                                             	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi								*
 *  File Name           :  iResolutionType.java                				*
 *  Author              :                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface provides the event resolution type	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
/**
 * Interface provides the event resolution types.Values are map to the xtvTypes.h
 */
public interface IResolutionType {

	public static final int TYPE_NONE  = 0x00;
	/**
	 * This field will indicate  the event resolution type Standard Definition.
	 */
 	public static final int TYPE_SD 	= 0x01;
	/**
	 * This field will indicate  the event resolution type High Definition.
	 */
 	public static final int  TYPE_HD	= 0x02;
}

//[FEATURE_IXTV_END]//
