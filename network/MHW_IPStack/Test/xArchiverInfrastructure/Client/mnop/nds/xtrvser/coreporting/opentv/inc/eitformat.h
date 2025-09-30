#ifndef INC_EITFORMAT_H
#define INC_EITFORMAT_H
#include "xt_t048.h"
#include "Xtrec.h"

void	XWL_XtriggerFormat_Init(
                                   XCONN_EVENT_INFO*       pvp_xtrigger_info
								   );

void	XWL_XtriggerFormat_SetLinked(
                                        XCONN_EVENT_INFO*      pvp_xtrigger_info,
										TREC_LINKED_INFO*	pvp_linked_info
										);

void	XWL_XtriggerFormat_SetExtended(
                                          XCONN_EVENT_INFO*        pvp_xtrigger_info,
                                          TREC_FECM_CONTEXT_INFO*   pvp_fecm_info,
										  TREC_EXTENDED_INFO*	pvp_extended_info,
										  XUSHORT				event_id,
										  XUSHORT				channel_key,
										  XTIME					start_time
										  );

void	XWL_XtriggerFormat_Malloc(
                                XCONN_EVENT_INFO*      pvp_xtrigger_info
								);

void    XPANEL_XtriggerFormat_HandleLinked(
										XCONN_EVENT_INFO*	pvp_event_info,
										TREC_LINKED_INFO*	pvp_linked_info,
					 					XBOOL				get_info
								);
#endif

