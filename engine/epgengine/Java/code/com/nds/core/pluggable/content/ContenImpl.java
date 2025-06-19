/* ***************************************************************************
 *  Copyright (c) 2017  : CISCO systems.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Core EPG Engine
 *  Task/Module Name    :  com.nds.core.pluggable.device.content
 *  File Name           :  ContenImpl.java
 *  Author              :  Sunil SH
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

/**
 * <p>
 * <code>ContenImpl</code> is an implementation of Content interface.
 * </p>
 */
public class ContenImpl implements Content {

	private String name;

	private int type;

	public String getPath() {
        return natGetPath();
	}

	public String getName() {
		return name;
	}

	public int getType() {
		return type;
	}


    /* Native Methods */
	private static native String natGetPath();
}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//
