/*===========================================================================*/
/** @mainpage rasp_lrt.h 
*
*/
/*===========================================================================*/


#ifndef _H_RASPLDI_LRT
#define _H_RASPLDI_LRT

#include "raspldi.h"	/* Use standard XTV types. */

/********************************************************************************************************************/
/** @brief Notifies on RASP events in a loop
 *
 *	  @param[in]   connectionHandle			The handle for the recording's XCONNECTION
 *
 *	  @param[in]   totalEventsNum			The numbers of the events that therasp send in one time
 *
 *    @param[in]   raspEvent				The Rasp descriptor  
 *
 *	  @param[in]   pktInterval			    The number of packets to add for  event
 *
 *	  @param[in]   miliToAdd				The number mileseconds to add for the time
 *
 *	  @param[in]   numEvents		        The number of  events we want to send to mdi in loop
 *
 *	  @param[in]  lastPkt		            The last packet number before the loop
 *
 *	  @param[in]  lastTime		            The time before the loop
 *
 *	  @param[out]  pUpadtedLastPkt		    The last packet number (after the loop)
 *
 *	  @param[out]  pUpdatedLastTime		    The last time (after the loop)
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *
 ************************************************************************************/
XSTATUS RaspLrtEventNotifyFunction(XCONNECTION		connectionHandle,
									XUSHORT			totalEventsNum,
									RASP_EVENT		raspEvent,
									XULONG			pktInterval,
                                    XULONG			miliToAdd,
                                    XULONG			numEvents,
                                    XULONG			lastPkt,
                                    XULONG			lastTime,
                                    XULONG		   *pUpadtedLastPkt,
									XULONG		   *pUpdatedLastTime);

/********************************************************************************************************************/
/** @brief Updates the last packet and time (no events are sent)
 *
 *	  @param[in]   connectionHandle			The handle for the recording's XCONNECTION
 *
 *	  @param[in]   pktInterval			    The number of packets to add for  event
 *
 *	  @param[in]   miliToAdd				The number mileseconds to add for the time
 *
 *	  @param[in]   numEvents		        The number of events
 *
 *	  @param[in]  lastPkt		            The last packet number before the loop
 *
 *	  @param[in]  lastTime		            The time before the loop
 *
 *	  @param[out]  pUpadtedLastPkt		    The last packet number (after the loop)
 *
 *	  @param[out]  pUpdatedLastTime		    The last time (after the loop)
 *
 *    @return X_OK , Other if the request cannot be carried
 *
 *
 ************************************************************************************/
XSTATUS RaspLrtChangePktNumAndTime(XCONNECTION		connectionHandle,
									XULONG			pktInterval,
                                    XULONG			miliToAdd,
                                    XULONG			numEvents,
                                    XULONG			lastPkt,
                                    XULONG			lastTime,
                                    XULONG		   *pUpadtedLastPkt,
									XULONG		   *pUpdatedLastTime);

/** @} 
    * End of group belonging
    */

#endif /* _H_RASPLDI_LRT */
