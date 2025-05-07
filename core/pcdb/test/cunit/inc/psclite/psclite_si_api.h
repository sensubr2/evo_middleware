/****************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*****************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*****************************************************************************
*                                                                             *
*  Project Name        :  PSC Lite                                            *
*  Task/Module Name    :                                                      *
*  File Name           :  psclite_si_api.h                                    *
*  Author              :  Ravikumara Siddappa                                 *
*  Originated          :  21/01/2014                                          *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#ifndef _PSCLITE_SI_API_H_
#define _PSCLITE_SI_API_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#ifdef FEATURE_LIVE_DB_SUPPORT

/*===========================================================================*/
/** @brief Retrieves a numeric property for the specified program from core.
    @param[in] cat_handle    The handle for the catalog. {HANDLE}
    @param[in] evt_ref   Event reference of the program.
    @param[in] prop_num      The property to get.
    @param[out] p_val         The value of the given property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @note The size of the memory referred to by *p_val should be the same as the actual size of the property. For example, if the property
    is of size #XUSHORT, then the pVal should actually point to an #XUSHORT variable and not to an #XULONG variable.
*/
/*===========================================================================*/
XSTATUS PCATALOG_GetSIPropNumber(_in_ XCATHANDLE cat_handle, _in_ DVB_EVENT_REF *evt_ref,
                    _in_ XCATALOG_PROP prop_num, _out_ XULONG *p_val);

/*===========================================================================*/
/** @brief Retrieves a data property for the specified program from core.
    @param[in] cat_handle    The handle for the catalog   {HANDLE}
    @param[in] evt_ref   Event reference of the program
    @param[in] prop_num      The property to get.
    @param[in,out] p_data     The current data for that property.
             The length field of the XDATA* parameter that is passed
             in by the caller is the available space for data as
             allocated by the caller and should not exceed the maximum
             length of the property. The value returned is the maximum length
             of the property and not the length of the actual content.
            PCATALOG is responsible for not using more than the available
            space as specified by that field.
                  NOTE: Currently supported data properites are
                  E_XCATALOG_PROP_EPG_PRIVATE_DATA ,E_XCATALOG_PROP_OPPV_OPCODE
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
/*===========================================================================*/
XSTATUS PCATALOG_GetSIPropData(_in_ XCATHANDLE cat_handle, _in_ DVB_EVENT_REF *evt_ref,
                                _in_ XCATALOG_PROP prop_num,_in_out_ XDATA *p_data);


/*===========================================================================*/
/** @brief Retrieves a char property for the specified program.
@param[in] cat_handle    The handle for the catalog.
@param[in] evt_ref   Event reference of the program
@param[in] prop_num      The property to get.
@param[out] p_val         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred or unsupported properties.
*/
/*==========================================================================*/
XSTATUS PCATALOG_GetSIPropChar( _in_  XCATHANDLE cat_handle, _in_ DVB_EVENT_REF *evt_ref,
                             _in_ XCATALOG_PROP prop_num, _out_ XUCHAR *p_val);

/*===========================================================================*/
/** @brief Retrieves a null-terminated string property for the specified program.
    @param[in] cat_handle    The handle for the catalog
    @param[in] evt_ref   Event reference of the program
    @param[in] prop_num      The property to get.
    @param[in] str     The string contained in the property (max length depends on the property)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred or unsupported properties.
*/
/*==========================================================================*/
XSTATUS PCATALOG_GetSIPropString(_in_ XCATHANDLE cat_handle,_in_ DVB_EVENT_REF *evt_ref,
                            _in_ XCATALOG_PROP prop_num, _out_ XUCHAR *str);

/*===========================================================================*/
/** @brief Function to register callback.
*/
/*===========================================================================*/
void PSCLITE_SI_INFO_RegisterServiceTypeClbk(_in_ PSC_SrvcTypeFrmSrvcRef callback);

#endif
#endif
