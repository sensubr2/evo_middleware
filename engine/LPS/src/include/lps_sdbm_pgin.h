/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_sdbm_pgin.h
 *  \brief LPS SDBM plug in.
 *
 *  Interface to LPS for accessing the SDBM APIs
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_SDBMPLUGIN_H_
#define _LPS_SDBMPLUGIN_H_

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

SDBM_CLIENT_HANDLE LPSSDBMPLUGIN_GetHandle(void);
STATUS LPSSDBMPLUGIN_RegisterClient(void);
STATUS LPSSDBMPLUGIN_DeRegisterClient(void);
STATUS LPSSDBMPLUGIN_GetDVBServiceExtendedInfo(_in_ LOCATOR *serv_loc,
    _in_out_ EXTENDED_DVB_SERVICE_INFO *serv_info);
STATUS LPSSDBMPLUGIN_GetServiceLocatorFromActualChannelNumber(
    _in_ SERVICE_CHANNEL_NUM chan_num, _out_ LOCATOR *serv_loc, _in_ BOOLEAN find_nearest_serv);
STATUS LPSSDBMPLUGIN_GetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name,
    _in_out_ USHORT *size);
STATUS LPSSDBMPLUGIN_GetEPGServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc,
        _out_ EPG_SERVICE_INFO *serv_info);
BOOLEAN LPSSDBMPLUGIN_IsServiceAvailable(_in_out_ LOCATOR *serv_loc);
ULONG LPSSDBMPLUGIN_GetServTypeMaskFromServType(SERVICE_TYPE service_type);
void LPSSDBMPLUGIN_GetSITableLoadStatus(TABLE_TYPE table_id, BOOLEAN *load_status);

STATUS LPSSDBMPLUGIN_GetDVBServiceInfo(_in_ LOCATOR *serv_loc,
    _in_out_ DVB_SERVICE_INFO *serv_info);

STATUS LPSSDBMPLUGIN_GetPrivateEPGInfoBits(_in_ LOCATOR *serv_locator,
    _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *info_buffer_length);

BOOLEAN LPSSDBMPLUGIN_IsServiceInViewerBouqet(_in_ LOCATOR *service_locator);

STATUS LPSSDBMPLUGIN_GetStreamCompType(_in_ LOCATOR *serv_locator,
    _out_ UBYTE *stream_content,_out_ UBYTE *component_type);

#endif /*_LPS_SDBMPLUGIN_H_*/

