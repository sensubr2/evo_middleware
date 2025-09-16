/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
#include "xt_t048.h"
#include "xpvr_test_mw_simulation.h"

#define XLOCATOR_TAG(pXlocator) (pXlocator)->type.file.tag
#define XLOCATOR_TAG_NULL       11

extern XBOOL startRecord;


PUBFUNC XSTATUS XMW_DisableXsiRetune(_in_ XBOOL disable){
	return 0;
}



/** @brief Activate idle tuning mode,i.e., tuner will tune to a certain service when idle.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

  	@Called_By XTV PVR Services
*/
XSTATUS XMW_ActivateIdleTuningMode (void){
	return 0;
}




/** @brief Gets info about the STB capabilities.
    @param[out] pPlatform_info  Pointer to the returned platform info
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_GetPlatformInfo (_out_ XPLATFORM_INFO *pPlatform_info)
{
	return 0;
}

/** @brief Sets the status of a front pannel LED.
    @param[in] request   The parameters for the LED request
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LED_Request(_in_ XLED_REQUEST	request)
{
	return 0;
}
/** @brief Copies one locator to another.
    @param[out] pDest_locator Destination locator
    @param[in] pSource_locator Source locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_EVENT_Copy(), XMW_LOCATOR_FILE_Copy(), XMW_LOCATOR_DECODER_Copy()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_Copy (_out_ 	XLOCATOR				*pDest_locator/* \XRPC OUT */,
				_in_ const 	XLOCATOR				*pSource_locator/* \XRPC IN */)
{

    	XSTATUS status = XSTATUS_OK;

    switch (pSource_locator->locator_type)
    {
	case XLOCATOR_TYPE_UNSPECIFIED:
            break;

        case XLOCATOR_TYPE_DECODER:
			pDest_locator->locator_type = XLOCATOR_TYPE_DECODER;
			pDest_locator->type.decoder.tag = XLOCATOR_TAG_DECODER;
			pDest_locator->type.decoder.decoder_id = 0;
			break;

        default:
            status = XSTATUS_PARAM_ERROR;
    }

    return (status);
}
/** @brief Checks if two event locators are the same.
    @param[in] pFirst_locator   First locator
    @param[in] pSecond_locator   Second locator
    @param[out] pIs_same   XTRUE if both locators are the same, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsSame(), XMW_LOCATOR_IsSameService()

    @Called_By XTV PVR Services
*/
#if 0
XSTATUS XMW_LOCATOR_EVENT_IsSame (
							_in_ const 	XLOCATOR_EVENT				*pFirst_locator/* \XRPC IN */,
							_in_ const 	XLOCATOR_EVENT				*pSecond_locator/* \XRPC IN */,
							_out_ XBOOL					*pIs_same/* \XRPC OUT */)
{
	return 0;
}
#endif
/** @brief Creates an #XLOCATOR_EVENT describing the event or the service from the data
 				provided.
    @param[in] valid_event_id   Identifies if the event_id parameter is valid:\n
							XTRUE		The event_id is valid (i.e., the locator refers to a specific event)\n
							XFALSE		The event_id is not valid (i.e., the locator refers to a service).
    @param[in] mw_event_ref   Event reference in MW format
    @param[out] pEvent_ref   Event locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_EVENT_Read(), XMW_LOCATOR_MakeEvent()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_EVENT_Make(_in_ XBOOL           	valid_event_id,
                               _in_ MW_EVENT_REF  	mw_event_ref,
                               _out_ XLOCATOR_EVENT  	*pEvent_ref/* \XRPC OUT */)
{
	return 0;
}
/** @brief Creates an #XLOCATOR_EVENT from an #XLOCATOR that contains an event locator.
    @param[in] event   Locator in #XLOCATOR format
    @param[out] pEvent_ref   Event locator in #XLOCATOR_EVENT format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeFromLocatorEvent_External(), XMW_LOCATOR_MakeFromLocatorEvent()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_EVENT_MakeFromLocator(_in_ const XLOCATOR *event/* \XRPC IN */,
                                         _out_ XLOCATOR_EVENT        *pEvent_ref/* \XRPC OUT */)
{
	return 0;
}
/** @brief Creates an #XLOCATOR_FILE describing the file from the data
 				provided.
    @param[in] file_name   Name of the file
    @param[in] file_open_type   File open mode (for example, #XFILE_OPEN_MODE_LINEAR_APPEND)
    @param[out] pFile_ref   Locator for the specified file
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeFile(), XMW_LOCATOR_FILE_Read()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_FILE_Make(_in_ const XCDATA      *file_name/* \XRPC IN */,
                                    _in_ XUCHAR      file_open_type,
                                    _out_ XLOCATOR_FILE    *pFile_ref/* \XRPC OUT */)
{
	return 0;
}
/** @brief Gets the type of the specified #XLOCATOR.
    @param[in] pLocator   The locator whose type is requested
    @param[out] pLocator_type   The type of the locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_GetType(_in_ const XLOCATOR    *pLocator                       /* \XRPC IN */ ,
                                  _out_ XUCHAR      *pLocator_type                /* \XRPC OUT */ )
{
	return 0;
}

