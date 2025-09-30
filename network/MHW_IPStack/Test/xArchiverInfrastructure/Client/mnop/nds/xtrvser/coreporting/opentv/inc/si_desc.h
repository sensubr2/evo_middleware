/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted 
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :  
*  File Name           :  si_desc.h
*  Author              :  Sara Novogrodsky
*  Originated          :  01/06/00  09:52:51
*
*  Description         : SI tables parsing 
*					   : 
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 10 $$Author: Bbabai $$Date: 12/28/03 12:23p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc/SI_desc.h $
*$Author: Bbabai $
*$Date: 12/28/03 12:23p $
*$Modtime: 12/28/03 11:12a $ 
*$Revision: 10 $
*$Workfile: SI_desc.h $								
*$History: SI_desc.h $
 * 
 * *****************  Version 10  *****************
 * User: Bbabai       Date: 12/28/03   Time: 12:23p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * Core Porting for Phase 3.1
 * 
 * *****************  Version 9  *****************
 * User: Sarmon       Date: 9/15/03    Time: 4:54p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase4/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * 
 * *****************  Version 4  *****************
 * User: Rnimrod      Date: 6/03/02    Time: 1:43p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * Review Buffer changes
 * 
 * *****************  Version 1  *****************
 * User: Ninbari      Date: 11/20/01   Time: 2:50p
 * Created in $/NEW/Modules/PSC/CP_SkyPlus/Inc
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 3/19/01    Time: 3:51p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/TunerRecorder/INC
 * added headers to trec private header files
 * 
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 3/08/01    Time: 11:04a
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/TunerRecorder/SRC
 * added header files
 * removed o_last_message_pipe
********************************************************************/

#ifndef SI_DESC_H
#define SI_DESC_H


/* Extracts the FECM info from the FECM context descriptor of the event.
	in: event - the event handle (from EIT).
    out: info - FECM info of the event. */

o_si_cond getFecmEventInfo(
	o_handle					event,
    TREC_FECM_CONTEXT_INFO      *info
);

/* Extracts the extended info from the short event descriptor of the event.
	in: event - the event handle (from EIT).
	out: extended_info - extended info of the event. */

o_si_cond getExtendedEventInfo(
	o_handle					event,
	o_handle					svl_handle,
	int							service_index,
	XUSHORT						event_id,
	XUSHORT						channel_key,
	XTIME						start_time,
	TREC_EXTENDED_INFO			*info
#ifndef WIN32
	,TIME_SHIFTED_DESC			*time_shifted_desc
#endif
	);

/* Extracts the linked event info from the linked event descriptor of the event.
	in: event - the event handle (from EIT).
	out: einfo - info about  the linked event. */

o_si_cond getLinkedEventInfo(
	o_handle			event, 
	TREC_LINKED_INFO	*einfo,
	o_handle			svl_handle,
	int					service_index
);

o_si_cond getTimeShiftedInfo(
	o_handle			event,
	TIME_SHIFTED_DESC	*time_shifted_desc
);

#endif
