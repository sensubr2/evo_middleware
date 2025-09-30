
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
*  Project Name        		: Evolution
*  Task/Module Name    	    : VNC Server
*  File Name           		: vnc_debug.h
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Provides the debugging mechanism for VNC
*
******************************************************************************/

#ifndef __VNC_DEBUG_H__
#define __VNC_DEBUG_H__

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


typedef enum
{
    VNC_FATAL_LOG = 0,
    VNC_ERROR_LOG,
    VNC_DBG_H_LOG,
    VNC_DBG_L_LOG,
    VNC_ENTRY_LOG,
    VNC_EXIT_LOG,
    VNC_INTR_ENTRY,
    VNC_INTR_EXIT,
    VNC_MAX_LOG_LEVEL
}VNC_SERVER_LOG_LEVEL;

#ifdef VNC_ENABLE_LOGS

#define VNC_FATAL_MSG(buf...)       vnc_debug(VNC_FATAL_LOG,__FUNCTION__,__LINE__,buf); 
#define VNC_ERROR_MSG(buf...)       vnc_debug(VNC_ERROR_LOG,__FUNCTION__,__LINE__,buf)
#define VNC_DBG_HIGH_MSG(buf...)    vnc_debug(VNC_DBG_H_LOG,__FUNCTION__,__LINE__,buf)
#define VNC_DBG_LOW_MSG(buf...)     vnc_debug(VNC_DBG_L_LOG,__FUNCTION__,__LINE__,buf)
#define VNC_ENTRY_MSG(buf...)       vnc_debug(VNC_ENTRY_LOG,__FUNCTION__,__LINE__,buf)
#define VNC_EXIT_MSG(buf...)        vnc_debug(VNC_EXIT_LOG,__FUNCTION__,__LINE__,buf)
#define VNC_INT_ENTRY_MSG(buf...)   vnc_debug(VNC_INTR_ENTRY,__FUNCTION__,__LINE__,buf)
#define VNC_INT_EXIT_MSG(buf...)    vnc_debug(VNC_INTR_EXIT,__FUNCTION__,__LINE__,buf)


#define VNC_DUMP_RECTANGLE(rectangle) VNC_DBG_LOW_MSG("Rect (%u,%u),(%u,%u)\n", \
                                               (rectangle).start_x,(rectangle).start_y,\
                                               (rectangle).height,(rectangle).width)

                                               
#define VNC_DUMP_SESSION_LIST(str)  do\
                                    {\
                                        VNC_DBG_LOW_MSG("%s",str); \
                                        display_session_list(g_vnc_server_data.free_session_list,"Free Session List"); \
                                        display_session_list(g_vnc_server_data.active_session_list,"Allocated Sessio List"); \
                                    }while(0)
                                    
#define VNC_DUMP_PIXEL_FORMAT(pixel_format) \
    do{ \
        VNC_DBG_LOW_MSG("Bits Per Pixel : %u Depth : %u BigEndian : %u\n",\
                (pixel_format).bits_per_pixel,(pixel_format).depth,(pixel_format).big_endian_flag); \
        VNC_DBG_LOW_MSG("True Color : %u Max Red : %u Max Green : %u Max Blue : %u\n",\
                (pixel_format).true_color_flag,(pixel_format).red_max,(pixel_format).green_max,(pixel_format).blue_max); \
        VNC_DBG_LOW_MSG("Red Shift : %u Green Shift : %u Blue Shift : %u\n",\
                (pixel_format).red_shift,(pixel_format).green_shift,(pixel_format).blue_shift); \
    }while (0)

    
#define VNC_OPEN(filename,flags)  vnc_open (filename,flags,__FUNCTION__,__LINE__)
#define VNC_CLOSE(fd) vnc_close(fd,__FUNCTION__,__LINE__)

#else /* #ifdef VNC_ENABLE_LOGS */

#define VNC_FATAL_MSG(buf...)
#define VNC_ERROR_MSG(buf...)
#define VNC_DBG_HIGH_MSG(buf...)
#define VNC_DBG_LOW_MSG(buf...)
#define VNC_ENTRY_MSG(buf...)
#define VNC_EXIT_MSG(buf,...)
#define VNC_INT_ENTRY_MSG(buf...)
#define VNC_INT_EXIT_MSG(buf,...)

#define VNC_DUMP_RECTANGLE(rectangle)
#define VNC_DUMP_SESSION_LIST(str)
#define VNC_DUMP_PIXEL_FORMAT(pixel_format)

#define VNC_OPEN      open
#define VNC_CLOSE     close

#endif /* #ifdef VNC_ENABLE_LOGS */

void vnc_debug(VNC_SERVER_LOG_LEVEL level, const char *function, unsigned int line, char *msg,...);

char *vnc_get_error_string(uint32_t error_value);

int32_t vnc_close (int32_t fd,const char *func,uint32_t line);
int32_t vnc_open (const char *filename,int flags, const char *func,uint32_t line);
  
#endif
