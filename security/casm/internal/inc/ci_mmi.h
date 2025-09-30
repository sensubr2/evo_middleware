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
*  Project Name        :  WORLDSAT
*  Task/Module Name    :  MMI
*  File Name           :  ci_mmi.h
*  Author              :  Didier Convenant
*  Originated          :  25/02/2004
*
*  Description         :  Header file to be used for common interface mmi
*                       :  management.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   anuk  $$Date:   Jun 08 2007 20:39:40  $
*
******************************************************************************/

#ifndef CI_MMI
#define CI_MMI

/*****************************************************************************/
/* Defines                                                                   */
/*****************************************************************************/
#define NB_SLOT                         (2)
#define NB_MMI_SCREEN                   (2)
#define NO_MENU_STRING_LENGTH           (0)
#define MMI_DEFAULT_TAG                 (0)
#define MMI_MENU_NO_CHOICE              (0)
#define NO_MMI_ID                       (0xFF)
#define NO_APPLI_ID                     (0)
#define NO_APPLI_MAN                    (0)
#define NO_MAN_CODE                     (0)
#define NO_APPLI_TYPE                   (0)
#define NO_MMI_NUMBER                   (NB_MMI_SCREEN)
#define FIRST_VALUE_OF_MMI_TAG          (1)
#define LAST_VALUE_OF_MMI_TAG           (0xFFFF)
/* In a menu or a list there is always a title, subtitle and bottom line */
#define NB_OF_HEADER_ROWS               (3)


/* #define CI_DEBUG*/
/*****************************************************************************/
/* typedefs - enumerations                                                   */
/*****************************************************************************/

/* Static structure to describe a menu/list CAM MMI */
typedef struct cam_mmi_menu_list
{
    USHORT              nb_choice;                
    CI_MMI_TEXT         item[NUMBER_MAX_OF_MENU_ROWS];

} CAM_MMI_MENU_LIST;

typedef struct ci_slot_info
{
    CAM_STATUS                  cam_status;
    ULONG                       appli_id ;                    /* Application identifier to be returned after selection */
    USHORT                      application_manufacturer ;        
    USHORT                      manufacturer_code ;                
    UBYTE                       application_type ;                
    USHORT                      menu_string_length ;        /* display menu string length    */
    UBYTE                       text_char[CAM_MMI_ROW_MAX_LENGTH] ;

} CI_SLOT_INFO;


typedef struct current_mmi_screen
{

    BOOLEAN                     session_opened;
    UBYTE                       mmi_id;
    USHORT                      mmi_tag;
    CI_MMI_TYPE                 mmi_type;
    CAM_MMI_MENU_LIST           mmi_menu_list;
    CI_MMI_ENQ                  mmi_enq;
	USHORT						slot_id;
} CURRENT_MMI_SCREEN;

/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/

/*****************************************************************************/
/* public function prototypes                                                */
/*****************************************************************************/
extern HDI_STATUS InitialiseCamCiSlot(USHORT ci_slot);
extern HDI_STATUS InitialiseCamMmiScreen(USHORT mmi_number);
extern HDI_STATUS InitialiseCamMmiScreens(void);
extern USHORT FindMmiNumberAvailable(void);
extern USHORT FindMmiNumber(UBYTE mmiId);
extern BOOLEAN CheckCamInitialised(USHORT ci_slot);
extern BOOLEAN CheckCamInserted(USHORT ci_slot);
extern USHORT GetNewMmiTag(void);
extern USHORT FindMmiScreen(UBYTE mmi_tag);
extern BYTE GetMmiRowContent(UBYTE    mmi_tag,UBYTE row,CI_API_MMI_TEXT *text_item);
extern BYTE GetMmiEnqContent(UBYTE    mmi_tag,CI_API_MMI_ENQ    *enq);
extern HDI_STATUS RemoveCamMmi(UBYTE mmi_id);
extern HDI_STATUS NotifyCamMenuSelected(UBYTE ci_slot);
extern HDI_STATUS NotifyCamUserResponse(UBYTE    mmi_id,CI_API_MMI_TYPE    type,CI_API_MMI_RESPONSE *response);
extern BOOLEAN GetCamSlotStatus(UBYTE ci_slot,CAM_STATUS *cam_status,CAM_ENABLING *cam_enabling);
extern BOOLEAN CheckCamPermission(USHORT *list,
                        USHORT nb_ca_system_id);
extern BOOLEAN CheckNdsCaId(USHORT ca_system_id);
extern BOOLEAN CheckCamCaId(USHORT ca_system_id);
/*******************************************************************************
 *
 *  Function Name : MmiInit
 *  Description   : Initialise all the static objects.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *    
 ******************************************************************************/
HDI_STATUS MmiInit(void);

/*****************************************************************************/
/* extern statements - data - should be empty                                */
/*****************************************************************************/


#endif /* DVBCI_MMI */
