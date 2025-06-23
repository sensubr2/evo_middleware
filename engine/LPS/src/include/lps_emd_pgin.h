/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_emd_pgin.h
 *  \brief LPS EMD plug in.
 *
 *  Interface to LPS for accessing the EMD APIs
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_EMDPLUGIN_H_
#define _LPS_EMDPLUGIN_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

STATUS LPSEMDPLUGIN_GetDVBServiceExtendedInfo(_in_ LOCATOR *serv_loc,
        _in_out_ EXTENDED_DVB_SERVICE_INFO *serv_info);

STATUS LPSEMDPLUGIN_GetServiceLocatorFromActualChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _out_ LOCATOR *serv_loc,
        _in_ BOOLEAN find_nearest_serv);

STATUS LPSEMDPLUGIN_GetServiceName(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_name, _in_out_ USHORT *size);

STATUS LPSEMDPLUGIN_GetEPGServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc,
        _out_ EPG_SERVICE_INFO *serv_info);

BOOLEAN LPSEMDPLUGIN_IsServiceAvailable(_in_out_ LOCATOR *serv_loc);

ULONG LPSEMDPLUGIN_GetServTypeMaskFromServType(SERVICE_TYPE service_type);

void LPSEMDPLUGIN_GetSITableLoadStatus(TABLE_TYPE table_id, BOOLEAN *load_status);

STATUS LPSEMDPLUGIN_GetPrivateEPGInfoBits(_in_ LOCATOR * serv_locator,
    _in_ int descriptor_Tag, _out_ UBYTE * epg_info, _in_out_ USHORT * info_buffer_length);

STATUS LPSEMDPLUGIN_GetDVBServiceInfo(_in_ LOCATOR *serv_loc,
    _in_out_ DVB_SERVICE_INFO *serv_info);

BOOLEAN LPSEMDPLUGIN_IsServiceInViewerBouqet(_in_ LOCATOR *service_locator);

STATUS LPSEMDPLUGIN_GetStreamCompType(_in_ LOCATOR *serv_locator,
	_out_ UBYTE *stream_content,_out_ UBYTE *component_type);

ULONG LPSEMDPLUGIN_GetServTypeFromMask(_in_ ULONG service_type_mask);

#endif /*_LPS_EMDPLUGIN_H_*/

