/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.helper
 *  File Name               :   MessageDetails.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.helper;

public class MessageDetails {
	private String message;
	private long id;

	MessageDetails(String message, long id) {
		this.message = message;
		this.id = id;
	}

	public String getMessage() {
		return message;
	}

	public long getId() {
		return id;
	}

}
