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
*  Task/Module Name    :  com.nds.core.iVideoGuard.iVGCaStatusListener interface
*  File Name           :  IVGCaStatusListener.java
*  Author              :  Will Gibson
*  Originated          :  Will Gibson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   gibsonw  $$Date:   Jul 01 2003 13:44:36  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * <p>Listener event interface for reporting the CA status of a particular
 * service component (video, audio, DSMCC).</p>
 *
 * <p>The iVerifier will send a CA status event for each encrypted component
 * on a given TV service when the STB tunes to that service.  Thereafter if
 * the CA status of any component changes the iVerifier will send a new CA
 * status event.  The CA status of a component can change if a smart card
 * problem occurs (e.g. card is removed) or if a programme event boundary is
 * encountered on the current service.</p>
 *
 * <p>The following application shows how the IVGCaStatusListener is used to
 * create a {@link com.nds.core.iVideoGuard.IVGCaStatus} object using the
 * request handle provided when a change in the CA status occurs.</p>
 *
 * <pre>
 *    import com.nds.core.CoreApp;
 *    import com.nds.core.iVideoGuard.*;
 *
 *    public class MyCaStatus extends CoreApp implements IVGCaStatusListener
 *    {
 *        public void start()
 *        {
 *            IVGCaStatus.installCaStatusEventHandler(this);
 *        }
 *
 *        public void stop()
 *        {
 *        }
 *
 *        public boolean iVGCaStatusChanged(int requestHandle)
 *        {
 *            boolean handled = true;
 *            IVGCaStatus myCaStatus = new IVGCaStatus(requestHandle);
 *
 *            System.out.println("Processing CA status event...");
 *
 *            //
 *            // Code to process CA status event goes here
 *            //
 *
 *            return handled;
 *        }
 *    }
 * </pre>
 *
 */
public interface IVGCaStatusListener
{
    /**
     * <p>Invoked when the iVerifier sends a CA status event for a change in
     * the CA status of an encrypted component on the current service.  This
     * must return <CODE>true</CODE> if the interactive application
     * successfully handles the CA status change or <CODE>false</CODE>
     * otherwise.  An unhandled status change will cause the interactive
     * application to be shutdown if it indicates that access to the current
     * service is not allowed i.e. a card problem; parental rating exceeded
     * or an access status other than
     * {@link com.nds.core.iVideoGuard.IVGCaStatus#ACCESS_STATUS_ALLOWED}.</p>
     *
     * @param   requestHandle   A request handle used to identify the new CA
     *                          status
     *
     * @return  <CODE>true</CODE> if the CA status change is handled
     */
    public boolean iVGCaStatusChanged(int requestHandle);
}
//[FEATURE_IVG_END]//