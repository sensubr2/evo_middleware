/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SPACE TV
*  Task/Module Name    :  API COMMON INTERFACE
*  File Name           :  apicaci.h
*  Author              :  Didier Convenant
*  Originated          :  21/06/2004
*
*  Description         :  Interface to be used for common interface management
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Dec 13 2006 18:35:12  $
*
******************************************************************************/

#ifndef APICACI_INCLUDED
#define APICACI_INCLUDED
/*! \file      apicaci.h
 *  \brief      File containing API Prototypes and typedefs used in Commont Interface management.
 *
 */

/**************
 *  Defines        *
 **************/

/*! \ingroup apicaci_defines
 * @{
 */

#define CAM_API_MMI_ROW_MAX_LENGTH    128 /*!< Maximum length of Man Machine 
                                                Interface(MMI) row of  Conditional Access Module(CAM) */
/*! @} */
    
/**************************************/
/* typedefs - enumerations                          */
/**************************************/
/*! \ingroup apicaci_enums
 * @{
 */

/*! \brief  Tells if it is the application or the Conditional Access Module(CAM) 
                which releases the control of the STB tuner */
typedef enum cam_tuner_control
{
    CAM_ASK_TO_TUNE,
    CAM_RELEASE_TUNER
} CAM_TUNER_CONTROL;

/*! \brief   Enums describing various states of CAM like CAM Inserted,extracted or initialised */
typedef enum cam_status
{
    CAM_INSERTION,
    CAM_EXTRACTION,
    CAM_INITIALISING
} CAM_STATUS;

/*! \brief  Enums describing various states of Conditional Access Module(CAM) like enabled or disabled */
typedef enum cam_enabling
{
    CAM_ENABLE,
    CAM_DISABLE
} CAM_ENABLING;

/*! \brief   Type of Man Machine Interface(MMI) (enquiry, list or menu)  */
typedef enum ci_api_mmi_type
{    
    CI_API_MMI_ENQUIRY = 1,     /*!< APDU(Application Protocol Data Units)s enquiry */
    CI_API_MMI_LIST,            /*!< APDU(Application Protocol Data Units)s list */
    CI_API_MMI_MENU,            /*!< APDU(Application Protocol Data Units)s menu */
    CI_API_MMI_REMOVE
} CI_API_MMI_TYPE;
/*! @} */

/***************************************************/
/* typedefs - structs / unions etc                                         */
/***************************************************/
/*! \ingroup apicaci_structs
 * @{
 */

/*! \brief   Structure giving parameters for Man Machine Interface(MMI) text  */
typedef struct ci_api_mmi_text
{ 
    USHORT              len;                                
    UBYTE               text[CAM_API_MMI_ROW_MAX_LENGTH];    
} CI_API_MMI_TEXT;

/*! \brief   Information about Man Machine Interface(MMI) enquiry  */
typedef struct ci_api_mmi_enq
{
    CI_API_MMI_TEXT     prompt;      /*!< data(text) to be displayed  */
    USHORT              blind;       /*!< blind user input if == 1    */
    USHORT              len_answ;    /*!< user input max size        */
} CI_API_MMI_ENQ;

/*! \brief   Used in the case of an answer i.e. filled by the user */
typedef struct ci_api_mmi_answer
{ 
    CI_API_MMI_TEXT     response;    /*!< user response        */ 
    USHORT              answ;        /*!< 0: cancel, 1: answer    */ 
} CI_API_MMI_ANSWER;

/*! \brief   In case of menu/list answer it tells the rows selected by the user answer */
typedef union ci_api_mmi_response
{
    CI_API_MMI_ANSWER       answ_enq;    /*!< APDU(Application Protocol Data Units) answer for enquiry */
    USHORT                  choice;      /*!< APDU(Application Protocol Data Units) choice for response */
} CI_API_MMI_RESPONSE;

/* EVENT PAYLOADS */
/*! \brief   Payload used to notify application with the
                 Conditional Access Module(CAM) tuning information */
typedef struct pl_ca_cam_asked_to_tune
{
    CAM_TUNER_CONTROL           cam_tuner_control;
    USHORT                      network_id;
    USHORT                      original_network_id;
    USHORT                      transport_stream_id;
    USHORT                      service_id;
} PL_CA_CAM_ASKED_TO_TUNE;

/*! \brief   Payload used to notify application with 
                    Conditional Access Module(CAM) insertion and extraction */
typedef struct pl_ca_cam_move
{
    CAM_STATUS          type;
    CAM_ENABLING        enabling;
    USHORT              ci_slot;
    USHORT              enter_menu_string_length;
    USHORT              ca_system_id;
    UBYTE               *enter_menu_string;
} PL_CA_CAM_STATUS;

