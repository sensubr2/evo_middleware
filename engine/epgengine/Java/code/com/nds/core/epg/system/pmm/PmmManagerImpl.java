
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************/

package com.nds.core.epg.system.pmm;

import java.util.Vector;
import com.nds.epg.system.pmm.PmmManager;
import com.nds.epg.system.pmm.PmmListener;

public class PmmManagerImpl extends PmmManager{

    private PmmHandler pmmHandler = null;


    class PmmHandler
    {
        private Vector listenerlist = null;

        public void pmmNotification()
        {
            byte app_ret;
            for(int count = 0; count < listenerlist.size(); count++)
            {
                app_ret = ((PmmListener)listenerlist.elementAt(count)).notifyPMMReady();
                natSetPmmListenerReturnValue(app_ret);
            }
        }

        public PmmHandler()
        {
            listenerlist = new Vector(0,1);
        }
        public void addListener(final PmmListener listener)
        {
            if (listenerlist.size() == 0){
                natSetPmmListenerCallback(pmmHandler);
            }

            if (!listenerlist.contains(listener)){
                listenerlist.addElement(listener);
            }
        }

        public void removeListener(final PmmListener listener)
        {
            if (listenerlist.size() > 0){
                if(listenerlist.contains(listener)){
                    listenerlist.removeElement(listener);
                }
            }
            if (listenerlist.size() == 0){
                natSetPmmListenerCallback(null);
                pmmHandler = null;
            }
        }
    }

    /** 
    * This is the Registration interface for PmmListener.Through this API Application <p>
    * can register the Pmm listener to let middleware know status of Application.<p>
    * @param pmmListener
    *               ---Pmm listener object	
    */
    public void registerPmmListener(final PmmListener pmmListener)
    {
        if(pmmListener != null){
            if(pmmHandler == null ){
                pmmHandler = new PmmHandler();
            }
            pmmHandler.addListener(pmmListener);
        }
    }

    /** 
    * This is the DeRegistration interface for Pmm Listener.<p> Through this API Application can 
    * Deregister the Pmm listener.<p>
    * @param pmmListener
    *               ---Pmm listener object
    */
    public void deregisterPmmListener(final PmmListener pmmListener)
    {
        if((pmmHandler != null) && (pmmListener != null) ){
            pmmHandler.removeListener(pmmListener);
        }
    }

    private static native void natSetPmmListenerCallback(PmmHandler pmmHandler);
    
    private static native int natSetPmmListenerReturnValue(byte state);
}



