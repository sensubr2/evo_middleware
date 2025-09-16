/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : HDI4
*  Task/Module Name    : HDI/CORE
*  File Name           : hdicicam.h
*  Author              : Didier CONVENANT
*  Originated          : 
*
*  Description         : Common Interface HDI API
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   sundlee  $$Date:   Dec 13 2006 11:52:32  $
*
******************************************************************************/

#ifndef _HDICICAM
#define _HDICICAM

/*****************************************************************************/
/* Defines                                                                   */
/*****************************************************************************/

/* Appli account for the info_appli_change structure	*/
#define NB_MAX_APPLI                        2 

/* Number max of characters in a CAM MMI row */
#define CAM_MMI_ROW_MAX_LENGTH              128

/* Number max of rows in a menu or a list screen */
#define NUMBER_MAX_OF_MENU_ROWS             30

/*****************************************************************************/
/* typedefs - enumerations                                                   */
/*****************************************************************************/

/* Type of MMI */
typedef enum ci_mmi_type
{
    CI_MMI_ENQUIRY = 1,     /* APDUs enq, answ */
    CI_MMI_LIST,            /* APDUs list, menu_answ */
    CI_MMI_MENU,            /* APDUs menu, menu_answ */
    CI_MMI_REMOVE
} CI_MMI_TYPE;

/* Operating mode of the CAM */
typedef enum ci_operating_mode
{
    CAM_ENABLED,
    CAM_DISABLED
} CI_OPERATING_MODE;

/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/

/* Basic text MMI structure */
typedef struct ci_mmi_text
{ 
    USHORT          len;								
    UBYTE           text[CAM_MMI_ROW_MAX_LENGTH];	
} CI_MMI_TEXT;

/* Information about enquiry MMI */
typedef struct ci_mmi_enq
{
    USHORT          blind;      /* blind user input if == 1 */
    USHORT          len_answ;   /* user input max size      */
    CI_MMI_TEXT     prompt;     /* data to be display       */
} CI_MMI_ENQ;

/* Information about menu/list MMI */
typedef struct ci_mmi_menu_list
{
    USHORT          nb_choice;                      /* choices numbers	*/
    CI_MMI_TEXT     item[NUMBER_MAX_OF_MENU_ROWS];  /* choice text array */
} CI_MMI_MENU_LIST;

/* Used in the case of an anwer i.e. filled by the user */
typedef struct ci_mmi_answer
{ 
    USHORT          answ;       /* 0: cancel, 1: answer */ 
    CI_MMI_TEXT     response;   /* user response        */ 
} CI_MMI_ANSWER;


/* Tells if it is an enquiry or a menu/list MMI */
typedef union ci_mmi_data
{
    CI_MMI_ENQ          enq;        /* APDU enq	        */
    CI_MMI_MENU_LIST    menu_list;  /* APDU menu, list  */
} CI_MMI_DATA;

/* In case of menu/list answer it tells the rows selected by the user answer otherwise */
typedef union ci_mmi_response
{
    CI_MMI_ANSWER	answ_enq;   /* APDU answ                    */
    USHORT          choice;     /* APDU menu_answ 0 : cancel    */
} CI_MMI_RESPONSE;

/* Appli info structure */
typedef struct ci_appli_info
{
    ULONG	 appli_id;                  /* Application identifier to be returned after selection */
    USHORT   slot_id;
    USHORT   application_manufacturer;    
    USHORT   manufacturer_code;
    UBYTE    application_type;
    UBYTE    menu_string_length;        /* display menu string length	*/
    BYTE     *menu_string;                /* display menu string          */
} CI_APPLI_INFO , *CI_APPLI_INFO_PTR;

/* array of applis */
typedef struct ci_msg_info_appli_change
{
    ULONG                   nb_appli;
    CI_APPLI_INFO_PTR       appli[NB_MAX_APPLI];
} CI_MSG_INFO_APPLI_CHANGE, *CI_MSG_INFO_APPLI_CHANGE_PTR;

/*****************************************************************************/
/* public function prototypes                                                */
/*****************************************************************************/