/*! \brief   Payload to notify application requesting CAM message to be displayed */                 
typedef struct pl_ca_cam_msg_display
{
    CI_API_MMI_TYPE     msg_type;
    USHORT              mmi_tag;
    USHORT              nb_choice;
    UBYTE               mmi_id;
} PL_CA_CAM_MSG_DISPLAY;
/*! @} */

/******************************/
/* public function prototypes          */
/*****************************/
/*! \ingroup apicaci_functions
 * @{
 */

/*******************************************************************************
 *
 *  Function Name : APICaCiMenuSelected
 *
 ******************************************************************************/
/*!
 *  \brief              Function used to tell the core if user selected one of the
 *                        two CI(common interface) entries.
 *
 *  \param[in]      ci_slot              The CI entry selected by the user
 *     
 *  \return           STATUS
 *                       TRUE on success 
 *                       FALSE otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiMenuSelected(UBYTE ci_slot);

/*******************************************************************************
 *
 *  Function Name : APICaCiUserResponse
 ******************************************************************************/
/*!
 *  \brief               Used to inform the core with the answer/response entered
 *                         by the user.
 *
 *  \param[in]        mmi_id           MMi session identifier.
 *  \param[in]        type               Type of mmi (enquiry, list or menu)
 *  \param[in]       *response        Response entered by the user
 *  
 *  \return             STATUS           TRUE on success FALSE otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiUserResponse( UBYTE                   mmi_id,
                            CI_API_MMI_TYPE         type,
                            CI_API_MMI_RESPONSE     *response);

/*******************************************************************************
 *
 *  Function Name : APICaCIGetTunerControl
 ******************************************************************************/
/*!
 *  \brief              Used to inform the core that the application requests to have
 *                        the control of the tuner.
 *
 *  \param[]         None.
 *  
 *  \return           STATUS
 *                       TRUE on success 
 *                       FALSE otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiGetTunerControl(void);

/*******************************************************************************
 *
 *  Function Name : APICaCiRemoveCamMmi
 ******************************************************************************/
/*!
 *  \brief              Used to inform the core that the application requests the
 *                        current CAM MMI to be removed.
 *
 *  \param[in]      mmi_id               MMi session identifier.
 *  
 *  \return           STATUS
 *                       OK on success 
 *                       NOT_OK otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiRemoveCamMmi(UBYTE mmi_id);

/*******************************************************************************
 *
 *  Function Name : APICaCiGetMenuMmiContent
 ******************************************************************************/
/*!
 *  \brief               Used to get the payload of an MMI LIST or MENU screen
 *                         after the core notifies with EV_CA_CAM_MSG_DISPLAY.
 *
 *  \param[in]       mmi_tag          Tag passed by core in the EV_CA_CAM_MSG_DISPLAY
 *                                               event payload.
 *  \param[in]       row                 Row application request the payload of.
 *  \param[out]     *text_item       Text row to be fill by the core.
 *  
 *  \return             STATUS
 *                         OK on success
 *                         NOT_OK otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiGetMenuMmiContent(UBYTE               mmi_tag,
                                UBYTE               row,
                                CI_API_MMI_TEXT     *text_item);

/*******************************************************************************
 *
 *  Function Name : APICaCiGetEnqMmiContent
 ******************************************************************************/
/*!
 *  \brief              Used to get the payload of an enquiry MMI screen after
 *                        the core notifies with EV_CA_CAM_MSG_DISPLAY.
 *
 *  \param[in]      mmi_tag          Tag passed by core in the EV_CA_CAM_MSG_DISPLAY
 *                                          event payload.
 *  \param[out]    *enq                   Enquiry description to be filled by the core.
 *  
 *  \return           STATUS
 *                       OK on success
 *                       NOT_OK otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiGetEnqMmiContent( UBYTE               mmi_tag,
                                CI_API_MMI_ENQ      *enq);

/*******************************************************************************
 *
 *  Function Name : APICaCiGetCamStatus
 ******************************************************************************/
/*!
 *  \brief               Used to get the status of the CAM slot.
 *  \param[in]       ci_slot                application requests information for this slot
 *  \param[out]     *cam_status       Tells if the CAM is inserted,
 *                                                   initialising or extracted.
 *  \param[out]     *cam_enabling    Pointer mentioning the current status of CAM, whether
 *                                                   it is enabled or disabled
 *  
 *  \return           STATUS
 *                       OK on success 
 *                       NOT_OK otherwise.
 *    
 ******************************************************************************/
STATUS APICaCiGetCamStatus( UBYTE           ci_slot,
                            CAM_STATUS      *cam_status,
                            CAM_ENABLING    *cam_enabling);
/*! @} */

/*****************************************************************************/
/* extern statements - data - should be empty                                */
/*****************************************************************************/
#endif /* APICACI_INCLUDED */

