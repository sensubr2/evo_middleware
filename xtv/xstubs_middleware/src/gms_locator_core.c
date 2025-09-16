/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  XTV Support (Core) (XtvSupt)
*  File Name           :  tv_core.c
*  Author              :  Anxo Cerqueiro
*  Originated          :  10/09/01
*
*  Description         :  Source file to the XTV functions related to XLOCATOR
*                         type processing.
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:09:20  $
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
//#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "tv_core.h"
#include "xt_t048.h"
//#include "coredbg.h"

/*********************************************************************
    LOCAL MACROS
*********************************************************************/
static XBOOL isSameTransportStream = XFALSE;

/* From dvbstrng.h*/
#ifndef DVB_UNICODE_PRE
#define DVB_UNICODE_PRE     0x11
#endif
PRVFUNC STATUS DvbStrLen(const UBYTE *string, USHORT *length);
PRVFUNC STATUS DvbStrCpy(UBYTE *dest, const UBYTE *src);
PRVFUNC STATUS DvbStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);
PRVFUNC STATUS DvbStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same);


#define MIN(a,b) (((a) < (b) && (a) || (!b)) ? (a) : (b))

XSTATUS CORE_LOCATOR_EVENT_Make(XBOOL valid_event_id,
                                MW_EVENT_REF mw_event_ref,
                                XLOCATOR_EVENT *dvb_event_ref);
/*********************************************************************/
/* Function: XMW_LOCATOR_GetType                                     */
/*                                                                   */
/* Description: Get the type of the given XLOCATOR                   */
/* Output parameter will have only the first half of the byte,       */
/* which shows the general types (see tv_core.h)                     */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*      IN      Locator to get the type of.              */
/*   UBYTE*         OUT     The type of the XLOCATOR-as defined above*/
/*********************************************************************/
XSTATUS XMW_LOCATOR_GetType(const XLOCATOR    *locator,
                                  XUCHAR      *locator_type)
{
    if((locator == NULL) || (locator_type == NULL))
    {
        return(XSTATUS_PARAM_ERROR);
    }

    *locator_type = (locator->type.event.tag & 0xF0);
    return(XSTATUS_OK);
}


/*********************************************************************/
/* Function: XMW_LOCATOR_MakeFile                                    */
/*                                                                   */
/* Description: Put the data provided into the XLOCATOR format       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCDATA*        IN      file name for the event ref.             */
/*   XUCHAR         IN      flags showing how to open the file       */
/*   XLOCATOR*      OUT     Locator for the file specified.          */
/*********************************************************************/
XSTATUS XMW_LOCATOR_MakeFile( const XCDATA      *file_name,
                                    XUCHAR      xfile_open_type,
                                    XLOCATOR    *file_ref)
{
    if((file_name == NULL) || (file_ref == NULL) || (file_name->length > MAX_EVENT_FILE_NAME))
    {
        return(XSTATUS_PARAM_ERROR);
    }

    /* Add the open mode to general XLOCATOR file type code */
    file_ref->type.file.tag = XLOCATOR_TYPE_FILE + xfile_open_type;

    /* Call an API string processing function. It guarantees no overflow in the string */
    DvbStrnCpy(file_ref->type.file.file_name,file_name->data,MAX_EVENT_FILE_NAME);

    return(XSTATUS_OK);
}


/*********************************************************************/
/* Function: XMW_LOCATOR_ReadFile                                    */
/*                                                                   */
/* Description: Get the data from the XLOCATOR structure.            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*      IN      File Locator to be interpreted.          */
/*   XUCHAR*        OUT     flags showing how to open the file       */
/*   XDATA*         IN/OUT  The file name. The length field          */
/*                          of the XDATA* parameter that is passed in*/
/*                          is the maximum available space for data. */
/*********************************************************************/
XSTATUS XMW_LOCATOR_ReadFile( const XLOCATOR *file_ref,
                                    XUCHAR   *xfile_open_type,
                                    XDATA    *file_name)
{
    XUSHORT length;

    if((file_ref == NULL) || (xfile_open_type == NULL)
        || (file_name == NULL)
        || ((file_ref->type.file.tag & 0xF0) != XLOCATOR_TYPE_FILE) )
    {
        return(XSTATUS_PARAM_ERROR);
    }

    /* Second half of tag has the open mode */
    *xfile_open_type = file_ref->type.file.tag & 0x0F;

    /* Call an API string processing function */
    DvbStrLen(file_ref->type.file.file_name, &length);

    length = MIN(length,file_name->length);
    file_name->length = length;
    DvbStrnCpy(file_name->data,file_ref->type.file.file_name,length);

    return(XSTATUS_OK);
}


/*********************************************************************/
/* Function: XMW_LOCATOR_MakeDecoder                                 */
/*                                                                   */
/* Description: Put the data provided into the XLOCATOR format       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XULONG      IN      Identifier for a decoder.                */
/*   XLOCATOR*      OUT     Locator for the file specified.          */
/*********************************************************************/

