/*****************************************************************************
*  Copyright (c) 1997  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    HTTP client task
*  Task/Module Name    :    HTTP
*  File Name           :    httpc.h
*  Author              :    K.Cheung
*  Originated          :
*
*  Description         :    The HTTP/OFS inferface function prototypes
*                      :
******************************************************************************
*
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.8  $$Author:   MCKEER  $$Date:   Feb 07 2003 12:43:14  $
*
******************************************************************************/


#ifndef HTTPC_H
#define HTTPC_H

#ifdef HTTPC_USED

#ifndef __HAVE_HTTP_TIME_STAMP
#define __HAVE_HTTP_TIME_STAMP
typedef ULONG HTTP_TIME_STAMP;
#endif /*__HAVE_HTTP_TIME_STAMP*/

STATUS HTTConfigReturnPath(HTTPFNCLBK client_id, IP_NETWK_IFACE *if_config);
STATUS HTTConfigServer(HTTPFNCLBK client_id, PROXY_SERVER *proxy_config);
STATUS HTTConfigUserAgent(HTTPFNCLBK client_id, const UBYTE *user_agent);
STATUS HTTConnectLink(HTTPFNCLBK client_id);
STATUS HTTConnectLinkEx(HTTPFNCLBK client_id, IP_IF_TYPE if_type);
STATUS HTTDisconnectLink(HTTPFNCLBK client_id);
STATUS HTTAcquireObject(HTTPFNCLBK client_id,
                        UBYTE      *object_name,
                        HTTP_TIME_STAMP last_modified,
                        OBJ_TAG    obj_tag,
                        BOOLEAN    security_scheme,
                        HTTP_EXTRA_PARAMS *extra_params);

void   HTTReadObject(OBJ_TAG target_obj,
                     UBYTE   *ptr_object,
                     ULONG   object_size,
                     BOOLEAN abandon_read);
STATUS HTTCancelAcquisition(OBJ_TAG target_obj);

STATUS HTTAcquireHeaderObject(HTTPFNCLBK client_id,
                              UBYTE      *object_name,
                              OFS_HTTP_VALIDATION_MODEL validate_obj,
                              OBJ_TAG    obj_tag,
                              BOOLEAN    security_scheme,
                              HTTP_EXTRA_PARAMS *extra_params);

STATUS HTTPost(HTTPFNCLBK client_id,
               MEMORY_TAG object_name_tag,
               ULONG      data_size,
               MEMORY_TAG data_tag,
               OBJ_TAG    obj_tag,
               BOOLEAN    security_scheme,
               HTTP_EXTRA_PARAMS *extra_params);

STATUS HttpAbortObject(OBJ_TAG target_obj);

/* HTTP Header framing & parsing - utility functions */
STATUS HTTIsStrStdHttpHdrAndConvertToLowerCase(UBYTE *entry_str_ptr,
                                               ULONG entry_len,
                                               BOOLEAN *is_std_entry);

STATUS HTTHeaderSizeForThisEnrtyAndValue(ULONG entry_len,
                                         ULONG value_len,
                                         ULONG *http_hdr_entry_len);

STATUS HTTHeaderSizeForThisEnrty(ULONG entry_len,
									ULONG *http_hdr_entry_len);


void HTTAttachEntryValueStrAndFormHttpHdr(UBYTE *http_hdr_entry_ptr,
                                            ULONG http_hdr_entry_len,
                                            UBYTE *entry_str_ptr,
                                            UBYTE *value_str_ptr);

STATUS HTTAttachEntryStrAndFormHttpHdr(UBYTE *http_hdr_entry_ptr,
                                            ULONG http_hdr_entry_len,
                                            UBYTE *entry_str_ptr);

STATUS HTTReadResponseHdrEntry(UBYTE *hdr_ptr,
                               ULONG hdr_length,
                               UBYTE *entry_ptr,
                               ULONG entry_length,
                               UBYTE *value_ptr,
                               ULONG *value_length);

/* ULive00898856 - return path configuration changes required in http wrapper */
STATUS HTTRegisterClient(HTTPFNCLBK client_id);                               

#endif /* HTTPC_USED */
#endif /* HTTPC_H*/

