/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  FrontPanelIndicatorType.java
 *  Author              :  Kalyanasundaram G
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
package com.nds.epg.system;

/**
 * <p>
 * FrontPanelIndicatorType interface
 * </p>
 * 
 * This class describes the list of enumeration constant value of all available
 * front panel display control.
 */

public interface FrontPanelControlType {
	public static final int LED_DISPLAY_CONTROL = 0x00;
	public static final int VFD_DISPLAY_CONTROL = 0x01;
}

