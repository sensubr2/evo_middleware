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
*  Task/Module Name    :  com.nds.core.FileListener object implementation
*  File Name           :  FileListener.java
*  Author              :  James Wilson
*  Originated          :  James Wilson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   gibsonw  $$Date:   Oct 16 2003 15:27:24  $
*
******************************************************************************/

package com.nds.core;


/**
 * An object that implements this interface is used by an application to receive
 * asynchronous events relating to a {@link com.nds.core.CoreFile} object.
 */

public interface FileListener extends java.util.EventListener {

    /**
     * The file has been acquired.
     */
    final public static int FILE_ACQUIRED = 1;

    /**
     * The file has not been acquired.
     */
    final public static int FILE_NOT_ACQUIRED = 2;

    /**
     * The file has been updated. The {@link com.nds.core.CoreFile} object
     * must be re-opened using {@link com.nds.core.CoreFile#open} to access the
     * updated contents of this file.
     */
    final public static int FILE_UPDATED = 4;

    /**
     * Invoked when the status of a {@link com.nds.core.CoreFile} object has
     * changed.
     *
     * @param   file    The CoreFile object that the status change relates to
     * @param   flags   A bit field that indicates the change of status that
     *                  occurred. The values supported will depend on the values
     *                  specified for the listenerFlags argument when constructing
     *                  the {@link com.nds.core.CoreFile} object. This may be one
     *                  of the following values:
     *                  {@link FileListener#FILE_ACQUIRED},
     *                  {@link FileListener#FILE_NOT_ACQUIRED},
     *                  {@link FileListener#FILE_UPDATED}
     */
    public void fileStateChanged(CoreFile file, int flags);
}