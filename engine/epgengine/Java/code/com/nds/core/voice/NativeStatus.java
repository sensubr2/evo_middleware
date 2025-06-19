/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.voice
 *  File Name           :  AppInfoImpl.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

public interface NativeStatus {
	/**
	 * Return code of native functions. native function returned with an ok.
	 */
	public static final int OK = 0;

	/**
	 * Return code of native functions. native function returned with an error.
	 */
	public static final int ERROR = -1;
}
