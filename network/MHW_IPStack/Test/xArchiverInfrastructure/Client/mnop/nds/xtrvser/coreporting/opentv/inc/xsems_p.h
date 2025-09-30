
#ifndef	XSEMS_P_H
#define XSEMS_P_H


/*********************************************************************/
/* Function: XSEMS_SEMSNotify			                             */
/*                                                                   */
/* Description: Noitfy when sems message arrives.					 */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XMSG			    IN   The message with the notification info. */
/*********************************************************************/
PKGFUNC XSTATUS XSEMS_SEMSNotify (XMSG sems_msg);


/*********************************************************************/
/* Function: XSEMS_GetLocatorFromMsg                                 */
/*                                                                   */
/* Description: Get the XLOCATOR_EVENT for the given XMSG.           */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XMSG			    IN   The message with the event info.		 */
/*   XLOCATOR_EVENT*    OUT  The locator of the event.               */
/*********************************************************************/
PKGFUNC XSTATUS XSEMS_GetLocatorFromMsg(     /* MULTI CLIENT */
										   XMSG				*msg		 _in_,
                                           XLOCATOR_EVENT   *event_ref   _out_
                                           );
/*********************************************************************/
/* Function: XSEMS_SetLocatorToMsg                                   */
/*                                                                   */
/* Description: Place the XLOCATOR_EVENT in the given XMSG.           */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT*    IN   The locator of the event.               */
/*   XMSG*			    OUT  The message with the event info.		 */
/*********************************************************************/
PKGFUNC XSTATUS XSEMS_SetLocatorToMsg(       /* MULTI CLIENT */
                                           XLOCATOR_EVENT   *event_ref   _in_,
										   XMSG				*msg	_out_
                                           );
#endif
