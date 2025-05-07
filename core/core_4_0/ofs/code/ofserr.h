/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OfsErr.h
*  Author              :    Nick Howroyd
*  Originated          :
*
*  Description         :    Possible Ofs Error codes
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*
******************************************************************************/
#ifndef OFS_ERR_INCLUDED
#define OFS_ERR_INCLUDED

/* Has to be configured in core_4_0_libraries.mk to enable OFS log
#define OFS_INFO_DEBUG_STRINGS */ /*defined for OFS debug output*/

/*Internal error codes*/

/*General*/
#define OFS_DYNAMIC_MEMORY_FAILURE                  (0x00)
#define OFS_NO_FREE_OBJ_TAGS                        (0x01)
#define OFS_SCHEME_NOT_SUPPORTED                    (0x02)
#define OFS_PATH_LEN_TOO_LONG                       (0x03)
#define OFS_UNHANDLED_OS_MSG_RECEIVED               (0x04)
#define OFS_POST_TO_CLIENT_FAILURE                  (0x05)
#define OFS_UNKNOWN_CLIENT                          (0x06)
#define OFS_CACHE_LOCKED                            (0x07)
#define OFS_BUILD_CACHE_NAME_FAILED                 (0x08)
#define OFS_INVALID_OBJ_TAG                         (0x09)
#define OFS_CACHE_RECORD_ERROR                      (0x0a)


/*File Manager related*/
#define OFS_FILE_OBJECT_OPEN_EOF                    (0x20)
#define OFS_FILE_OBJECT_OPEN_IN_USE                 (0x21)
#define OFS_FILE_OBJECT_OPEN_NOT_FOUND              (0x22)
#define OFS_FILE_OBJECT_OPEN_INVALID_REQ            (0x23)
#define OFS_FILE_OBJECT_OPEN_INVALID_HANDLE         (0x24)
#define OFS_FILE_OBJECT_OPEN_INVALID_PARAMETER      (0x25)
#define OFS_FILE_OBJECT_OPEN_FLASH_WRITE            (0x26)
#define OFS_FILE_OBJECT_OPEN_ERROR                  (0x27)
#define OFS_FILE_REMOVE_ERROR                       (0x28)

/*DSMCC related*/
#define OFS_DSMCC_OBJECT_OPEN_ERROR                 (0x40)
#define OFS_DSMCC_OBJECT_WRITE                      (0x41)
#define OFS_DSMCC_OBJECT_REMOVE                     (0x42)
#define OFS_DSMCC_OBJECT_CANCEL_ACQ_ERROR           (0x43)
#define OFS_DSMCC_OBJECT_READ_ERROR                 (0x44)

/*HTTP related*/
#define OFS_HTTP_OBJECT_OPEN_ERROR                  (0x60)
#define OFS_HTTP_OBJECT_WRITE                       (0x61)
#define OFS_HTTP_OBJECT_REMOVE                      (0x62)
#define OFS_HTTP_OBJECT_CANCEL_ACQ_ERROR            (0x63)
#define OFS_HTTP_OBJECT_READ_ERROR                  (0x64)
#define OFS_HTTP_CONVERT_URL_ERROR                  (0x65)
#define OFS_HTTP_POST_ERROR                         (0x66)

/* Monitored object related*/
#define OFS_MONITORED_OBJECT_ERROR                  (0x82)

/*Function prototypes*/
extern void OfsError(UBYTE error_code);
#ifdef OFS_INFO_DEBUG_STRINGS
extern void OfsInfo(UBYTE *info);
#endif


#endif /*OFS_ERR_INCLUDED*/

