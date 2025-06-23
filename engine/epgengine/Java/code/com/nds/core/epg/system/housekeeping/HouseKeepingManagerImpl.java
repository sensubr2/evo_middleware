
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************/

//[FEATURE_HOUSEKEEPING_START]//

package com.nds.core.epg.system.housekeeping;

import java.util.Vector;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.housekeeping.HouseKeepingActivity;
import com.nds.epg.system.housekeeping.HouseKeepingActivityListener;
import com.nds.epg.system.housekeeping.HouseKeepingActivityType;
import com.nds.epg.system.housekeeping.HouseKeepingManager;
import com.nds.epg.system.housekeeping.HouseKeepingStateListener;

public class HouseKeepingManagerImpl extends HouseKeepingManager{

    private HouseKeepingStateHandler stateHandler = null;
    private HouseKeepingActivityHandler activityHandler = null;

    class HouseKeepingStateHandler
    {
        private Vector listenerlist = null;

        public void stateNotification(final int state)
        {
            for(int count = 0; count < listenerlist.size(); count++)
            {
                ((HouseKeepingStateListener)listenerlist.elementAt(count)).notifyHouseKeepingState(state);
            }
        }

        public HouseKeepingStateHandler()
        {
            listenerlist = new Vector(0,1);
        }

        public void addListener(final HouseKeepingStateListener listener)
        {
            if(listenerlist.size() == 0){
                natSetHouseKeepingStatusCallback(stateHandler);
            }

            if(!listenerlist.contains(listener)){
                listenerlist.addElement(listener);
            }
        }

        public void removeListener(final HouseKeepingStateListener listener)
        {
            if(listenerlist.size() >0){
                if(listenerlist.contains(listener)){
                    listenerlist.removeElement(listener);
                }
            }
            if(listenerlist.size() == 0){
                natSetHouseKeepingStatusCallback(null);
                stateHandler = null;             
            }   
        }
    }

    /** 
    * This is the Registration interface for getting HouseKeeping states.Through this API Application <p>
    * can register the listener to get a notificaiton on HouseKeepingState.<p>
    * @param HouseKeepingStateListener
    *               ---HouseKeeping state listener object  
    */
    public void registerHouseKeepingStateListener(final HouseKeepingStateListener stateListener)
    {
        if(stateListener != null){
            if( stateHandler == null ){
                stateHandler = new HouseKeepingStateHandler();
            }
            stateHandler.addListener(stateListener);
        }   
    }
    
    /** 
    * This is the DeRegistration interface for HouseKeepingStateListener.<p>Through this API Application can 
    * Deregister the Housekeeping state listener.<p>
    * @param HouseKeepingStateListener
    *               ---HouseKeeping state listener object  
    */
    public void deregisterHouseKeepingStateListener(final HouseKeepingStateListener stateListener)
    {
        if( (stateHandler != null) && (stateListener != null) ){
            stateHandler.removeListener(stateListener);
        }           
    }
    
    class HouseKeepingActivityHandler
    {
        private Vector listenerlist = null;

        public void activityNotification(final int activityId, final int status)
        {
            for(int count = 0; count<listenerlist.size();count++)
            {
                ((HouseKeepingActivityListener)listenerlist.elementAt(count)).notifyActivityStatus(activityId, status);
            }
        }

        public HouseKeepingActivityHandler()
        {
            listenerlist = new Vector(0,1);
        }
        public void addListener(final HouseKeepingActivityListener listener)
        {
            if(listenerlist.size() == 0){
                natSetHouseKeepingActivityCallback(activityHandler);                                
            }

            if(!listenerlist.contains(listener)){
                listenerlist.addElement(listener);
            }
        }

        public void removeListener(final HouseKeepingActivityListener listener)
        {
            if(listenerlist.size() >0){
                if(listenerlist.contains(listener)){
                    listenerlist.removeElement(listener);
                }
            }
            if(listenerlist.size() == 0){
                natSetHouseKeepingActivityCallback(null);
                activityHandler = null;             
            }   
        }
    }

	/** 
	* This is the Registration interface for UpDateTaskListener.Through this API Application <p>
	* can register the Housekeeping activity listener to get a notificaiton.<p>
	* @param updateTaskListener
	* 				---Update Task listener object	
	*/
	public void registerHouseKeepingActivityListener(final HouseKeepingActivityListener activityListener)
	{
		if(activityListener != null){
			if( activityHandler == null ){
				activityHandler = new HouseKeepingActivityHandler();
			}
			activityHandler.addListener(activityListener);
		}	
	}
	
	/** 
	* This is the DeRegistration interface for UpDateTaskListener.<p>Through this API Application can 
	* Deregister the Housekeeping activity listener.<p>
	* @param updateTaskListener
	*				---Update task listener object	
	*/
	public void deregisterHouseKeepingActivityListener(final HouseKeepingActivityListener activityListener)
	{
		if( (activityHandler != null) && (activityListener != null) ){
			activityHandler.removeListener(activityListener);
		}			
	}

    public HouseKeepingActivity getActivity(final int activityId) throws InvalidParameterException{
        if(activityId < HouseKeepingActivityType.SERVICE_SCAN_AND_STORE || 
            activityId > HouseKeepingActivityType.APPLICATION_STORAGE){
            throw new InvalidParameterException(0);
        }
        return new HouseKeepingActivityImpl(activityId);
    }

    public void cancelAllActivities(){
      natCancelAllActivities();  
    }

    private static native void natCancelAllActivities();

    private static native void natSetHouseKeepingStatusCallback(HouseKeepingStateHandler stateHandler);
    private static native void natSetHouseKeepingActivityCallback(HouseKeepingActivityHandler activityHandler);
}

//[FEATURE_HOUSEKEEPING_END]//
