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
 *  File Name           :  ApplicationEngineType.java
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
 * <code>ApplicationEngineType</code>  constants are  the various application engines
 * that could be supported.
 */
public interface ApplicationEngineType {

	/**
	* represents the legacy html engine supported for html applications.
	*
	*/
	public static final int LEGACY_HTML_ENGINE = 0;

	/**
	* represents the advanced html engine supported for html applications.
	*
	*/
	public static final int ADVANCED_HTML_ENGINE = 1;

	/**
	* represents the vm engine supported for java applications.
	*
	*/
	public static final int VM_ENGINE = 2;
}