XSTATUS XMW_LOCATOR_MakeDecoder( const XULONG decoder_id,
                               XLOCATOR    *decoder_locator)
{
    if (decoder_locator == NULL)
    {
        return(XSTATUS_PARAM_ERROR);
    }

	decoder_locator->type.decoder.tag = XLOCATOR_TYPE_DECODER;
    decoder_locator->type.decoder.decoder_id = decoder_id;

    return(XSTATUS_OK);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_MakeContext                                 */
/*                                                                   */
/* Description: Put the data provided into the XLOCATOR format       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XULONG      IN      Identifier for a context.                */
/*   XLOCATOR*      OUT     Locator for the file specified.          */
/*********************************************************************/

XSTATUS XMW_LOCATOR_MakeContext( const XULONG context_id,
                               XLOCATOR    *context_locator)
{
    if (context_locator == NULL)
    {
        return(XSTATUS_PARAM_ERROR);
    }

	context_locator->type.context.tag = XLOCATOR_TYPE_CONTEXT;
    context_locator->type.context.context_id = context_id;

    return(XSTATUS_OK);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_ReadDecoder                                 */
/*                                                                   */
/* Description: Get the data from the XLOCATOR structure.            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*      IN      Decoder Locator to be interpreted.       */
/*   XULONG*     OUT        Decoder identifier.                         */
/*********************************************************************/
XSTATUS XMW_LOCATOR_ReadDecoder( const XLOCATOR *decoder_locator,
                                       XULONG   *decoder_id)
{
    if ((decoder_id == NULL) || (decoder_locator == NULL)
        || (decoder_locator->type.decoder.tag != XLOCATOR_TYPE_DECODER))
    {
        return(XSTATUS_PARAM_ERROR);
    }

    *decoder_id = decoder_locator->type.decoder.decoder_id;
    return(XSTATUS_OK);
}


/*********************************************************************/
/* Function: XMW_LOCATOR_MakeEvent                                   */
/*                                                                   */
/* Description: Put the data provided into the XLOCATOR format       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XBOOL          IN      is the eventID valid?                    */
/*   MW_EVENT_REF   IN      Event reference                          */
/*   XLOCATOR*      OUT     LocatorEvent for the dvb event specified.*/
/*********************************************************************/
XSTATUS XMW_LOCATOR_MakeEvent(XBOOL     valid_event_id,
                              MW_EVENT_REF mw_event_ref,
                              XLOCATOR  *dvb_event_ref)
{
    if(dvb_event_ref == NULL)
    {
        return(XSTATUS_PARAM_ERROR);
    }

    if (valid_event_id)
    {
        dvb_event_ref->type.event.tag = XLOCATOR_TYPE_EVENT_DVB_SI_VALID;
    }
    else
    {
        dvb_event_ref->type.event.tag = XLOCATOR_TYPE_EVENT_DVB_SI_INVALID;
    }

    dvb_event_ref->type.event.original_network_id[1] = (UBYTE)(mw_event_ref.original_network_id & 0x00FF);
    dvb_event_ref->type.event.original_network_id[0] = (UBYTE)((mw_event_ref.original_network_id & 0xFF00)>>8);
    dvb_event_ref->type.event.transport_stream_id[1] = (UBYTE)(mw_event_ref.transport_stream_id & 0x00FF);;
    dvb_event_ref->type.event.transport_stream_id[0] = (UBYTE)((mw_event_ref.transport_stream_id & 0xFF00)>>8);
    dvb_event_ref->type.event.service_id[1] = (UBYTE)(mw_event_ref.service_id & 0x00FF);
    dvb_event_ref->type.event.service_id[0] = (UBYTE)((mw_event_ref.service_id & 0xFF00)>>8);
    dvb_event_ref->type.event.event_id[1] = (UBYTE)(mw_event_ref.event_id & 0x00FF);;
    dvb_event_ref->type.event.event_id[0] = (UBYTE)((mw_event_ref.event_id & 0xFF00)>>8);

    return XSTATUS_OK;
}


/*********************************************************************/
/* Function: XMW_LOCATOR_ReadEvent                                   */
/*                                                                   */
/* Description: Get the data from the XLOCATOR structure.            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*       IN     EventRef for the dvb event specified.    */
/*   XBOOL  *       OUT     is the event_id valid?                   */
/*   MW_EVENT_REF * OUT     Event ref                                */
/*********************************************************************/
XSTATUS XMW_LOCATOR_ReadEvent(const XLOCATOR  *dvb_event_ref,
                                    XBOOL     *valid_event_id,
                                    MW_EVENT_REF *mw_event_ref)
{
    if ((dvb_event_ref == NULL) || (valid_event_id == NULL)
        || (mw_event_ref == NULL)
        || ((dvb_event_ref->type.event.tag & 0xF0) != XLOCATOR_TYPE_EVENT_DVB_SI))
    {
        return(XSTATUS_PARAM_ERROR);
    }

    if (dvb_event_ref->type.event.tag == XLOCATOR_TYPE_EVENT_DVB_SI_VALID)
    {
        *valid_event_id = XTRUE;
    }
    else
    {
        *valid_event_id = XFALSE;
    }

    mw_event_ref->original_network_id = ((dvb_event_ref->type.event.original_network_id[0] << 8) & 0xFF00);
    mw_event_ref->original_network_id |= dvb_event_ref->type.event.original_network_id[1];
    mw_event_ref->transport_stream_id = ((dvb_event_ref->type.event.transport_stream_id[0] << 8) & 0xFF00);
    mw_event_ref->transport_stream_id |= dvb_event_ref->type.event.transport_stream_id[1];
    mw_event_ref->service_id = ((dvb_event_ref->type.event.service_id[0] << 8) & 0xFF00);
    mw_event_ref->service_id |= dvb_event_ref->type.event.service_id[1];
    mw_event_ref->event_id = ((dvb_event_ref->type.event.event_id[0] << 8) & 0xFF00);
    mw_event_ref->event_id |= dvb_event_ref->type.event.event_id[1];

    return XSTATUS_OK;
}


/*********************************************************************/
/* Function: XMW_LOCATOR_EVENT_Make                                  */
/*                                                                   */
/* Description: Put the data provided into the XLOCATOR format       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XBOOL          IN      is the eventID valid?                    */
/*   MW_EVENT_REF   IN      Event reference                          */
/*   XLOCATOR_EVENT*OUT     LocatorEvent for the dvb event specified.*/
/*********************************************************************/
XSTATUS XMW_LOCATOR_EVENT_Make(XBOOL           valid_event_id,
                               MW_EVENT_REF    mw_event_ref,
                               XLOCATOR_EVENT  *dvb_event_ref)
{
    if(dvb_event_ref == NULL)
    {
        return(XSTATUS_PARAM_ERROR);
    }

    if (valid_event_id)
        dvb_event_ref->tag = XLOCATOR_TYPE_EVENT_DVB_SI_VALID;
    else dvb_event_ref->tag = XLOCATOR_TYPE_EVENT_DVB_SI_INVALID;

    dvb_event_ref->original_network_id[1] = (UBYTE)(mw_event_ref.original_network_id & 0x00FF);
    dvb_event_ref->original_network_id[0] = (UBYTE)((mw_event_ref.original_network_id & 0xFF00)>>8);
    dvb_event_ref->transport_stream_id[1] = (UBYTE)(mw_event_ref.transport_stream_id & 0x00FF);;
    dvb_event_ref->transport_stream_id[0] = (UBYTE)((mw_event_ref.transport_stream_id & 0xFF00)>>8);
    dvb_event_ref->service_id[1] = (UBYTE)(mw_event_ref.service_id & 0x00FF);;
    dvb_event_ref->service_id[0] = (UBYTE)((mw_event_ref.service_id & 0xFF00)>>8);
    dvb_event_ref->event_id[1] = (UBYTE)(mw_event_ref.event_id & 0x00FF);;
    dvb_event_ref->event_id[0] = (UBYTE)((mw_event_ref.event_id & 0xFF00)>>8);
    return XSTATUS_OK;
}


/*********************************************************************/
/* Function: XMW_LOCATOR_EVENT_Read                                  */
/*                                                                   */
/* Description: Get the data from the XLOCATOR_EVENT structure.      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT* IN     EventRef for the dvb event specified.    */
/*   XBOOL  *       OUT     is the eventID valid?                    */
/*   MW_EVENT_REF * OUT     EventRef of the event                    */
/*********************************************************************/
XSTATUS XMW_LOCATOR_EVENT_Read(const XLOCATOR_EVENT  *dvb_event_ref,
                                     XBOOL           *valid_event_id,
                                     MW_EVENT_REF    *mw_event_ref)
{
    if ((dvb_event_ref == NULL) || (valid_event_id == NULL)
        || (mw_event_ref == NULL)
        || ((dvb_event_ref->tag & 0xF0) != XLOCATOR_TYPE_EVENT_DVB_SI))
    {
        return(XSTATUS_PARAM_ERROR);
    }

    if (dvb_event_ref->tag == XLOCATOR_TYPE_EVENT_DVB_SI_VALID)
        *valid_event_id = XTRUE;
    else *valid_event_id = XFALSE;

    mw_event_ref->original_network_id = ((dvb_event_ref->original_network_id[0] << 8) & 0xFF00);
    mw_event_ref->original_network_id |= dvb_event_ref->original_network_id[1];
    mw_event_ref->transport_stream_id = ((dvb_event_ref->transport_stream_id[0] << 8) & 0xFF00);
    mw_event_ref->transport_stream_id |= dvb_event_ref->transport_stream_id[1];
    mw_event_ref->service_id = ((dvb_event_ref->service_id[0] << 8) & 0xFF00);
    mw_event_ref->service_id |= dvb_event_ref->service_id[1];
    mw_event_ref->event_id = ((dvb_event_ref->event_id[0] << 8) & 0xFF00);
    mw_event_ref->event_id |= dvb_event_ref->event_id[1];
    return XSTATUS_OK;
}


/*********************************************************************/
/* Function: XMW_LOCATOR_MakeFromLocatorEvent                        */
/*                                                                   */
/* Description: Create a XLOCATOR from a XLOCATOR_EVENT.             */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT* IN     event to create a locator for.           */
/*   XLOCATOR*      OUT     Locator for the dvb_event specified.     */
/*********************************************************************/
XLOCATOR* XMW_LOCATOR_MakeFromLocatorEvent(const XLOCATOR_EVENT *dvb_event,
                                          XLOCATOR       *dvb_event_ref)
{
    if((dvb_event == NULL) || (dvb_event_ref == NULL)
        ||((dvb_event->tag & 0xF0) != XLOCATOR_TYPE_EVENT_DVB_SI))
    {
        return (NULL);
    }
    else
    {
        dvb_event_ref->type.event.tag            = dvb_event->tag;
        dvb_event_ref->type.event.event_id[0]    = dvb_event->event_id[0];
        dvb_event_ref->type.event.event_id[1]    = dvb_event->event_id[1];
        dvb_event_ref->type.event.service_id[0]    = dvb_event->service_id[0];
        dvb_event_ref->type.event.service_id[1]    = dvb_event->service_id[1];
        dvb_event_ref->type.event.transport_stream_id[0]= dvb_event->transport_stream_id[0];
        dvb_event_ref->type.event.transport_stream_id[1]= dvb_event->transport_stream_id[1];
        dvb_event_ref->type.event.original_network_id[0]= dvb_event->original_network_id[0];
        dvb_event_ref->type.event.original_network_id[1]= dvb_event->original_network_id[1];
    }

    return (dvb_event_ref);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_GetMWInfo                                   */
/*                                                                   */
/* Description: Retrieves MW specific information regarding the      */
/*                        specified locator                          */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*         IN   locator                                  */
/*   MW_XLOCATOR_INFO* OUT  locator mw specific info                 */
/*********************************************************************/
XSTATUS XMW_LOCATOR_GetMWInfo(const XLOCATOR         *locator,
                                    MW_XLOCATOR_INFO *pMw_locator_info)
{
    MW_XLOCATOR_INFO info = {0};

    if ((locator == NULL) || (pMw_locator_info == NULL))
    {
        return (XSTATUS_PARAM_ERROR);
    }

    /* stub function for NDS Core */
    *pMw_locator_info = info;

    return (XSTATUS_OK);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_IsSame                                      */
/*                                                                   */
/* Description: check if both locators are the same                  */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR* IN     first locator.                                 */
/*   XLOCATOR* IN     second locator.                                */
/*   XBOOL*    OUT    XTRUE if both locators are the same,           */
/*                    XFALSE if not                                  */
/*********************************************************************/
XSTATUS XMW_LOCATOR_IsSame(const XLOCATOR *pFirst_locator,
                           const XLOCATOR *pSecond_locator,
                                 XBOOL    *pIs_same)
{
    XUCHAR first_tag, second_tag;


    if ((pFirst_locator == NULL) ||
        (pSecond_locator == NULL) ||
        (pIs_same == NULL))
    {
        return (XSTATUS_PARAM_ERROR);
    }

    /* use event tag as default */
    first_tag = pFirst_locator->type.event.tag & 0xF0;
    second_tag = pSecond_locator->type.event.tag & 0xF0;
    *pIs_same = XFALSE;

    if (first_tag == second_tag)
    {
        switch (first_tag)
        {
            case XLOCATOR_TYPE_UNSPECIFIED:
            case XLOCATOR_TYPE_NULL:
                *pIs_same = XTRUE;
            break;

            case XLOCATOR_TYPE_EVENT_DVB_SI:
                first_tag = pFirst_locator->type.event.tag & XLOCATOR_TYPE_EVENT_DVB_SI_VALID;
                second_tag = pSecond_locator->type.event.tag & XLOCATOR_TYPE_EVENT_DVB_SI_VALID;
                if (first_tag == second_tag)
                {
                    if ((first_tag != XLOCATOR_TYPE_EVENT_DVB_SI_VALID) ||
                        ((pFirst_locator->type.event.event_id[0] ==
                            pSecond_locator->type.event.event_id[0]) &&
                         (pFirst_locator->type.event.event_id[1] ==
                            pSecond_locator->type.event.event_id[1]) &&
                         (pFirst_locator->type.event.service_id[0] ==
                            pSecond_locator->type.event.service_id[0])&&
                         (pFirst_locator->type.event.service_id[1] ==
                            pSecond_locator->type.event.service_id[1])&&
                         (pFirst_locator->type.event.transport_stream_id[0] ==
                            pSecond_locator->type.event.transport_stream_id[0])&&
                         (pFirst_locator->type.event.transport_stream_id[1] ==
                            pSecond_locator->type.event.transport_stream_id[1])&&
                         (pFirst_locator->type.event.original_network_id[0] ==
                            pSecond_locator->type.event.original_network_id[0])&&
                         (pFirst_locator->type.event.original_network_id[1] ==
                            pSecond_locator->type.event.original_network_id[1])
                          ))
                    {
                        *pIs_same = XTRUE;
                    }
                }
            break;

			case XLOCATOR_TYPE_EVENT_XSI:
                first_tag = pFirst_locator->type.event.tag & XLOCATOR_TYPE_EVENT_XSI;
                second_tag = pSecond_locator->type.event.tag & XLOCATOR_TYPE_EVENT_XSI;
                if (first_tag == second_tag)
                {
                    if (
                        ((pFirst_locator->type.event.event_id[0] ==
                            pSecond_locator->type.event.event_id[0]) &&
                         (pFirst_locator->type.event.event_id[1] ==
                            pSecond_locator->type.event.event_id[1]) &&
                         (pFirst_locator->type.event.service_id[0] ==
                            pSecond_locator->type.event.service_id[0])&&
                         (pFirst_locator->type.event.service_id[1] ==
                            pSecond_locator->type.event.service_id[1])&&
                         (pFirst_locator->type.event.transport_stream_id[0] ==
                            pSecond_locator->type.event.transport_stream_id[0])&&
                         (pFirst_locator->type.event.transport_stream_id[1] ==
                            pSecond_locator->type.event.transport_stream_id[1])&&
                         (pFirst_locator->type.event.original_network_id[0] ==
                            pSecond_locator->type.event.original_network_id[0])&&
                         (pFirst_locator->type.event.original_network_id[1] ==
                            pSecond_locator->type.event.original_network_id[1])
                          ))
                    {
                        *pIs_same = XTRUE;
                    }
                }
            break;

            case XLOCATOR_TYPE_FILE:
                if ((strlen((char *)pFirst_locator->type.file.file_name) ==
                     strlen((char *)pSecond_locator->type.file.file_name)) &&
                    (memcmp(&pFirst_locator->type.file.file_name,
                            &pSecond_locator->type.file.file_name,
                            strlen((char *)pFirst_locator->type.file.file_name) == 0)))
                {
                    *pIs_same = XTRUE;
                }

            break;

            case XLOCATOR_TYPE_DECODER:
                if (pFirst_locator->type.decoder.decoder_id ==
                    pSecond_locator->type.decoder.decoder_id)
                {
                    *pIs_same = XTRUE;
                }
            break;

			case XLOCATOR_TYPE_CONTEXT:
				if (pFirst_locator->type.context.context_id ==
					pSecond_locator->type.context.context_id)
				{
					*pIs_same = XTRUE;
				}
			break;

            default:
                return (XSTATUS_PARAM_ERROR);
            break;

        }
    }

    return (XSTATUS_OK);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_IsSameService                               */
/*                                                                   */
/* Description: check if both event locators refer to same service   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT* IN     first locator.                           */
/*   XLOCATOR_EVENT* IN     second locator.                          */
/*   XBOOL*          OUT    XTRUE if both locators refer to the same */
/*                          service, XFALSE if not                   */
/*********************************************************************/
XSTATUS XMW_LOCATOR_IsSameService(const XLOCATOR_EVENT *pFirst_locator,
                                  const XLOCATOR_EVENT *pSecond_locator,
                                        XBOOL          *pIs_same_service)
{
    XUCHAR first_tag, second_tag;

    if ((pFirst_locator == NULL) ||
        (pSecond_locator == NULL) ||
        (pIs_same_service == NULL))
    {
        return (XSTATUS_PARAM_ERROR);
    }

    first_tag = pFirst_locator->tag & 0xF0;
    second_tag = pSecond_locator->tag & 0xF0;
    if ((first_tag != XLOCATOR_TYPE_EVENT_DVB_SI) ||
        (second_tag != XLOCATOR_TYPE_EVENT_DVB_SI))
    {
        return (XSTATUS_PARAM_ERROR);
    }

    if ((pFirst_locator->service_id[0] ==
            pSecond_locator->service_id[0])&&
         (pFirst_locator->service_id[1] ==
            pSecond_locator->service_id[1])&&
         (pFirst_locator->transport_stream_id[0] ==
            pSecond_locator->transport_stream_id[0])&&
         (pFirst_locator->transport_stream_id[1] ==
            pSecond_locator->transport_stream_id[1])&&
         (pFirst_locator->original_network_id[0] ==
            pSecond_locator->original_network_id[0])&&
         (pFirst_locator->original_network_id[1] ==
            pSecond_locator->original_network_id[1]))
    {
        *pIs_same_service = XTRUE;
    }
    else
    {
        *pIs_same_service = XFALSE;
    }

    return (XSTATUS_OK);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_MakeNull                                    */
/*                                                                   */
/* Description: Build a null value locator                           */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR* IN     pNull_locator.                                 */
/*********************************************************************/

XSTATUS XMW_LOCATOR_MakeNull( _out_ XLOCATOR    *pNull_locator )
{
    XSTATUS status = XSTATUS_PARAM_ERROR;

    if (pNull_locator != NULL)
    {
        pNull_locator->type._null.tag = XLOCATOR_TYPE_NULL;
         status = XSTATUS_OK;
    }

    return status;
}

/*********************************************************************/
/* Function: XMW_LOCATOR_IsLegal                                     */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT*          IN      First event locator               */
/*   XLOCATOR_EVENT*          IN      Second event locator              */
/*   XBOOL*                  OUT     XTRUE if both locators are same  */
/*                                                    XFALSE if not     */
/*********************************************************************/
XSTATUS XMW_LOCATOR_IsLegal( _in_ XLOCATOR    *pLocator, _out_ XBOOL *pIs_legal)
{
    XSTATUS status = XSTATUS_OK;

    if (pLocator == NULL ||pIs_legal == NULL)
    {
        status    = XSTATUS_PARAM_ERROR;
    }
    else
    {
        *pIs_legal    = (((pLocator->type.event.tag & 0xF0) == XLOCATOR_TYPE_EVENT_DVB_SI)
                        || ((pLocator->type.file.tag & 0xF0) == XLOCATOR_TYPE_FILE)
                        || (pLocator->type.decoder.tag == XLOCATOR_TYPE_DECODER)
                        || (pLocator->type.context.tag == XLOCATOR_TYPE_CONTEXT)
                        || (pLocator->type._null.tag == XLOCATOR_TYPE_NULL));
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_EVENT_Copy                                  */
/*                                                                   */
/* Description: Duplicates an event locator                          */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT*          OUT     Duplicated event locator           */
/*   XLOCATOR_EVENT*          IN      Source event locator              */
/*********************************************************************/
XSTATUS XMW_LOCATOR_EVENT_Copy (_out_ XLOCATOR_EVENT        *pDest_locator,
                                _in_  const XLOCATOR_EVENT    *pSource_locator)
{

    XSTATUS    status = XSTATUS_OK;

    if (pDest_locator == NULL
        || pSource_locator == NULL
        || ((pSource_locator->tag & 0xF0) != XLOCATOR_TYPE_EVENT_DVB_SI))
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pDest_locator->tag = pSource_locator->tag;
        pDest_locator->event_id[0] = pSource_locator->event_id[0];
        pDest_locator->event_id[1] = pSource_locator->event_id[1];
        pDest_locator->service_id[0] = pSource_locator->service_id[0];
        pDest_locator->service_id[1] = pSource_locator->service_id[1];
        pDest_locator->transport_stream_id[0] = pSource_locator->transport_stream_id[0] ;
        pDest_locator->transport_stream_id[1] = pSource_locator->transport_stream_id[1];
        pDest_locator->original_network_id[0] = pSource_locator->original_network_id[0] ;
        pDest_locator->original_network_id[1] = pSource_locator->original_network_id[1];
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_FILE_Copy                                   */
/*                                                                   */
/* Description: Duplicates a file locator                            */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_FILE*          OUT     Duplicated file locator           */
/*   XLOCATOR_FILE*          IN      source file locator              */
/*********************************************************************/
XSTATUS XMW_LOCATOR_FILE_Copy(_out_ XLOCATOR_FILE        *pDest_locator,
                              _in_  const XLOCATOR_FILE    *pSource_locator)
{
    XSTATUS    status = XSTATUS_OK;

    if (pDest_locator == NULL
        || pSource_locator == NULL
        || ((pSource_locator->tag &0xF0) != XLOCATOR_TYPE_FILE))
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pDest_locator->tag = pSource_locator->tag;
        DvbStrCpy((UBYTE *)pDest_locator->file_name, (UBYTE *)pSource_locator->file_name);
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_DECODER_Copy                                */
/*                                                                   */
/* Description: Duplicates a decoder locator                         */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_DECODER*          OUT    Duplicated Decoder locator     */
/*   XLOCATOR_DECODER*          IN     Source Decoder locator        */
/*********************************************************************/
XSTATUS XMW_LOCATOR_DECODER_Copy(_out_ XLOCATOR_DECODER            *pDest_locator,
                                 _in_  const XLOCATOR_DECODER    *pSource_locator)
{

    XSTATUS status = XSTATUS_OK;

    if (pDest_locator == NULL || pSource_locator == NULL || (pSource_locator->tag != XLOCATOR_TYPE_DECODER))
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pDest_locator->tag          = pSource_locator->tag;
        pDest_locator->decoder_id = pSource_locator->decoder_id;
    }

    return (status);
}


/*********************************************************************/
/* Function: XMW_LOCATOR_MakeFromLocatorEvent_External               */
/*                                                                   */
/* Description: makes an XLOCATOR from an event locator              */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT*          IN      Source event locator               */
/*   XLOCATOR*              OUT     created Xlocator                  */
/*********************************************************************/
XSTATUS XMW_LOCATOR_MakeFromLocatorEvent_External(const XLOCATOR_EVENT *dvb_event,
                                          XLOCATOR       *dvb_event_ref)
{
    XSTATUS        status = XSTATUS_OK;

    if(dvb_event == NULL
        || dvb_event_ref == NULL
        ||((dvb_event->tag & 0xF0) != XLOCATOR_TYPE_EVENT_DVB_SI))
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        dvb_event_ref->type.event.tag            = dvb_event->tag;
        dvb_event_ref->type.event.event_id[0]    = dvb_event->event_id[0];
        dvb_event_ref->type.event.event_id[1]    = dvb_event->event_id[1];
        dvb_event_ref->type.event.service_id[0]    = dvb_event->service_id[0];
        dvb_event_ref->type.event.service_id[1]    = dvb_event->service_id[1];
        dvb_event_ref->type.event.transport_stream_id[0]= dvb_event->transport_stream_id[0];
        dvb_event_ref->type.event.transport_stream_id[1]= dvb_event->transport_stream_id[1];
        dvb_event_ref->type.event.original_network_id[0]= dvb_event->original_network_id[0];
        dvb_event_ref->type.event.original_network_id[1]= dvb_event->original_network_id[1];
    }

    return(XSTATUS_OK);
}


/*********************************************************************/
/* Function: XMW_LOCATOR_EVENT_MakeFromLocator                       */
/*                                                                   */
/* Description: creates an event locator from an XLOCATOR with       */
/* event                                                             */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*              IN      xlocator with event                  */
/*   XLOCATOR_EVENT*          IN      created event locator              */
/*********************************************************************/
XSTATUS XMW_LOCATOR_EVENT_MakeFromLocator(_in_  const XLOCATOR *dvb_event_ref,
                                        _out_ XLOCATOR_EVENT *dvb_event)
{

    XSTATUS        status = XSTATUS_OK;

    if(dvb_event == NULL
        || dvb_event_ref == NULL
        || ((dvb_event_ref->type.event.tag & 0xF0) != XLOCATOR_TYPE_EVENT_DVB_SI))
    {
        status =  XSTATUS_PARAM_ERROR;
    }
    else
    {
        dvb_event->tag                         = dvb_event_ref->type.event.tag;
        dvb_event->event_id[0]                = dvb_event_ref->type.event.event_id[0];
        dvb_event->event_id[1]                = dvb_event_ref->type.event.event_id[1];
        dvb_event->service_id[0]            = dvb_event_ref->type.event.service_id[0];
        dvb_event->service_id[1]            = dvb_event_ref->type.event.service_id[1];
        dvb_event->transport_stream_id[0]    = dvb_event_ref->type.event.transport_stream_id[0];
        dvb_event->transport_stream_id[1]    = dvb_event_ref->type.event.transport_stream_id[1];
        dvb_event->original_network_id[0]    = dvb_event_ref->type.event.original_network_id[0];
        dvb_event->original_network_id[1]    = dvb_event_ref->type.event.original_network_id[1];
    }

    return(status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_EVENT_IsLegal                               */
/*                                                                   */
/* Description: Gets an event locator and checks whether            */
/* the locator is valid or not                                        */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT*          IN    Event locator                       */
/*   XBOOL*                  OUT   XTRUE if locator has a valid one   */
/*                                                    XFALSE if not     */
/*********************************************************************/
XSTATUS XMW_LOCATOR_EVENT_IsLegal(_in_  XLOCATOR_EVENT    *pLocator,
                                  _out_ XBOOL    *pIs_legal)
{
    XSTATUS    status = XSTATUS_OK;

    if (pLocator == NULL || pIs_legal == NULL)
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        if (pLocator->tag == XLOCATOR_TYPE_EVENT_DVB_SI_VALID
            || pLocator->tag == XLOCATOR_TYPE_EVENT_XSI)
        {
            *pIs_legal =  XTRUE;
        }
        else
        {
            *pIs_legal =  XFALSE;
        }
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_DECODER_Make                                */
/*                                                                   */
/* Description: creates a new Decoder locator from the inputs        */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XULONG                  IN      Decoder Id                          */
/*   XLOCATOR_DECODER*      OUT     Decoder locator for the given id */
/*********************************************************************/
XSTATUS XMW_LOCATOR_DECODER_Make(_in_ const XULONG        decoder_id,
                                _out_ XLOCATOR_DECODER    *pDecoder_locator)
{
    XSTATUS status = XSTATUS_OK;

    if (pDecoder_locator == NULL)
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pDecoder_locator->tag            = XLOCATOR_TYPE_DECODER;
        pDecoder_locator->decoder_id    = decoder_id;
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_DECODER_Read                                */
/*                                                                   */
/* Description: Gets a decoder locator and read the decoder id of it */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_DECODER*      IN      First event locator               */
/*   XULONG*                  OUT     Decoder ID of DECODER XLOCATOR   */
/*********************************************************************/
XSTATUS XMW_LOCATOR_DECODER_Read (_in_  const XLOCATOR_DECODER    *decoder_locator,
                                _out_ XULONG                    *pDecoder_id)
{
    XSTATUS status = XSTATUS_OK;

    if (decoder_locator ==NULL
        || pDecoder_id == NULL
        || (decoder_locator->tag != XLOCATOR_TYPE_DECODER))
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        *pDecoder_id = decoder_locator->decoder_id;
    }

    return (status);
}


/*********************************************************************/
/* Function: XMW_LOCATOR_Copy                                        */
/*                                                                   */
/* Description: Duplicates an XLOCATOR                               */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*          OUT     Duplicated locator                      */
/*   XLOCATOR*          IN      Source locator to be copied              */
/*********************************************************************/
XSTATUS XMW_LOCATOR_Copy(_out_ XLOCATOR            *pDest_locator,
                         _in_  const XLOCATOR    *pSource_locator)
{

    XSTATUS status = XSTATUS_OK;

    if (pSource_locator == NULL || pSource_locator == NULL)
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        switch (pSource_locator->type.file.tag & 0xF0)
        {
            case XLOCATOR_TYPE_UNSPECIFIED:
                pDest_locator->type.file.tag = XLOCATOR_TYPE_UNSPECIFIED;
                break;

            case XLOCATOR_TYPE_NULL:
                status = XMW_LOCATOR_MakeNull(pDest_locator);
                break;

            case XLOCATOR_TYPE_EVENT_DVB_SI:
                status = XMW_LOCATOR_EVENT_Copy(&(pDest_locator->type.event),
                                                    &(pSource_locator->type.event));

                break;

            case XLOCATOR_TYPE_EVENT_XSI:
                status = XMW_LOCATOR_EVENT_Copy(&(pDest_locator->type.event),
                                                    &(pSource_locator->type.event));

                break;

            case XLOCATOR_TYPE_FILE:
                status = XMW_LOCATOR_FILE_Copy(&(pDest_locator->type.file),
                                                 &(pSource_locator->type.file));
                break;

            case XLOCATOR_TYPE_DECODER:
                status = XMW_LOCATOR_DECODER_Copy(&(pDest_locator->type.decoder),
                                                    &(pSource_locator->type.decoder));

                break;

            case XLOCATOR_TYPE_CONTEXT:
                status = XMW_LOCATOR_CONTEXT_Copy(&(pDest_locator->type.context),
                                                    &(pSource_locator->type.context));

                break;

            default:
                status = XSTATUS_PARAM_ERROR;
        }
    }

    return (status);
}


/*********************************************************************/
/* Function: XMW_LOCATOR_FILE_MakeFromLocator                        */
/*                                                                   */
/* Description: Makes a File XLOCATOR from an XLOCATOR               */
/* both are same or not                                              */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*          IN      First event locator                   */
/*   XLOCATOR_FILE*     OUT     Second event locator                  */
/*********************************************************************/
XSTATUS XMW_LOCATOR_FILE_MakeFromLocator(_in_  const XLOCATOR    *pXloc,
                                        _out_ XLOCATOR_FILE    *pFile)
{
    XSTATUS    status = XSTATUS_OK;

    if (pXloc == NULL
        || pFile == NULL
        || ((pXloc->type.file.tag & 0xF0) != XLOCATOR_TYPE_FILE))
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pFile->tag = pXloc->type.file.tag;
        DvbStrCpy((UBYTE *)pFile->file_name, (UBYTE *)pXloc->type.file.file_name);
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_FILE_IsSame                                 */
/*                                                                   */
/* Description: Gets two file locators and checks whether           */
/* both are same or not                                              */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT*          IN      First File locator               */
/*   XLOCATOR_EVENT*          IN      Second File locator              */
/*   XBOOL*                  OUT     XTRUE if both locators are same  */
/*                                                    XFALSE if not     */
/*********************************************************************/
XSTATUS XMW_LOCATOR_FILE_IsSame (_in_  const XLOCATOR_FILE    *pFirst_locator,
                                _in_  const XLOCATOR_FILE    *pSecond_locator,
                                _out_ XBOOL                *pIs_same)
{

    XSTATUS    status = XSTATUS_OK;


    if (pFirst_locator == NULL
        || pSecond_locator == NULL
        || pIs_same == NULL
        || (pFirst_locator->tag&0xF0) != XLOCATOR_TYPE_FILE
        || (pSecond_locator->tag&0xF0) != XLOCATOR_TYPE_FILE )
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        BOOLEAN IsSameFile;

        DvbStrCmp((UBYTE *)pFirst_locator->file_name ,(UBYTE *)pSecond_locator->file_name,&IsSameFile);
        *pIs_same    = (IsSameFile == TRUE) ? XTRUE : XFALSE;
    }

    return (status);
}


/*********************************************************************/
/* Function: XMW_LOCATOR_FILE_IsLegal                                */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT*          IN      First event locator               */
/*   XLOCATOR_EVENT*          IN      Second event locator              */
/*   XBOOL*                  OUT     XTRUE if both locators are same  */
/*                                                    XFALSE if not     */
/*********************************************************************/
XSTATUS XMW_LOCATOR_FILE_IsLegal( _in_ XLOCATOR_FILE    *pLocator, _out_ XBOOL *pIs_legal)
{

    XSTATUS    status = XSTATUS_OK;

    if (pLocator == NULL || pIs_legal == NULL)
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        *pIs_legal = ((pLocator->tag&0xF0)== XLOCATOR_TYPE_FILE) ? XTRUE : XFALSE;
    }

    return (status);
}


/*********************************************************************/
/* Function: XMW_LOCATOR_MakeFromLocatorDecoder                      */
/*                                                                   */
/* Description: Creates an XLOCATOR from a decoder locator           */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_DECODER*          IN      Decoder locator                 */
/*   XLOCATOR*                  OUT     xlocator made with decoder   */
/*********************************************************************/
XSTATUS XMW_LOCATOR_MakeFromLocatorDecoder(_in_  const XLOCATOR_DECODER *pDecoder,
                                            _out_ XLOCATOR                *pXloc)
{

    XSTATUS status = XSTATUS_OK;

    if (pDecoder == NULL || pXloc == NULL || (pDecoder->tag != XLOCATOR_TYPE_DECODER))
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pXloc->type.decoder.tag            = XLOCATOR_TYPE_DECODER;
        pXloc->type.decoder.decoder_id    = pDecoder->decoder_id;
    }

    return (status);
}



/*********************************************************************/
/* Function: XMW_LOCATOR_DECODER_MakeFromLocator                     */
/*                                                                   */
/* Description: Creates a Decoder locators from a XLOCATOR           */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*              IN      XLOCATOR with Decoder info          */
/*   XLOCATOR_DECODER*      OUT     Decoder locator                  */
/*********************************************************************/
XSTATUS XMW_LOCATOR_DECODER_MakeFromLocator(_in_  const XLOCATOR    *pXloc,
                                            _out_ XLOCATOR_DECODER    *pDecoder)
{
    XSTATUS status = XSTATUS_OK;

    if (pXloc == NULL || pDecoder == NULL || (pXloc->type.decoder.tag != XLOCATOR_TYPE_DECODER))
    {
        status    = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pDecoder->tag = XLOCATOR_TYPE_DECODER;
        pDecoder->decoder_id = pXloc->type.decoder.decoder_id;
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_DECODER_IsSame                              */
/*                                                                   */
/* Description: Gets two decoder locators and checks whether         */
/* both are same or not                                              */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_DECODER*          IN      First decoder locator           */
/*   XLOCATOR_DECODER*          IN      Second decoder locator       */
/*   XBOOL*                  OUT     XTRUE if both locators are same  */
/*                                                    XFALSE if not     */
/*********************************************************************/
XSTATUS XMW_LOCATOR_DECODER_IsSame (_in_  const XLOCATOR_DECODER    *pFirst_locator,
                                    _in_  const XLOCATOR_DECODER    *pSecond_locator,
                                    _out_ XBOOL                        *pIs_same)
{
    XSTATUS status = XSTATUS_OK;

    if (pFirst_locator == NULL || pSecond_locator == NULL || pIs_same == NULL)
    {
        status    = XSTATUS_PARAM_ERROR;
    }
    else
    {
        if ( (pFirst_locator->tag == XLOCATOR_TYPE_DECODER)
            && (pFirst_locator->tag == pSecond_locator->tag)
            && (pFirst_locator->decoder_id == pSecond_locator->decoder_id))
        {
            *pIs_same = XTRUE;
        }
        else
        {
            *pIs_same = XFALSE;
        }
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_DECODER_IsLegal                             */
/*                                                                   */
/* Description: Checks whether the given XLOCATOR is a valid         */
/* XLOCATOR of type Decoder or not                                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_DECODER*      IN      Decoder locator to be verified   */
/*   XBOOL*                  OUT     XTRUE if locator is valid        */
/*                                                    XFALSE if not     */
/*********************************************************************/
XSTATUS XMW_LOCATOR_DECODER_IsLegal( _in_ XLOCATOR_DECODER    *pLocator, _out_ XBOOL *pIs_legal)
{

    XSTATUS status = XSTATUS_OK;

    if (pLocator == NULL || pIs_legal == NULL)
    {
        status     = XSTATUS_PARAM_ERROR;
    }
    else
    {
        *pIs_legal = (pLocator->tag == XLOCATOR_TYPE_DECODER) ? XTRUE : XFALSE;
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_EVENT_IsSame                                */
/*                                                                   */
/* Description: Gets two event locators and checks whether           */
/* both are same or not                                              */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT*          IN      First event locator               */
/*   XLOCATOR_EVENT*          IN      Second event locator              */
/*   XBOOL*                  OUT     XTRUE if both locators are same  */
/*                                                    XFALSE if not     */
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_IsSame (_in_  const XLOCATOR_EVENT    *pFirst_locator,
                                          _in_  const XLOCATOR_EVENT    *pSecond_locator,
                                          _out_ XBOOL                    *pIs_same)
{

    XSTATUS    status = XSTATUS_OK;
    XUCHAR first_tag, second_tag;

    if (pFirst_locator == NULL || pSecond_locator == NULL || pIs_same == NULL)
    {
        status    = XSTATUS_PARAM_ERROR;
    }
    else
    {

        first_tag = pFirst_locator->tag & XLOCATOR_TYPE_EVENT_DVB_SI_VALID;
        second_tag = pSecond_locator->tag & XLOCATOR_TYPE_EVENT_DVB_SI_VALID;

        *pIs_same = XFALSE;

        if(first_tag == second_tag)
        {
            switch(pFirst_locator->tag)
            {
                case XLOCATOR_TYPE_EVENT_DVB_SI_VALID:
                    /* Checking the Event IDs*/
                    if ( (pFirst_locator->event_id[0] != pSecond_locator->event_id[0])
                        || (pFirst_locator->event_id[1] != pSecond_locator->event_id[1]))
                        {
                            break;
                        }
                    /* CAUTION : No Break statement here. Allowed to Continue */

                case XLOCATOR_TYPE_EVENT_DVB_SI:
                case XLOCATOR_TYPE_EVENT_DVB_SI_INVALID:
                    /* Checking the Service Triplet*/
                    if ((pFirst_locator->service_id[0] != pSecond_locator->service_id[0])
                        || (pFirst_locator->service_id[1] != pSecond_locator->service_id[1])
                        || (pFirst_locator->transport_stream_id[0] != pSecond_locator->transport_stream_id[0])
                        || (pFirst_locator->transport_stream_id[1] != pSecond_locator->transport_stream_id[1])
                        || (pFirst_locator->original_network_id[0] != pSecond_locator->original_network_id[0])
                        || (pFirst_locator->original_network_id[1] != pSecond_locator->original_network_id[1]))
                    {
                        *pIs_same = XFALSE;
                    }
                    else
                    {
                        *pIs_same = XTRUE;
                    }
                    break;

                default:
                    break;
            }
        }
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_FILE_Make                                   */
/*                                                                   */
/* Description: Gets the file name and the file open mode            */
/* and make them as a xlocator of type File                          */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XCDATA*          IN      File name and length                     */
/*   XUCHAR          IN      File open mode(see xt_t048.h)             */
/*   XLOCATOR_FILE  OUT     Locator for the file specified             */
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_FILE_Make(_in_  const XCDATA    *file_name,
                                      _in_  XUCHAR            file_open_type,
                                      _out_ XLOCATOR_FILE    *pFile_ref)
{

    XSTATUS    status = XSTATUS_OK;

    if (file_name== NULL || pFile_ref == NULL)
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pFile_ref->tag = (XUCHAR)(XLOCATOR_TYPE_FILE + file_open_type - 1);

        DvbStrCpy((UBYTE*)(pFile_ref->file_name), (UBYTE*)file_name->data);
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_MakeVODEvent                                */
/*                                                                   */
/* Description: Put the data provided into the XLOCATOR format       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   MW_EVENT_REF   IN      Event reference                          */
/*   XLOCATOR*      OUT     LocatorEvent for the dvb event specified.*/
/*********************************************************************/
XSTATUS XMW_LOCATOR_MakeVODEvent(MW_EVENT_REF mw_event_ref,
                              XLOCATOR  *dvb_event_ref)
{
    if(dvb_event_ref == NULL)
    {
        return(XSTATUS_PARAM_ERROR);
    }

/* We need to remove this magic number later when we get new XTV_headers with XLOCATOR_TYPE_IP_VOD*/
    dvb_event_ref->type.event.tag = 0x60;

    dvb_event_ref->type.event.original_network_id[1] = (UBYTE)(mw_event_ref.original_network_id & 0x00FF);
    dvb_event_ref->type.event.original_network_id[0] = (UBYTE)((mw_event_ref.original_network_id & 0xFF00)>>8);
    dvb_event_ref->type.event.transport_stream_id[1] = (UBYTE)(mw_event_ref.transport_stream_id & 0x00FF);;
    dvb_event_ref->type.event.transport_stream_id[0] = (UBYTE)((mw_event_ref.transport_stream_id & 0xFF00)>>8);
    dvb_event_ref->type.event.service_id[1] = (UBYTE)(mw_event_ref.service_id & 0x00FF);
    dvb_event_ref->type.event.service_id[0] = (UBYTE)((mw_event_ref.service_id & 0xFF00)>>8);
    dvb_event_ref->type.event.event_id[1] = (UBYTE)(mw_event_ref.event_id & 0x00FF);;
    dvb_event_ref->type.event.event_id[0] = (UBYTE)((mw_event_ref.event_id & 0xFF00)>>8);

    return XSTATUS_OK;
}

XSTATUS CORE_LOCATOR_EVENT_Make(XBOOL           valid_event_id,
                                MW_EVENT_REF    mw_event_ref,
                                XLOCATOR_EVENT  *dvb_event_ref)
{
    if(dvb_event_ref == NULL)
    {
        return(XSTATUS_PARAM_ERROR);
    }

    if (valid_event_id)
        dvb_event_ref->tag = XLOCATOR_TYPE_EVENT_DVB_SI_VALID;
    else
        dvb_event_ref->tag = XLOCATOR_TYPE_EVENT_DVB_SI_INVALID;

    dvb_event_ref->original_network_id[1] = (UBYTE)(mw_event_ref.original_network_id & 0x00FF);
    dvb_event_ref->original_network_id[0] = (UBYTE)((mw_event_ref.original_network_id & 0xFF00)>>8);
    dvb_event_ref->transport_stream_id[1] = (UBYTE)(mw_event_ref.transport_stream_id & 0x00FF);;
    dvb_event_ref->transport_stream_id[0] = (UBYTE)((mw_event_ref.transport_stream_id & 0xFF00)>>8);
    dvb_event_ref->service_id[1] = (UBYTE)(mw_event_ref.service_id & 0x00FF);;
    dvb_event_ref->service_id[0] = (UBYTE)((mw_event_ref.service_id & 0xFF00)>>8);
    dvb_event_ref->event_id[1] = (UBYTE)(mw_event_ref.event_id & 0x00FF);;
    dvb_event_ref->event_id[0] = (UBYTE)((mw_event_ref.event_id & 0xFF00)>>8);

    return XSTATUS_OK;
}
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES

/*********************************************************************/
/* Function: XMW_LOCATOR_MakeIpProgram                               */
/*                                                                   */
/* Description: Creates an XLOCATOR describing the ip program asset */
/*              based on the data provided.                          */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   MW_IP_PROGRAM_REF      IN   ip program reference in MW format   */
/*   MW_EVENT_REF           IN   ip program locator                  */
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_MakeIpProgram(_in_  MW_IP_PROGRAM_REF    mw_ip_program_ref,
                                          _out_ XLOCATOR         *pIp_program_ref)
{
    if(NULL == pIp_program_ref)
    {
        return XSTATUS_PARAM_ERROR;
    }

    pIp_program_ref->type.ip_program.tag = XLOCATOR_TYPE_IP_PROGRAM;

    return XMW_LOCATOR_IP_PROGRAM_Make(mw_ip_program_ref, &(pIp_program_ref->type.ip_program));
}

/*********************************************************************/
/* Function: XMW_LOCATOR_ReadIpProgram                               */
/*                                                                   */
/* Description: Retrieves the data from the XLOCATOR that describes  */
/*              an ip program.                                       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   MW_IP_PROGRAM_REF      OUT  ip program reference in MW format   */
/*   XLOCATOR               IN   ip program locator                  */
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_ReadIpProgram(_in_  const XLOCATOR  *ip_program_ref,
                                          _out_ MW_IP_PROGRAM_REF *pMw_ip_program_ref)
{
    if((NULL == ip_program_ref) || (NULL == pMw_ip_program_ref) ||
       (pMw_ip_program_ref->tag != XLOCATOR_TYPE_IP_PROGRAM))
    {
        return XSTATUS_PARAM_ERROR;
    }

    return XMW_LOCATOR_IP_PROGRAM_Read(&(ip_program_ref->type.ip_program), pMw_ip_program_ref);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_IP_PROGRAM_Make                             */
/*                                                                   */
/* Description: Creates an XLOCATOR_IP_PROGRAM describing the ip     */
/*              program from the data provided                       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   MW_IP_PROGRAM_REF      IN    ip program reference in MW format  */
/*   XLOCATOR_IP_PROGRAM    OUT   ip program locator                 */
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_Make(_in_  MW_IP_PROGRAM_REF     mw_ip_program_ref,
                                            _out_ XLOCATOR_IP_PROGRAM    *pIp_program_ref)
{
    XSTATUS status = XSTATUS_OK;
    int     length = 0;
    STATUS  mw_status;

    if(NULL == pIp_program_ref)
    {
        return XSTATUS_ERROR;
    }

    pIp_program_ref->tag = mw_ip_program_ref.tag;

    switch (mw_ip_program_ref.tag)
    {
        case XLOCATOR_TYPE_IP_PROGRAM_ID:
            pIp_program_ref->data.ip_program_id.catalogue_id[1] = (UBYTE)(mw_ip_program_ref.data.ip_program_id.catalogue_id & 0x00FF);
            pIp_program_ref->data.ip_program_id.catalogue_id[0] = (UBYTE)((mw_ip_program_ref.data.ip_program_id.catalogue_id & 0xFF00) >> 8);

            pIp_program_ref->data.ip_program_id.programme_id[3] = (UBYTE)(mw_ip_program_ref.data.ip_program_id.programme_id & 0x000000FF);
            pIp_program_ref->data.ip_program_id.programme_id[2] = (UBYTE)((mw_ip_program_ref.data.ip_program_id.programme_id & 0x0000FF00) >> 8);
            pIp_program_ref->data.ip_program_id.programme_id[1] = (UBYTE)((mw_ip_program_ref.data.ip_program_id.programme_id & 0x00FF0000) >> 16);
            pIp_program_ref->data.ip_program_id.programme_id[0] = (UBYTE)((mw_ip_program_ref.data.ip_program_id.programme_id & 0xFF000000) >> 24);

            pIp_program_ref->data.ip_program_id.group_programme_id[3] = (UBYTE)(mw_ip_program_ref.data.ip_program_id.group_programme_id & 0x000000FF);
            pIp_program_ref->data.ip_program_id.group_programme_id[2] = (UBYTE)((mw_ip_program_ref.data.ip_program_id.group_programme_id & 0x0000FF00) >> 8);
            pIp_program_ref->data.ip_program_id.group_programme_id[1] = (UBYTE)((mw_ip_program_ref.data.ip_program_id.group_programme_id & 0x00FF0000) >> 16);
            pIp_program_ref->data.ip_program_id.group_programme_id[0] = (UBYTE)((mw_ip_program_ref.data.ip_program_id.group_programme_id & 0xFF000000) >> 24);

            break;

        case XLOCATOR_TYPE_IP_PROGRAM_URI:
            mw_status = DvbStrLen((const UBYTE *) mw_ip_program_ref.data.uri, (USHORT *)&length);

            if(OK == mw_status)
            {
                if(length <= MAX_URI_LEN)
                {
                    DvbStrnCpy((UBYTE *)(pIp_program_ref->data.uri), (const UBYTE *)mw_ip_program_ref.data.uri, length);

                    /* Check whether NULL has to be inserted */
                }
                else
                {
                    status = XSTATUS_PARAM_ERROR;
                }
            }
            else
            {
                status = XSTATUS_PARAM_ERROR;
            }
            break;
        default:
            status = XSTATUS_PARAM_ERROR;
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_IP_PROGRAM_Read                             */
/*                                                                   */
/* Description: Retrieves the data from the #XLOCATOR_IP_PROGRAM     */
/*              that describes an ip program.                        */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   MW_IP_PROGRAM_REF      OUT  ip program reference in MW format   */
/*   XLOCATOR_IP_PROGRAM    IN   ip program locator                  */
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_Read(_in_  const XLOCATOR_IP_PROGRAM  *pIp_program_ref,
                                            _out_ MW_IP_PROGRAM_REF  *pMw_ip_program_ref)
{
    XSTATUS status = XSTATUS_OK;
    STATUS mw_status;
    USHORT length;

    if(NULL == pMw_ip_program_ref)
        return XSTATUS_ERROR;

    pMw_ip_program_ref->tag = pIp_program_ref->tag;

    switch (pIp_program_ref->tag)
    {
        case XLOCATOR_TYPE_IP_PROGRAM_ID:
            pMw_ip_program_ref->data.ip_program_id.catalogue_id = ((pIp_program_ref->data.ip_program_id.catalogue_id[0] << 8) & 0xFF00);
            pMw_ip_program_ref->data.ip_program_id.catalogue_id |= pIp_program_ref->data.ip_program_id.catalogue_id[1];

            pMw_ip_program_ref->data.ip_program_id.group_programme_id = ((pIp_program_ref->data.ip_program_id.group_programme_id[0] << 24) & 0xFF000000);
            pMw_ip_program_ref->data.ip_program_id.group_programme_id |= ((pIp_program_ref->data.ip_program_id.group_programme_id[1] << 16) & 0x00FF0000);
            pMw_ip_program_ref->data.ip_program_id.group_programme_id |= ((pIp_program_ref->data.ip_program_id.group_programme_id[2] << 8) & 0x0000FF00);
            pMw_ip_program_ref->data.ip_program_id.group_programme_id |= pIp_program_ref->data.ip_program_id.group_programme_id[3];

            pMw_ip_program_ref->data.ip_program_id.programme_id = ((pIp_program_ref->data.ip_program_id.programme_id[0] << 24) & 0xFF000000);
            pMw_ip_program_ref->data.ip_program_id.programme_id |= ((pIp_program_ref->data.ip_program_id.programme_id[1] << 16) & 0x00FF0000);
            pMw_ip_program_ref->data.ip_program_id.programme_id |= ((pIp_program_ref->data.ip_program_id.programme_id[2] << 8) & 0x0000FF00);
            pMw_ip_program_ref->data.ip_program_id.programme_id |= pIp_program_ref->data.ip_program_id.programme_id[3];

            break;
        case XLOCATOR_TYPE_IP_PROGRAM_URI:
            mw_status = DvbStrLen((const UBYTE *)pIp_program_ref->data.uri, &length);

            if(OK == mw_status)
            {
                if(length <= MAX_URI_LEN)
                {
                    DvbStrnCpy((UBYTE*)pMw_ip_program_ref->data.uri, (const UBYTE *)(pIp_program_ref->data.uri), length);

                }
                else
                {
                    /* The Xlocator is corrupted */
                    status = XSTATUS_ERROR;
                }
            }
            break;
        default:
            status = XSTATUS_PARAM_ERROR;
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_MakeFromLocatorIpProgram                    */
/*                                                                   */
/* Description: Creates an XLOCATOR from an XLOCATOR_IP_PROGRAM.     */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_IP_PROGRAM    IN  ip program locator in XLOCATOR format*/
/*   XLOCATOR               OUT   ip program locator in XLOCATOR format*/
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_MakeFromLocatorIpProgram(_in_  const XLOCATOR_IP_PROGRAM *pIp_program,
                                                     _out_ XLOCATOR            *pIp_program_ref)
{
    if(NULL == pIp_program_ref)
    {
        return XSTATUS_PARAM_ERROR;
    }

    pIp_program_ref->type.ip_program.tag = XLOCATOR_TYPE_IP_PROGRAM;

    return XMW_LOCATOR_IP_PROGRAM_Copy(&pIp_program_ref->type.ip_program, pIp_program);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_IP_PROGRAM_MakeFromLocator                  */
/*                                                                   */
/* Description: Creates an XLOCATOR_IP_PROGRAM from an XLOCATOR      */
/*              that contains an ip program locator.                 */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_IP_PROGRAM    OUT  ip program locator in XLOCATOR format*/
/*   XLOCATOR               IN   ip program locator in XLOCATOR format*/
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_MakeFromLocator(_in_  const XLOCATOR     *pIp_program,
                                                       _out_ XLOCATOR_IP_PROGRAM  *pIp_program_ref)
{
    return XMW_LOCATOR_IP_PROGRAM_Copy(pIp_program_ref, &pIp_program->type.ip_program);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_IP_PROGRAM_IsSame                           */
/*                                                                   */
/* Description: Gets two IP program locators and checks whether      */
/*              both are same or not                                 */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_EVENT*        IN      First IP Program locator         */
/*   XLOCATOR_EVENT*        IN      Second IP Program locator        */
/*   XBOOL*                 OUT     XTRUE if both locators are same  */
/*                                                  XFALSE if not    */
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_IsSame (_in_  const XLOCATOR_IP_PROGRAM  *pFirst_ip_program,
                                               _in_  const XLOCATOR_IP_PROGRAM  *pSecond_ip_program,
                                               _out_ XBOOL          *pIs_same)
{
    XSTATUS status = XSTATUS_OK;
    *pIs_same = XFALSE;

    if((NULL == pFirst_ip_program) ||
       (NULL == pSecond_ip_program) ||
       (NULL == pIs_same))
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        switch (pFirst_ip_program->tag)
        {
            case XLOCATOR_TYPE_IP_PROGRAM_URI:
                if(pFirst_ip_program->tag == pSecond_ip_program->tag)
                {
                    DvbStrCmp((const UBYTE*)pFirst_ip_program->data.uri, (const UBYTE*)pSecond_ip_program->data.uri, (BOOLEAN *)&pIs_same);
                }
                break;
            case XLOCATOR_TYPE_IP_PROGRAM_ID:
                if ((pFirst_ip_program->tag == pSecond_ip_program->tag) &&
                    (pFirst_ip_program->data.ip_program_id.programme_id[0]       == pSecond_ip_program->data.ip_program_id.programme_id[0]) &&
                    (pFirst_ip_program->data.ip_program_id.programme_id[1]       == pSecond_ip_program->data.ip_program_id.programme_id[1]) &&
                    (pFirst_ip_program->data.ip_program_id.programme_id[2]       == pSecond_ip_program->data.ip_program_id.programme_id[2]) &&
                    (pFirst_ip_program->data.ip_program_id.programme_id[3]       == pSecond_ip_program->data.ip_program_id.programme_id[3]) )
                {
                    *pIs_same = XTRUE;
                }
                break;
            default:
                status = XSTATUS_PARAM_ERROR;
        }
    }
    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_IP_PROGRAM_IsLegal                          */
/*                                                                   */
/* Description: Checks whether a given ip program locator is a       */
/*              legal ip program locator.                            */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_IP_PROGRAM*   IN      IP Program locator               */
/*   XBOOL*                 OUT     XTRUE if locators is legal      */
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_IsLegal(_in_ const XLOCATOR_IP_PROGRAM    *pIp_program_locator,
                                               _out_ XBOOL *pIs_legal)
{
    XUSHORT catalogue_id = IP_PROGRAM_CATALOGUE_ID_ILLEGAL;
    XUSHORT group_programme_id = GROUP_PROGRAMME_ID_ILLEGAL;
    XUSHORT programme_id = IP_PROGRAM_PROGRAMME_ID_ILLEGAL;
    USHORT length;

    if((NULL == pIp_program_locator) || (NULL == pIs_legal))
    {
        return XSTATUS_ERROR;
    }

    *pIs_legal = XFALSE;

    if (pIp_program_locator->tag == XLOCATOR_TYPE_IP_PROGRAM_ID)
    {
        catalogue_id = ((pIp_program_locator->data.ip_program_id.catalogue_id[0] << 8) & 0xFF00);
        catalogue_id |= pIp_program_locator->data.ip_program_id.catalogue_id[1];

        group_programme_id = ((pIp_program_locator->data.ip_program_id.group_programme_id[0] << 24) & 0xFF000000);
        group_programme_id |= ((pIp_program_locator->data.ip_program_id.group_programme_id[1] << 16) & 0x00FF0000);
        group_programme_id |= ((pIp_program_locator->data.ip_program_id.group_programme_id[2] << 8) & 0x0000FF00);
        group_programme_id |= pIp_program_locator->data.ip_program_id.group_programme_id[3];

        programme_id = ((pIp_program_locator->data.ip_program_id.programme_id[0] << 24) & 0xFF000000);
        programme_id |= ((pIp_program_locator->data.ip_program_id.programme_id[1] << 16) & 0x00FF0000);
        programme_id |= ((pIp_program_locator->data.ip_program_id.programme_id[2] << 8) & 0x0000FF00);
        programme_id |= pIp_program_locator->data.ip_program_id.programme_id[3];

        if( (catalogue_id > (XSHORT)IP_PROGRAM_CATALOGUE_ID_ILLEGAL) &&
            (group_programme_id > (XSHORT)GROUP_PROGRAMME_ID_ILLEGAL) &&
            (programme_id > (XSHORT)IP_PROGRAM_PROGRAMME_ID_ILLEGAL) )
        {
            *pIs_legal = XTRUE;
        }
    }
    else if ( (pIp_program_locator->tag == XLOCATOR_TYPE_IP_PROGRAM_URI) &&
        (OK == DvbStrLen((const UBYTE*)pIp_program_locator->data.uri, &length)) &&
        (length <= MAX_URI_LEN))
    {
        *pIs_legal = XTRUE;
    }

    return XSTATUS_OK;
}

/*********************************************************************/
/* Function: XMW_LOCATOR_IP_PROGRAM_Copy                                   */
/*                                                                   */
/* Description: Copies one ip program locator to another.            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_IP_PROGRAM*         OUT     Duplicated IP program locator */
/*   XLOCATOR_IP_PROGRAM*         IN      source IP program locator  */
/*********************************************************************/
PUBFUNC XSTATUS XMW_LOCATOR_IP_PROGRAM_Copy (_out_ XLOCATOR_IP_PROGRAM        *pDest_locator,
                                             _in_  const XLOCATOR_IP_PROGRAM  *pSource_locator)
{
    if ((NULL == pDest_locator) ||
        (NULL == pSource_locator) ||
        (pSource_locator->tag != XLOCATOR_TYPE_IP_PROGRAM_ID && pSource_locator->tag != XLOCATOR_TYPE_IP_PROGRAM_URI))
    {
        return XSTATUS_PARAM_ERROR;
    }

    memcpy(pDest_locator, pSource_locator, sizeof(XLOCATOR_IP_PROGRAM));

    return XSTATUS_OK;
}

#endif /* XTVSER_SUPPORT_OLD_IP_NAMES */

#ifndef RCM_CUNIT_TESTS
PUBFUNC XSTATUS XMW_LOCATOR_IsSameTransportStream (_in_ const XLOCATOR_EVENT *locator1, 
                                                   _in_ const XLOCATOR_EVENT *locator2, 
                                                   _out_ XBOOL *isSame)
{	
#ifdef RCM_TESTS
	*isSame = isSameTransportStream;
	return X_OK;
#else
	/* TBD */
	//XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsSameTransportStream)
	//XDEBUG_ASSERT_ZERO("Not supported yet");
	return(0);
#endif
}
#endif



PUBFUNC void GMS_LOCATOR_SetIsSameTransportStream(XBOOL isSame)
{
	isSameTransportStream = isSame;
}


/*****************************************************************************/
/********************* dvb strng functions (strfobj.c) ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC STATUS DvbStrLen(const UBYTE *string, USHORT *length)
{
    USHORT i = 0;

	if (*string == DVB_UNICODE_PRE)
	{
		++i;  /* Get past the DVB prefix */
		while (string[i] != 0x00 || string[i+1] != 0x00)
		{
			i+=2;
		}
		*length = i + 2; /* including the NULL */
	}
	else
    {
		while ( string[i] != 0x00)
		{
			++i;
		}
		*length = i + 1; /* including the NULL */
	}
    return OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC STATUS DvbStrCpy(UBYTE *dest, const UBYTE *src)
{
    USHORT i = 0;
    STATUS result;

    result = DvbStrLen(src, &i);
    if (result==OK)
    {
        memcpy(dest, src, i);
    }
    return(result);
}

/*---------------------------------------------------------------------------*/
PRVFUNC STATUS DvbStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    USHORT NumBytes = 0;
    UBYTE NullBytes=1;
    STATUS result;

    if (*src == DVB_UNICODE_PRE)
    {
        NullBytes = 2;
    }

    result = DvbStrLen(src, &NumBytes);

    if (result==OK)
    {
        if (NumBytes <= count)
        {
            memcpy(dest, src, NumBytes);
        } 
        else 
        {
            memcpy(dest, src, count);
            memset((dest + count - NullBytes), 0, NullBytes);
            result = NOT_OK; 
        }
    }
    return(result);
}

/*---------------------------------------------------------------------------*/
PRVFUNC STATUS DvbStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same)
{
    USHORT str1Len;
    USHORT str2Len;
    USHORT i;
    STATUS result;

    result = DvbStrLen(string1, &str1Len);
    result |= DvbStrLen(string2, &str2Len);

    if (result==OK)
    {
        if (str1Len == str2Len)
        {
            *same = TRUE;
            for (i=0; i<str1Len; ++i)
            {
                if (string1[i] != string2[i])
                {
                    *same = FALSE;
                    break;
                }
            }
        } 
        else 
        {
            *same = FALSE;
        }
    }
    else 
    {
        *same = FALSE;
    }

    return(result);
}




/*********************************************************************/
/* Function: XMW_LOCATOR_CONTEXT_Copy                                */
/*                                                                   */
/* Description: Duplicates a decoder locator                         */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_DECODER*          OUT    Duplicated Context  locator     */
/*   XLOCATOR_DECODER*          IN     Source Context locator        */
/*********************************************************************/
XSTATUS XMW_LOCATOR_CONTEXT_Copy(_out_ XLOCATOR_CONTEXT            *pDest_locator,
                                 _in_  const XLOCATOR_CONTEXT    *pSource_locator)
{

    XSTATUS status = XSTATUS_OK;

    if (pDest_locator == NULL || pSource_locator == NULL || (pSource_locator->tag != XLOCATOR_TYPE_CONTEXT))
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pDest_locator->tag        = pSource_locator->tag;
        pDest_locator->context_id = pSource_locator->context_id;
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_CONTEXT_MakeFromLocator                     */
/*                                                                   */
/* Description: Creates a Decoder locators from a XLOCATOR           */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*              IN      XLOCATOR with Decoder info          */
/*   XLOCATOR_DECODER*      OUT     Context locator                  */
/*********************************************************************/
XSTATUS XMW_LOCATOR_CONTEXT_MakeFromLocator(_in_  const XLOCATOR    *pXloc,
                                            _out_ XLOCATOR_CONTEXT  *pContext)
{
    XSTATUS status = XSTATUS_OK;

    if (pXloc == NULL || pContext == NULL || (pXloc->type.context.tag != XLOCATOR_TYPE_CONTEXT))
    {
        status    = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pContext->tag = XLOCATOR_TYPE_CONTEXT;
        pContext->context_id = pXloc->type.context.context_id;
    }

    return (status);
}

/*********************************************************************/
/* Function: XMW_LOCATOR_CONTEXT_Make                                */
/*                                                                   */
/* Description: creates a new Context locator from the inputs        */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XULONG                  IN      Context Id                          */
/*   XLOCATOR_CONTEXT*      OUT     Context locator for the given id */
/*********************************************************************/
XSTATUS XMW_LOCATOR_CONTEXT_Make(_in_ const XULONG        context_id,
                                _out_ XLOCATOR_CONTEXT    *pContext_locator)
{
    XSTATUS status = XSTATUS_OK;

    if (pContext_locator == NULL)
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pContext_locator->tag            = XLOCATOR_TYPE_CONTEXT;
        pContext_locator->context_id     = context_id;
    }

    return (status);
}
/*********************************************************************/
/* Function: XMW_LOCATOR_MakeFromLocatorContext                      */
/*                                                                   */
/* Description: Creates an XLOCATOR from a context locator           */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR_CONTEXT*          IN      Context locator                 */
/*   XLOCATOR*                  OUT     xlocator made with decoder   */
/*********************************************************************/
XSTATUS XMW_LOCATOR_MakeFromLocatorContext(_in_  const XLOCATOR_CONTEXT   *pContext,
                                            _out_ XLOCATOR                *pXloc)
{

    XSTATUS status = XSTATUS_OK;

    if (pContext == NULL || pXloc == NULL || (pContext->tag != XLOCATOR_TYPE_CONTEXT))
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        pXloc->type.context.tag            = XLOCATOR_TYPE_CONTEXT;
        pXloc->type.context.context_id    = pContext->context_id;
    }

    return (status);
}
/*********************************************************************/
/* Function: XMW_LOCATOR_ReadContext                                 */
/*                                                                   */
/* Description: Get the data from the XLOCATOR structure.            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XLOCATOR*      IN      Context Locator to be interpreted.       */
/*   XULONG*     OUT        Context identifier.                         */
/*********************************************************************/
XSTATUS XMW_LOCATOR_ReadContext( const XLOCATOR *context_locator,
                                       XULONG   *context_id)
{
    if ((context_id == NULL) || (context_locator == NULL)
        || (context_locator->type.context.tag != XLOCATOR_TYPE_CONTEXT))
    {
        return(XSTATUS_PARAM_ERROR);
    }

    *context_id = context_locator->type.context.context_id;
    return(XSTATUS_OK);
}