/** @brief Check if both event locators refer to same service.
    @param[in] pFirst_locator   First locator
    @param[in] pSecond_locator   Second locator
    @param[out] pIs_same_service   XTRUE if both locators refer to the same service, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_IsSame(), XMW_LOCATOR_EVENT_IsSame(), XMW_LOCATOR_IsSameTransportStream()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_IsSameService (
							_in_ const 	XLOCATOR_EVENT	*pFirst_locator/* \XRPC IN */,
							_in_ const 	XLOCATOR_EVENT	*pSecond_locator/* \XRPC IN */,
							_out_ XBOOL			*pIs_same_service/* \XRPC OUT */)
{

	return 0;
}
/** @brief Creates an #XLOCATOR describing the decoder from the data
 				provided.
    @param[in] decoder_id   Identifier of a decoder; 0 for the default decoder (if one exists in the system)
    @param[out] pDecoder_locator   The decoder's locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_ReadDecoder(), XMW_LOCATOR_DECODER_Make()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeDecoder(_in_ const XULONG     decoder_id,
                                       _out_ XLOCATOR    *pDecoder_locator/* \XRPC OUT */)
{
	return 0;
}
/** @brief Creates an #XLOCATOR describing the file from the data provided.
    @param[in] file_name   Name of the file
    @param[in] file_open_type   File open mode (for example, #XFILE_OPEN_MODE_LINEAR_APPEND)
    @param[out] pFile_ref   Locator for the specified file
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_ReadFile(), XMW_LOCATOR_FILE_Make()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_MakeFile(_in_ const XCDATA      *file_name/* \XRPC IN */,
                                    _in_ XUCHAR      file_open_type,
                                    _out_ XLOCATOR    *pFile_ref/* \XRPC OUT */)
{
	XLOCATOR_FILE file_locator;
	file_locator = pFile_ref->type.file;
//	file_locator.file_name = "my file";
	file_locator.tag = 'f';
	return 0;
}
/** @brief Creates an #XLOCATOR from an #XLOCATOR_EVENT.
    @param[in] event   Event locator in #XLOCATOR_EVENT format
    @param[out] pEvent_ref   Event locator in #XLOCATOR format
 	@return Pointer to pEvent_ref
    @see XMW_LOCATOR_MakeFromLocatorEvent_External(), XMW_LOCATOR_EVENT_MakeFromLocator()


 	This function can be used only by native level clients, since it returns a pointer to
	the event_ref.
    @Called_By XTV PVR Services
*/
XLOCATOR* XMW_LOCATOR_MakeFromLocatorEvent(_in_ const XLOCATOR_EVENT *event/* \XRPC IN */,
                                                 _out_ XLOCATOR       *pEvent_ref/* \XRPC OUT */)
{
	return 0;
}
/** @brief Generates a null locator.
    @param[out] pNull_locator   A null locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/



XSTATUS XMW_LOCATOR_MakeNull( _out_ XLOCATOR    *pNull_locator/* \XRPC OUT */)
{
	return 0;
	}



















/** @brief Retrieves the data from the #XLOCATOR that describes a decoder.
    @param[in] decoder_locator   The decoder's locator
    @param[out] pDecoder_id   Identifier of a decoder; 0 for the default decoder (if one exists in the system)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeDecoder(), XMW_LOCATOR_DECODER_Read()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_ReadDecoder(_in_ const XLOCATOR *decoder_locator/* \XRPC IN */,
                                       _out_ XULONG    *pDecoder_id/* \XRPC OUT */)
{
	return 0;






}
/** @brief Retrieves the data from the #XLOCATOR that describes an event
 				or a service.
    @param[in] event_ref   event locator
    @param[out] pValid_event_id   Identifies if the event_id parameter is valid:\n
							XTRUE		The event_id is valid (i.e. the locator refers to a specific event)\n
							XFALSE		The event_id is not valid (i.e. the locator refers to a service).
    @param[out] pMw_event_ref   Event reference in MW format
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_LOCATOR_MakeEvent(), XMW_LOCATOR_EVENT_Read()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_LOCATOR_ReadEvent(_in_ const XLOCATOR  		*event_ref/* \XRPC IN */,
                                    _out_ XBOOL     		*pValid_event_id/* \XRPC OUT */,
                              		_out_ MW_EVENT_REF  	*pMw_event_ref/* \XRPC OUT */)
{
	return 0;







}

