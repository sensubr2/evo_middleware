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
*  Task/Module Name    :  com.nds.core.ComponentStatusListener interface
*  File Name           :  ComponentStatusListener.java
*  Author              :  Will Gibson
*  Originated          :  Will Gibson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   gibsonw  $$Date:   Aug 07 2003 14:19:30  $
*
******************************************************************************/

package com.nds.core;

/**
 * <p>Listener interface for handling changes in the running status of
 * components on the current service.  This interface must be installed using
 * {@link com.nds.core.ServiceEnquiry#installComponentStatusHandler}.</p>
 */
public interface ComponentStatusListener
{
    /**
     * <p>Invoked when the running status of a component on the current
     * service changes.</p>
     *
     * @param   componentType   Type of component effected by running status
     *                          change (video, audio, DSMCC, data, subtitles or
     *                          teletext).  The following values are supported:
     *                          {@link com.nds.core.ServiceEnquiry#CT_VIDEO},
     *                          {@link com.nds.core.ServiceEnquiry#CT_AUDIO},
     *                          {@link com.nds.core.ServiceEnquiry#CT_DSMCC}
     *                          {@link com.nds.core.ServiceEnquiry#CT_DATA},
     *                          {@link com.nds.core.ServiceEnquiry#CT_SUBTITLES},
     *                          {@link com.nds.core.ServiceEnquiry#CT_TELETEXT}
     * @param   componentStatus New component running status.  The following 
     *                          values are supported:
     *                          {@link com.nds.core.ServiceEnquiry#RS_OK},
     *                          {@link com.nds.core.ServiceEnquiry#RS_WAITING},
     *                          {@link com.nds.core.ServiceEnquiry#RS_ERROR},
     *                          {@link com.nds.core.ServiceEnquiry#RS_TIMEOUT}
     * <P>For Fusion: {@link com.nds.core.ServiceEnquiry#CT_DSMCC}, {@link com.nds.core.ServiceEnquiry#CT_SUBTITLES}
     * and {@link com.nds.core.ServiceEnquiry#CT_TELETEXT} are not supported.
     */
    public void componentStatusChanged(int componentType, int componentStatus);
}
