/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.lang.Persistent
*  File Name           :  Persistent.java
*  Author              :  James Wilson
*  Originated          :  James Wilson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   CoulS  $$Date:   Jun 19 2002 08:53:10  $
*
******************************************************************************/

package com.nds.lang;

/**
 * The <code>Persistent</code> API is a virtual machine extension used internally.
 * It provides the ability to flag object instances such that they will never be
 * Garbage Collected - even if there are no active references.
 */

public abstract 
class Persistent 
{
	/**
	 * Mark an object as <i>persistent</i>. An object so marked will never be
	 * destroyed by the VM - even if no other object references it.
	 *
	 * @param	object		Object instance to flag.
	 */
    public static native void setPersistent(java.lang.Object object);

	/**
	 * Mark an object as no longer persistent. If it was previously tagged via
	 * a call to <code>setPersistent</code>, this will reverse the effect - otherwise
	 * this call has no effect.
	 *
	 * @param	object		Persistent object to mark for GC.
	 */
    public static native void clearPersistent(java.lang.Object object);
}