/*******************************************************************************
 *
 *  Function Name : CORECiSlotCapabilites
 *  Description   : This function notifies the core of which tuners can be connected to a CI slot.
 *  Parameters    : slot_id : CAM slot ID, 0 for slot 1, 1 for slot 2.
 *                  num_of_tuner_devices : Number of tuner devices which can be connected to slot_id.
 *                  array_of_tuner_numbers : Array of tuner devices numbers 
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiSlotCapabilites(USHORT slot_id, 
										UBYTE num_of_tuner_devices, 
										DEVICE_NO* array_of_tuner_numbers);

/*******************************************************************************
 *
 *  Function Name : HDICiInit
 *  Description   : Initialise the common interface.
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiInit(void);

/*******************************************************************************
 *
 *  Function Name : HDICiSetOperatingMode
 *  Description   : Set the current operating mode of the CAM.
 *  Parameters    : CI_OPERATING_MODE cam_mode: Working mode of the CAM.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiSetOperatingMode (CI_OPERATING_MODE cam_mode);

/*******************************************************************************
 *
 *  Function Name : HDICiRouteSlot
 *  Description   : This function is called by the Core to attach the tuner to
 *                : the CI slot.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiRouteSlot(DEVICE_NO tuner_device_id, 
                                 USHORT slot_id);

/*******************************************************************************
 *
 *  Function Name : HDICiUnRouteSlot
 *  Description   : This function is called by the Core to detach the tuner to
 *                : the CI slot.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiUnRouteSlot(USHORT slot_id);


/*=================================================================================

                    CONDITIONAL ACCESS API

=================================================================================*/
/*******************************************************************************
 *
 *  Function Name : CORECiCaRegister
 *  Description   : This function tells the core the DVB-CI CA support resource
 *                : is opened by the CAM.
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiCaRegister(void);


/*******************************************************************************
 *
 *  Function Name : CORECiCaListCaSystemId
 *  Description   : This function gives information about the CA system Ids
 *                : used by the CAM(s).
 *
 *  Parameters    : USHORT *list:Pointer to the CA system ID list
 *                : provided by the CAM(s).
 *                : USHORT nb_ca_system_id: Number of CA system ID in the list
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiCaListCaSystemId (USHORT *list,
                                          USHORT nb_ca_system_id);

/*******************************************************************************
 *
 *  Function Name : CORECiCaUnregister
 *  Description   : This function is used to notify the core the conditionnal
 *                : access resource is not available anymore.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiCaUnregister(void);

/*=================================================================================

                    DATE TIME API

=================================================================================*/
/*******************************************************************************
 *
 *  Function Name : CORECiDtTimeRequest
 *  Description   : This function asks the core for the date and time
 *
 *  Parameters    : ULONG *utc_time,, SHORT *local_offset
 *  Changes       : 
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiDtTimeRequest(  ULONG   *utc_time, 
                                        SHORT   *local_offset);

/*=================================================================================

                    HOST CONTROL API

=================================================================================*/
/*******************************************************************************
 *
 *  Function Name : CORECiHcTune
 *  Description   : This function asks the core to tune to a specific service
 *
 *  Parameters    : USHORT network_id,
 *                : USHORT original_network_id,
 *                : USHORT transport_stream_id,
 *                : USHORT service_id
 *                : USHORT reference: Reference of this tune. To be used in
 *                : conjunction with CORECiHcClear function. Only 0xFFFF will be
 *                : used by this function.
 *  Changes       : 
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiHcTune(USHORT network_id,
                               USHORT original_network_id,
                               USHORT transport_stream_id,
                               USHORT service_id,
                               USHORT reference,
                               USHORT slot_id);

/*******************************************************************************
 *
 *  Function Name : CORECiHcReplace
 *  Description   : This functiion asks the core to replace a specific elementary stream
 *                  by another one.
 *
 *  Parameters    : USHORT old_pid,USHORT new_pid,USHORT reference.
 *  Changes       : 
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiHcReplace(	USHORT old_pid,
                                    USHORT new_pid,
                                    USHORT reference,
                                    USHORT slot_id);

/*******************************************************************************
 *
 *  Function Name : CORECiHcClear
 *  Description   : This function asks the core to restore a specific elementary
 *                : stream.
 *                : It informs core that the CAM has released the tuner control.
 *
 *  Parameters    : USHORT reference
 *  Changes       : 
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiHcClear(USHORT reference,
								USHORT slot_id);


/*=================================================================================

                    MAN MACHINE INTERFACE API

=================================================================================*/
/*******************************************************************************
 *
 *  Function Name : CORECiMmiOpen
 *  Description   : Informs the core that the CAM opened an MMI session.
 *
 *  Parameters    : UBYTE mmi_id: MMi session identifier.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiMmiOpen(UBYTE mmi_id,
								USHORT slot_id);

/*******************************************************************************
 *
 *  Function Name : CORECiMmiClose
 *  Description   : When the CAM requests the current MMI be removed the
 *                : HDI drivers will call this function.
 *
 *  Parameters    : UBYTE mmi_id: MMi session identifier.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiMmiClose(UBYTE mmi_id,
								USHORT slot_id);

/*******************************************************************************
 *
 *  Function Name : CORECiInsertModule
 *  Description   : This function notifies the core the CAM initialisation
 *                : went well. The CAM is going to create the transport connection.
 *
 *  Parameters    : USHORT slot_id: CAM logical address (CI slot).
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiInsertModule (USHORT slot_id);


/*******************************************************************************
 *
 *  Function Name : CORECiExtractModule
 *  Description   : This function notifies the core a CAM was extracted.
 *
 *  Parameters    : USHORT logical_ad: CAM logical address (CI slot).
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiExtractModule (USHORT slot_id);


/*******************************************************************************
 *
 *  Function Name : CORECiMmiTables
 *  Description   : Used to inform the CAM with the ASCII tables used by the STB
 *
 *  Parameters    : UBYTE *list_char_tables: Address of the list containing
 *                : the tables account and type. The first byte of the list
 *                : is the number of tables and the following bytes are the
 *                : different tables of characters.
 *                : ULONG max_size: Maximum size of allocated memory for the
 *                : list_char_table pointer.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiMmiTables ( UBYTE *list_char_tables,
                                    ULONG max_size,
                                    USHORT slot_id);

/*******************************************************************************
 *
 *  Function Name : CORECiMmiListAppli
 *  Description   : Used to notify the core about an application list update.
 *
 *  Parameters    : APPLI_INFO	*list_appli: Pointer to the
 *                : application list.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiMmiListAppli(CI_MSG_INFO_APPLI_CHANGE	*list_appli,
                                     USHORT slot_id);


/*******************************************************************************
 *
 *  Function Name : CORECiMmiCmd
 *  Description   : The HDI drivers will call this function every
 *                : time a CAM sends any of the enquiry, menu or list objects.
 *
 *  Parameters    : UBYTE mmi_id: MMI session identifier.
 *                : MMI_TYPE type: Type of display(MMI_ENQUIRY,MMI_MENU,MMI_LIST)
 *                : MMI_DATA *mmi_data: Data pointer structured
 *                : by type (enquiry, menu, etc).
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS CORECiMmiCmd (UBYTE           mmi_id,
                                CI_MMI_TYPE     mmi_type,
                                CI_MMI_DATA     *mmi_data,
                                USHORT          slot_id);


/*******************************************************************************
 *
 *  Function Name : HDICiNotifyCamPmt
 *  Description   : It notifies the DVB CI stack with the PMT.
 *  Parameters    : pmt :Pmt section with no CRC.
 *                : pmt_length :Length of the section
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiNotifyCamPmt(UBYTE *pmt,
                                    USHORT pmt_length,
                                    USHORT slot_id);

/*******************************************************************************
 *
 *  Function Name : HDICiStartDescramble
 *  Description   : It enables the CAM descrambling.
 *  Parameters    : USHORT *pid: Pointer to an array of the PIDs that the core requests
 *                  to be descrambled.
 *                : UBYTE number_of_pid:Number of PIDs in the pid array.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiStartDescramble (USHORT  *pid,
                                        UBYTE   number_of_pids,
                                        USHORT  slot_id);

/*******************************************************************************
 *
 *  Function Name : HDICiStopDescramble
 *  Description   : This function disables the CAM descrambling.
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiStopDescramble (USHORT slot_id);

/*******************************************************************************
 *
 *  Function Name : HDIHcRelease
 *  Description   : It notifies the DVB CI stack that the STB requests the tuner
 *                : control back.
 *  Parameters    : mmi_id: MMI identifier.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiHcRelease(USHORT slot_id);

/*******************************************************************************
 *
 *  Function Name : HDICiNotifyMmiClosed
 *  Description   : It notifies the DVB CI stack that the STB requests to close
 *				  : the mmi session.
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiNotifyMmiClosed(UBYTE mmi_id,
                                       USHORT slot_id);

/*******************************************************************************
 *
 *  Function Name : HDICiNotifyUserResponse
 *  Description   : It notifies the DVB CI stack to inform the CAM with user
 *                : response.
 *  Parameters    : mmi_id: MMI identifier.
 *                : CI_MMI_TYPE type: Type of the MMI.
 *                : CI_MMI_RESPONSE *response: Contains the user response.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiNotifyUserResponse(UBYTE             mmi_id,
                                          CI_MMI_TYPE       mmi_type,
                                          CI_MMI_RESPONSE   *response,
                                          USHORT            slot_id);


/*******************************************************************************
 *
 *  Function Name : HDINotifyCamUserResponse
 *  Description   : It notifies the DVB CI stack to inform the CAM with user
 *                : response.
 *  Parameters    : ULONG appli_id.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
extern HDI_STATUS HDICiNotifySelect(ULONG appli_id,
									USHORT slot_id);

#endif /* _HDICICAM */
