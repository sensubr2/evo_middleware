/* ***************************************************************************
 *  Copyright (c) 2002-2003  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.appmgr
 *  File Name           :  ApplicationEngine.java
 *  Author              :  briju mohan
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.appmgr;

/**
 * The <code>ApplicationEngine</code> class is used to represent an application
 * engine supported
 */
public class ApplicationEngine {
	private int appEngineType;

	/* ApplicationEngine constructor */
	ApplicationEngine() {
		/* Default Constructor */
	}

	/**
	 * This method returns the type of application engine represented by this
	 * object
	 * 
	 * @return The method returns values of {@link ApplicationEngineType}
	 */
	public int getType() {
		return appEngineType;
	}
}