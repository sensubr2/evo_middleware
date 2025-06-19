/* ****************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  STBStartUpCause
 *  Author              :  
 *  Originated          :
 *  Description         : 
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/


package com.nds.epg.system;

public interface STBStartUpCause{
	
	/**
	* STB startup due to power on
	*/	
	public static final byte STARTUP_CAUSE_POWER_ON = 0x0;
	
	/**
	* STB startup due to user pressed IR key
	*/	
	public static final byte STARTUP_CAUSE_IR_KEY = 0x01;
	
	/**
	* STB startup due to user pressed Front panel key
	*/	
	public static final byte STARTUP_CAUSE_FP_KEY = 0x02;
	
	/**
	* STB startup due to wakeup alarm
	*/	
	public static final byte STARTUP_CAUSE_ALARM = 0x03;	

}

