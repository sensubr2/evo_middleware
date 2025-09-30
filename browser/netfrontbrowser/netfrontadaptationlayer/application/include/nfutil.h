/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :
*  File Name           :
*  Author              :
*
*  Description         :
*
******************************************************************************/
#ifndef _NETFRONT_UTIL_H_
#define _NETFRONT_UTIL_H_


/*******************************************************************************
* Function Name :   NFUTIL_IsErrorPageDisplayed
* Description   :   Checks whether the current page displayed is an error page 
*                   or a normal page. Error page url will be defined by the
*                   macro NF_ERROR_PAGE_URL via nfcfg_project.h
*
* Parameters    :   None
*
* Returns       :   TRUE if current page is an internal error page
*******************************************************************************/
BOOLEAN NFUTIL_IsErrorPageDisplayed(void);

/*******************************************************************************
* Function Name :   NFUTIL_HistoryRemoveErrorPageEntry
* Description   :   Removes the error page entry from the NetFront history list
*                   if error page entry is present, if not, no changes
*
* Parameters    :   None
*
* Returns       :   Void
*******************************************************************************/
void NFUTIL_HistoryRemoveErrorPageEntry(void);

/*******************************************************************************
* Function Name :   NFUTIL_ConvertUTF8toUnicode
* Description   :   Convert string from UTF8 format to Unicode UCS2 format 
*
* Parameters    :   source - Source String buffer in UTF8 format
*                   src_len - Length of the source string with out NULL terminator
*                   dst - Destination Buffer 
*                   dst_len - Length of USHORT buffer for UCS2 string
*
* Returns       :   TRUE on succesful conversion else FALSE
*******************************************************************************/
BOOLEAN NFUTIL_ConvertUTF8toUnicode(UBYTE *source, USHORT src_len, 
    USHORT *dst, USHORT *dst_len);

/*******************************************************************************
* Function Name :   NFUTIL_ConvertGB2312ToUnicode
* Description   :   Convert string from GB2312 format to Unicode format 
*
* Parameters    :   source - Source String buffer in GB2312 format
*                   src_len - Length of the source string with out NULL terminator
*                   dst - Destination Buffer 
*
* Returns       :   TRUE on succesful conversion else FALSE
*******************************************************************************/
STATUS NFUTIL_ConvertGB2312ToUnicode(UBYTE *source, USHORT src_len, UBYTE *dst);

/*******************************************************************************
* Function Name :   NFUTIL_ConvertUnicodeToUTF8
* Description   :   Convert string from Unicode format to UTF-8 format 
*
* Parameters    :   source - Source String buffer in Unicode format
*                   src_len - Length of the source string without NULL terminator
*                   dst - Destination Buffer
*                   max_dst_len - The max length of the destination buffer
*
* Returns       :   OK on succesful conversion else ERROR
*******************************************************************************/
STATUS NFUTIL_ConvertUnicodeToUTF8(UBYTE *source, USHORT src_len, UBYTE *dst, USHORT max_dst_len);

#ifdef SLIM_CONFIG_USE_SIMPLIFIED_CHINESE
/*******************************************************************************
* Function Name :   NFUTIL_ConvertGB2312ToUTF8
* Description   :   Convert string from GB2312 format to UTF-8 format 
*
* Parameters    :   source - Source String buffer in GB2312 format
*                   src_len - Length of the source string with out NULL terminator
*                   dst - Destination Buffer
*                   max_dst_len - The max length of the destination buffer
*
* Returns       :   OK on succesful conversion else ERROR
*******************************************************************************/
STATUS NFUTIL_ConvertGB2312ToUTF8(UBYTE *source, USHORT src_len, UBYTE *dst, USHORT max_dst_len);
#endif

/*******************************************************************************
* Function Name :   NFUTIL_ConvertDvbToUTF8
* Description   :   Convert string from DVB format to UTF-8 format 
*
* Parameters    :   source - Source String buffer in DVB format
*                   dst - Destination Buffer
*                   max_dst_len - The max length of the destination buffer
*
* Returns       :   OK on succesful conversion else ERROR
*******************************************************************************/
STATUS NFUTIL_ConvertDvbToUTF8(UBYTE *source, UBYTE *dst, USHORT max_dst_len);

#endif

