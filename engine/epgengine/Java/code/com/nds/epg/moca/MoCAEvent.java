/*****************************************************************************
 *  
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.epg.moca
 *  File Name           :  MoCAEvent.java
 *  Author              :  Jai Patel
 *  Originated          :  01/07/2018
 *
 ******************************************************************************/
package com.nds.epg.moca;

/**
 * <p>
 * <code>MoCAEvent</code> Interface to define the
 * constants for MoCA Device events received.
 * </p>
 */
public interface MoCAEvent {

	public static final int EVENT_NODE_JOINED = 0x00001;

	public static final int EVENT_NODE_DROPPED = 0x00002;

	public static final int EVENT_NETWORK_RESET = 0x00080;

	public static final int EVENT_RESET_FAILED = 0x00100;

	public static final int EVENT_L2ME_SUCCESS = 0x00200;

	public static final int EVENT_L2ME_FAILED = 0x00400;

	public static final int EVENT_ADMISSION_FAILED_PWD = 0x00800;

	public static final int EVENT_POWER_STATE_UP = 0x08000;

	public static final int EVENT_POWER_STATE_DOWN = 0x10000;

	public static final int EVENT_POWER_STATE_WAKEUP = 0x20000;

	public static final int EVENT_POWER_STATE_FAIL = 0x40000;

	public static final int EVENT_APP_NW_RESET_FAILED = 0x01000000;

	public static final int EVENT_APP_SET_PARAMS_FAILED = 0x02000000;

	public static final int EVENT_APP_ACTIVATE_FAILED = 0x04000000;

}