/** @brief  get   'src_locator' frontend type from middleware
    @param[out] frontend_type: as defined in enum "XFRONTEND_TYPE"
    @param[in] src_locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @Called_By XTV PVR Services
*/


XSTATUS XMW_LOCATOR_GetFrontEndType (_in_ const XLOCATOR   *src_locator/* \XRPC IN */, _out_ XFRONTEND_TYPE *frontend_type/* \XRPC OUT */)
{
	extern XBOOL isHttpFrontend;

	if(isHttpFrontend == XTRUE)
	{
		*frontend_type = XHTTP_FRONTEND;
		return 0;
	}
	else
	{
		*frontend_type = XINVALID_FRONTEND;
		return 0;
	}
}


/** @brief Cuts a part of a program.
    @param[in] pFile  The file locator
    @param[in] from_where   Where the cut position is relative to
    @param[in] cut_position   The cut position (in milliseconds)
    @param[out] pReal_cut_position   The duration of the cut program (in milliseconds)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_PROGRAM_CutAndSave()

	Currently, cut can be made only from the beginning of the program. Cutting from
 	the end can only be made on the whole program.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_Cut (_in_ const XLOCATOR_FILE					*pFile             /* \XRPC IN */ ,
						 _in_ XPOSITION_OFFSET 				from_where,
						 _in_ XDURATION						cut_position,
						 _out_ XDURATION						*pReal_cut_position    /* \XRPC OUT */ )
{
	return 0;
}
/** @brief Cuts a part of a program and saves it as another program.
    @param[in] pFile   Locator of the file to be cut
    @param[in] pSave_file   Locator of the file it is to be saved to.
    @param[in] from_where   Where the cut position is relative to
    @param[in] cut_position   The cut position (in milliseconds)
    @param[out] pReal_cut_position   The offset position from BOF, where the file was actually cut (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_PROGRAM_Cut()

	Currently, cut can be made only from the beginning of the program. Cutting from
 	the end can only be made on the whole program, and it is equivalent to renaming the program.
    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_CutAndSave (
				   _in_ const XLOCATOR_FILE					*pFile                    /* \XRPC IN */ ,
				   _in_ const XLOCATOR_FILE					*pSave_file               /* \XRPC IN */ ,
					_in_ XPOSITION_OFFSET 				from_where,
					_in_ XDURATION						cut_position,
					_out_ XDURATION						*pReal_cut_position           /* \XRPC OUT */ )
{
	return 0;
}
/** @brief Deletes a program from the disk.
    @param[in] pFile   The file locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_Delete (_in_ const XLOCATOR_FILE *pFile                             /* \XRPC IN */ )
{
	return 0;
}
/** @brief Gets the duration of a program on the disk.
    @param[in] pFile   The file locator
    @param[out] pDuration   The duration of the program (in milliseconds)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see	 XMW_PROGRAM_GetSize(), XMW_CONN_GetDuration(), XMW_PROGRAM_IsExist(), \ref time_offsets_file

    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_GetDuration (_in_ const XLOCATOR_FILE *pFile                        /* \XRPC IN */ ,
                             	_out_ XDURATION		*pDuration                          /* \XRPC OUT */)
{

	return 0;
}
/** @brief Gets the size of a program on the disk.
    @param[in] pFile   The file locator
    @param[out] pSize   Length of the program (in kilobytes)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see	 XMW_PROGRAM_GetDuration(), XMW_PROGRAM_IsExist()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_GetSize (_in_ const XLOCATOR_FILE *pFile                            /* \XRPC IN */ ,
                             _out_ XULONG *pSize                                        /* \XRPC OUT */)
{
	return 0;
}
/** @brief Gets whether a program exists on the disk.
    @param[in] pFile the file locator
    @param[out] pIs_exist XTRUE if program exists on the disk
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see		XMW_PROGRAM_GetSize(), XMW_PROGRAM_GetDuration()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_PROGRAM_IsExist (_in_ const XLOCATOR_FILE *pFile     /* \XRPC IN */,
                             _out_ XBOOL *pIs_exist                   /* \XRPC OUT */)
{
	return 0;
}

/*===========================================================================*/

/*!<
  \Description: get the streaming position on this connection. This is same as XMW_CONN_GetPosition() Except offset_type
  \Parameters:
      \- connection : connection
      \- request_tag : tag identifying the request, to be used when returning the response in a notification
     \- offset_type: offset type from where position is required.
      \- position_milli : current position relative to the offset type requested in milliseconds.
         Zero if status == XSTATUS_ASYNCHRONOUS
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        other XSTATUS value if error occured
\*===========================================================================*/

XSTATUS XMW_CONN_GetPositionEx(_in_ XCONNECTION xconnection,
                                                _in_ XULONG request_tag,
                                                _in_ XPOSITION_OFFSET offset_type,
                                                _out_ XDURATION *position_milli)
 {

	  return 0;
 }

