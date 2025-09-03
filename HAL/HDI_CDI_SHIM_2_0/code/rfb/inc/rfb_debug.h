
/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name                : Evolution
*  Task/Module Name            : RFB Server
*  File Name                   : rfb_debug.h
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : Provides the debugging mechanism for RFB
*
******************************************************************************/


#ifndef __RFB_DEBUG_H__
#define __RFB_DEBUG_H__

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


typedef enum
{
    RFB_FATAL_LOG = 0,
    RFB_ERROR_LOG,
    RFB_DBG_H_LOG,
    RFB_DBG_L_LOG,
    RFB_ENTRY_LOG,
    RFB_EXIT_LOG,
    RFB_INTR_ENTRY,
    RFB_INTR_EXIT,
    RFB_MAX_LOG_LEVEL
}RFB_SERVER_LOG_LEVEL;

//#define RFB_ENABLE_LOGS
#ifdef RFB_ENABLE_LOGS

#define RFB_FATAL_MSG(buf...)       rfb_debug(RFB_FATAL_LOG,__FUNCTION__,__LINE__,buf); 
#define RFB_ERROR_MSG(buf...)       rfb_debug(RFB_ERROR_LOG,__FUNCTION__,__LINE__,buf)
#define RFB_DBG_HIGH_MSG(buf...)    rfb_debug(RFB_DBG_H_LOG,__FUNCTION__,__LINE__,buf)
#define RFB_DBG_LOW_MSG(buf...)     rfb_debug(RFB_DBG_L_LOG,__FUNCTION__,__LINE__,buf)
#define RFB_ENTRY_MSG(buf...)       rfb_debug(RFB_ENTRY_LOG,__FUNCTION__,__LINE__,buf)
#define RFB_EXIT_MSG(buf...)        rfb_debug(RFB_EXIT_LOG,__FUNCTION__,__LINE__,buf)
#define RFB_INT_ENTRY_MSG(buf...)   rfb_debug(RFB_INTR_ENTRY,__FUNCTION__,__LINE__,buf)
#define RFB_INT_EXIT_MSG(buf...)    rfb_debug(RFB_INTR_EXIT,__FUNCTION__,__LINE__,buf)


#define RFB_DUMP_RECTANGLE(rectangle) RFB_DBG_LOW_MSG("Rect (%u,%u),(%u,%u)\n", \
                                               (rectangle).start_x,(rectangle).start_y,\
                                               (rectangle).height,(rectangle).width)

#define RFB_DUMP_RECTANGLE_COORDS(rectangle) RFB_DBG_LOW_MSG("Rect Coords (%u,%u),(%u,%u)\n", \
                                               (rectangle).start_x,(rectangle).start_y,\
                                               (rectangle).end_x,(rectangle).end_y)                                             
#define RFB_DUMP_SESSION_LIST(str)  do\
                                    {\
                                        RFB_DBG_LOW_MSG("%s",str); \
                                        rfb_display_session_list(g_rfb_server_data.free_session_list,"Free Session List"); \
                                        rfb_display_session_list(g_rfb_server_data.session_info,"Allocated Sessio List"); \
                                    }while(0)
                                    
#define RFB_DUMP_PIXEL_FORMAT(pixel_format) \
    do{ \
        RFB_DBG_LOW_MSG("Bits Per Pixel : %u Depth : %u BigEndian : %u\n",\
                (pixel_format).bits_per_pixel,(pixel_format).depth,(pixel_format).big_endian_flag); \
        RFB_DBG_LOW_MSG("True Color : %u Max Red : %u Max Green : %u Max Blue : %u\n",\
                (pixel_format).true_color_flag,(pixel_format).red_max,(pixel_format).green_max,(pixel_format).blue_max); \
        RFB_DBG_LOW_MSG("Red Shift : %u Green Shift : %u Blue Shift : %u\n",\
                (pixel_format).red_shift,(pixel_format).green_shift,(pixel_format).blue_shift); \
    }while (0)

    
#define RFB_OPEN(filename,flags)  rfb_open (filename,flags,__FUNCTION__,__LINE__)
#define RFB_CLOSE(fd) rfb_close(fd,__FUNCTION__,__LINE__)

#else /* #ifdef RFB_ENABLE_LOGS */

#define RFB_FATAL_MSG(buf...)
#define RFB_ERROR_MSG(buf...)
#define RFB_DBG_HIGH_MSG(buf...)
#define RFB_DBG_LOW_MSG(buf...)
#define RFB_ENTRY_MSG(buf...)
#define RFB_EXIT_MSG(buf,...)
#define RFB_INT_ENTRY_MSG(buf...)
#define RFB_INT_EXIT_MSG(buf,...)

#define RFB_DUMP_RECTANGLE(rectangle)
#define RFB_DUMP_RECTANGLE_COORDS(rectangle)
#define RFB_DUMP_SESSION_LIST(str)
#define RFB_DUMP_PIXEL_FORMAT(pixel_format)

#define RFB_OPEN      open
#define RFB_CLOSE     close

#endif /* #ifdef RFB_ENABLE_LOGS */

void rfb_debug(RFB_SERVER_LOG_LEVEL level, const char *function, unsigned int line, char *msg,...);

char *rfb_get_error_string(uint32_t error_value);

int32_t rfb_close (int32_t fd,const char *func,uint32_t line);
int32_t rfb_open (const char *filename,int flags, const char *func,uint32_t line);
long rfb_DbgOSGetClockTime(unsigned long *ulmillsec);
  
#endif
