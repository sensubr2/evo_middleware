/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/********																													                                                          ********/
/********						Copyright I.D.P. (INTERACTIF DELTA PRODUCTION, S.A.) © 1999									                            ********/
/********						All Rights Reserved.																		                                                ********/
/********																													                                                          ********/
/***********************************************************************************************************************************/
/***********************************************************************************************************************************/



#ifndef __TELETEXT_DRV_H__
#define __TELETEXT_DRV_H__


#ifndef MH_CORE_4_0_TTXT
#include "idp_general.h"
#include <stdint.h>
#include <system_common.h>

#include "diag_log.h"
#else
#include "idp_general.h"
#include "system_common.h"
#endif


#define FLASH_TIMER_TAG  64001


extern DIAG_LOG_uiSegmentId_t CAPPRES_MAGAZINE_segId;

#define CAPPRES_MAGZINE_PRINT_I(MESSAGE) DIAG_LOG_INFO(CAPPRES_MAGAZINE_segId, MESSAGE)
#define CAPPRES_MAGZINE_PRINT_W(MESSAGE) DIAG_LOG_WARN(CAPPRES_MAGAZINE_segId, MESSAGE)
#define CAPPRES_MAGZINE_PRINT_E(MESSAGE) DIAG_LOG_ERROR(CAPPRES_MAGAZINE_segId, MESSAGE)
#define CAPPRES_MAGAZINE_PRINT_F(MESSAGE) DIAG_LOG_FATAL(CAPPRES_MAGAZINE_segId, MESSAGE)

#define CAPPRES_MAGZINE_PRINT_FN_DECLARE(aFunctionName)            DIAG_DECLARE_FUNCTION (aFunctionName)
#define CAPPRES_MAGZINE_PRINT_FN_ENTRY(aFunctionName)              DIAG_DECLARE_FUNCTION (aFunctionName);\
                                                                   DIAG_LOG_FN_ENTRY (CAPPRES_MAGAZINE_segId)
#define CAPPRES_MAGZINE_PRINT_FN_EXIT(aStatus)                     DIAG_LOG_FN_EXIT (CAPPRES_MAGAZINE_segId, aStatus)

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
/******************************************************************************/

typedef enum
{
  TLTXT_ERROR_NONE,
  TLTXT_ERROR_OCCURED
} TE_TLTXT_return_value;

/*----------------------------------------------------------------------------*/
/* Driver Interface                                                           */
/*----------------------------------------------------------------------------*/

void g_TTX_play (IDP_Player player);
void g_TTX_stop (IDP_Player player);

TE_TLTXT_return_value g_TTX_setRequest (IDP_Player player,
                                        uint32_t request_tag,
                                        uint8_t  request_flags,
                                        uint8_t  magazine_number,
                                        uint8_t  page_number,
                                        uint16_t page_subcode,
                                        uint32_t packet_mask,
                                        int      type);

TE_TLTXT_return_value g_TTX_clearRequest ( IDP_Player player,uint32_t request_tag);

void g_TTX_page_free ( uint32_t type, uint32_t ptr_data );

void g_TTX_get_data ( uint32_t type,
                      uint32_t ptr_address_buf,
                      uint32_t *ptr_buff_page );


/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
#define CAPMAG_REQUEST_PAGE_NUMBER   0x01
#define CAPMAG_REQUEST_PAGE_SUBCODE  0x02
#define CAPMAG_REQUEST_PACKET        0x04

#define CAPMAG_PACKET_TYPE_0         0x01
#define CAPMAG_PACKET_TYPE_30        0x02

#define CAPMAG_MAX_REQUEST_NB        4


typedef enum {
  UNDEF_TYPE,
  TELETEXT_TYPE,
  SUBTITLE_TYPE,
  FLASH_TYPE
}TltxtType;


#endif  /* __TELETEXT_DRV_H__ */

