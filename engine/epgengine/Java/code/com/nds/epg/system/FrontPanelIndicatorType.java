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
*  Task/Module Name    :  com.nds.epg.setup
*  File Name           :  FrontPanelIndicatorType.java
*  Author              :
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
 * <p>FrontPanelIndicatorType interface</p>
 *
 * This class describes the interface for various Front Pannel Led Indicators
 * This interface can be used by setFrontPanelIndicator() method in LedDisplayControl
 * The 21 constants each represent a STB front panel LED
 */

public interface FrontPanelIndicatorType
{
		public static final byte INDICATOR_MAIL         = 0x00;
		public static final byte INDICATOR_USER_1       = 0x01;
		public static final byte INDICATOR_USER_2       = 0x02;
		public static final byte INDICATOR_USER_3       = 0x03;
		public static final byte INDICATOR_USER_4       = 0x04;
		public static final byte INDICATOR_USER_5       = 0x05;
		public static final byte INDICATOR_USER_6       = 0x06;
		public static final byte INDICATOR_USER_7       = 0x07;
		public static final byte INDICATOR_USER_8       = 0x08;
		public static final byte INDICATOR_USER_9       = 0x09;
		public static final byte INDICATOR_USER_10      = 0x0a;
		public static final byte INDICATOR_USER_11      = 0x0b;
		public static final byte INDICATOR_USER_12      = 0x0c;
		public static final byte INDICATOR_COMMAND      = 0x0d;
		public static final byte INDICATOR_STANDBY      = 0x0e;
		public static final byte INDICATOR_ALARM        = 0x0f;
		public static final byte INDICATOR_RECORD       = 0x10;
		public static final byte INDICATOR_PLAY         = 0x11;
		public static final byte INDICATOR_ONLINE       = 0x12;
		public static final byte INDICATOR_FASTFORWARD  = 0x13;
		public static final byte INDICATOR_REWIND       = 0x14;
}

