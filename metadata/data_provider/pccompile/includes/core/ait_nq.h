/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : SI Enquiry
*  File Name           : ait_nq.h
*  Author              : Tuttu Sunny
*  Originated          : 19 Apr 11
*
*  Description         : Header file for the internal AIT SI Enquiry functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   0.01  $$Author:   tuttus  $$Date:   Apr 19 2011 11:48:12  $
*
******************************************************************************/
#ifndef AITSIENQ_H_INCLUDED
#define AITSIENQ_H_INCLUDED

/* Structure for extracting and storing AIT header information */
typedef struct
{
    USHORT  end_of_section;
    USHORT  application_type;
    UBYTE   ait_version;
    USHORT  end_of_common_desc;
    USHORT  end_of_application_loop;
}AIT_HEADER;

/* Core Internal functions */
/*******************************************************************************
 *
 *  Function Name : EnableAit
 *  Description   : This function will send an event to the Dbmanager to Enable
 *                  the AIT service. This event triggers the DBMAN to set the
 *                  service id and the xconnection number in the AIT table.
 *
 *  Parameters    : service_id [IN] ,XCONNECTION [IN]
 *  Changes       : None
 *  Returns       : status
 *
 ******************************************************************************/
STATUS EnableAit(USHORT service_id, XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : DisableAit
 *  Description   : This function will send an event to the Dbmanager to Disable
 *                  the AIT service. This event triggers the DBMAN to call the
 *                  XconnectionDestroyed call to the AIT table. This will drop all
 *                  the collected ait sub_table sections.
 *
 *  Parameters    : XCONNECTION [IN]
 *  Changes       : None
 *  Returns       : status
 *
 ******************************************************************************/
STATUS DisableAit(XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : AitEnableApplicationType
 *  Description   : This will post an event to the DBM task to enable the
 *                  sub_table with the requested application_type.
 *
 *  Parameters    : application_type [IN], xconnection[IN]
 *  Changes       : table_ait
 *  Returns       : status
 *
 ******************************************************************************/
STATUS AitEnableApplicationType(AIT_APPLICATION_TYPE application_type,
                                                    XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : AitDisableApplicationType
 *  Description   : This will post an event to the DBM task to enable the
 *                  sub_table with the requested application_type.
 *
 *  Parameters    : application_type [IN], xconnection[IN]
 *  Changes       : table_ait
 *  Returns       : status
 *
 ******************************************************************************/
STATUS AitDisableApplicationType(AIT_APPLICATION_TYPE application_type,
                                                XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : AitGetNumberofAppTypes
 *  Description   : Gets the number of application types listed in the PMT,
 *                  Application Signalling Descriptor.
 *
 *  Parameters    : no_of_app_types[OUT], xconnection [IN]
 *  Changes       : none
 *  Returns       : status
 *
 ******************************************************************************/
STATUS AitGetNumberofAppTypes(USHORT *no_of_app_types, XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : AitGetAppTypeList
 *  Description   : Gets the list of application types described in the PMT,
 *                  Application Signalling Descriptor, along with their version number.
 *
 *  Parameters    : no_of_app_types [IN,OUT] , ait_info[OUT], xconnection[IN]
 *  Changes       : none
 *  Returns       : status
 *
 ******************************************************************************/
STATUS AitGetAppTypeList(USHORT *no_of_app_types,
                                    PMT_AIT_INFO *ait_info,
                                    XCONNECTION xconnection);

/****************************************************************************
 *
 *  Function Name : ExtractAitInfo
 *  Description   : This functin will parse the PMT and extracts the information
 *                  in the Application Signalling Descriptor.
 *
 *  Input Params  : service_id
 *                  appln_type
 *                  xconnection
 *
 *  Output Params : ait_info
 *
 *  INOUT Params  : num_of_app_types
 *
 *  Changes       :
 *  Returns       : OK,
 *                  ERROR
 *
 ******************************************************************************/
STATUS ExtractAitInfo(USHORT                service_id,
                        XCONNECTION         xconnection,
                        PMT_AIT_INFO        *ait_info,
                        USHORT              *num_of_app_types,
                        AIT_APPLICATION_TYPE appln_type);


/*! @} */
#endif


