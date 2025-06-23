/* ***************************************************************************
*  Copyright (c) 2014  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************

*  Task/Module Name    :  davinci/EPGE
*  File Name           :  FontScript.java
*  Author              :  Avinash Monappa
*  Originated          :  Avinash Monappa
*  Description          :  Contains script IDs which is used to map to the fonts.

******************************************************************************/

package com.nds.core.daVinci;


public 
interface FontScript
{
	/* ******************************************************************** */

	/**
	 * Scripts ID to bind the specified languages with Font. 
 	 * {@link com.nds.core.daVinci.Font#mapScripts(int scriptID[])}
	 *
	 */ 

	public static final int SCRIPT_ARABIC 	=  0;
	public static final int SCRIPT_BENGALI 	= 3;
	public static final int SCRIPT_DEFAULT 	= 14;
	public static final int SCRIPT_DEVANAGARI = 15;
	public static final int SCRIPT_GUJARATI 	=  20;
	public static final int SCRIPT_GURMUKHI 	=  21;
	public static final int SCRIPT_KANNADA 	=  27;
	public static final int SCRIPT_LATIN	 	=  31;
	public static final int SCRIPT_MALAYALAM =  33;
	public static final int SCRIPT_ORIYA	 	=  38;
	public static final int SCRIPT_TAMIL	 	=  50;
	public static final int SCRIPT_TELUGU  	=  51;
	public static final int SCRIPT_THAI	 	=  53;

}

