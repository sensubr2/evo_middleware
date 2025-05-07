/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : Other Network DB queries
*  File Name         : ondb_query.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the declarations related to ONDB queries
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/


STATUS IntializeONDBQueries(DBENGINE_API_DbContext *ondb_context);

void FinalizeONDBQueries(void);

STATUS ONDB_AddDeliveryDesc(TRANSPORT_REF *ts_ref,DELIVERY_DESC *delivery_desc);

STATUS ONDB_GetDeliveryDesc(TRANSPORT_REF *ts_ref,DELIVERY_DESC *delivery_desc);

STATUS ONDB_GetDeliveryDescTag(TRANSPORT_REF *ts_ref,UBYTE *delivery_desc_tag);

