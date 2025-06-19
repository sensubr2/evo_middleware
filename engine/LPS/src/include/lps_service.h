/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_service.h
 *  \brief LPS service of providing service information
 *
 *  Interface to LPS for accessing service information
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_SERVICE_H_
#define _LPS_SERVICE_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#define PRIV_DESCRIPTOR (0x00006001)
#define RECORD_REPLAY_DESC (0xCF)
#define RECORD_REPLAY_DESC_LEN (1)
#define NON_RECORDABLE_MASK (0x03)	/*last 2 LSB bits*/
#define INVALID_INDEX       (-1) /* derived from appbash.h */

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

STATUS LPSSERVICE_GetDVBServiceExtendedInfo(_in_ LOCATOR *serv_loc,
        _in_out_ EXTENDED_DVB_SERVICE_INFO *serv_info);

STATUS LPSSERVICE_GetServiceLocatorFromActualChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _out_ LOCATOR *serv_loc,
        _in_ BOOLEAN find_nearest_serv);

STATUS LPSSERVICE_GetServiceName(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_name, _in_out_ USHORT *size);

STATUS LPSSERVICE_GetEPGServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc,
        _out_ EPG_SERVICE_INFO *serv_info);

BOOLEAN LPSSERVICE_IsServiceAvailable(_in_out_ LOCATOR *serv_loc);

ULONG LPSSERVICE_GetServTypeMaskFromServType(SERVICE_TYPE service_type);

ULONG LPSSERVICE_GetServTypeFromMask(ULONG service_type_mask);

void LPSSERVICE_GetSITableLoadStatus(TABLE_TYPE table_id, BOOLEAN *load_status);

STATUS LPSSERVICE_GetPrivateEPGInfoBits(_in_ LOCATOR *serv_locator,
    _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *info_buffer_length);

STATUS LPSSERVICE_GetDVBServiceInfo(_in_ LOCATOR *serv_loc,
    _in_out_ DVB_SERVICE_INFO *serv_info);

BOOLEAN LPSSERVICE_IsServiceInViewerBouqet(_in_ LOCATOR *service_locator);

STATUS LPSSERVICE_GetStreamCompType(_in_ LOCATOR *serv_locator,
                    _out_ UBYTE *stream_content,_out_ UBYTE *component_type);

#endif /*_LPS_SERVICE_H_*/

