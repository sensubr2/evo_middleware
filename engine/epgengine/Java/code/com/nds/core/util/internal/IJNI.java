//[FEATURE_IXTV_START]//
/* ******************************************************************************
 *           Copyright (c) 2014      : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi								*
 *  File Name           :  IJNI.java                  							*
 *  Author              :  Sunil H 
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with IJNI 	   		    	*		
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Oct 1 2007 $ 				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.util.internal;

/**
 * Contains Constants such as return codes of native functions which must match
 * those defined in jni.h
 */
public interface IJNI {

	/**
	 * Return code of native functions. native function returned true.
	 */
	public static final int TRUE = 1;

	/**
	 * Return code of native functions. native function returned false.
	 */
	public static final int FALSE = 0;

	/**
	 * Return code of native functions. native function returned with successful
	 * operation.
	 */
	public static final int OK = 0;

	/**
	 * Return code of native functions. native function returned with an error.
	 */
	public static final int ERROR = -1;

	/**
	 * Return code of native functions. native function returned with an Invalid parameter.
	 */
	public static final int PARAM_ERROR = -2;
}
//[FEATURE_IXTV_END]//