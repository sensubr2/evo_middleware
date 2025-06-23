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
 *  File Name           :  ApplicationType.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.12  $$Author:   gibsonw  $$Date:   Sep 09 2003 15:16:36  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

/**
 * <code>ApplicationType</code> constants are the possible types of an
 * application. The application can be in any of these types.
 */
public interface ApplicationType {
    /** Types of application */

    /** Event/program based application from trigger module */
    public static final int EVENT_BOUND = 1;

    /** Application bound to service */
    public static final int SERVICE_BOUND = 2;

    /** Application not bounded to service */
    public static final int SERVICE_UNBOUND = 3;
}