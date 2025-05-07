/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core_4_0
*  Task/Module Name    :  SUBTITLE.
*  File Name           :  android_stcbwrp.c
*  Author              :  ayappan.c
*  Originated          :  15/03/2018
*
*  Description         : This file contains Callback Function Pointers for
*                         all graphics interface functionality and wrapper
*                         functions for DV2 & DV3 interface, to improve the
*                         code readablity/modularity.
*
*                      :
*
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apiinit.h"
#ifdef GRAPHICS_DV3_USED
#include "apigui32.h"
#endif /* GRAPHICS_DV3_USED */
#include "apixdbg.h"

/* Intermodule includes */
#include "coregui.h"
#include "core_cfg.h"
#include "coredbg.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "stadtpg.h"
#include "stadtcl.h"
#include "stadtrg.h"
#include "subtitle.h"
#include "scrnman.h"
#include "sttimers.h"
#include "stdraw.h"
#include "android_stcbwrp.h"

#include "ucos.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "systemutil_common.h"

SUB_CB_ACTIONS sub_cb_actions = {0};

#define UNUSED_PARAMETER(_X_)   (_X_ = _X_)

/*
 * This varriable is added to differentiate whether the system is running with
 * latest graphics (which supports native rendering ) or with old graphics
 * (which supports only iApp rendering). Because, in graphics which supports
 * Native Rendering, the resize will be done by graphics and CORE has to avoid
 * resize operation. In case of old grpahics the scenario is vice versa.
 */
BOOLEAN f_sub_native_render_ = FALSE;

#ifndef ENABLE_BUILD_MW_AS_SO
#define PRINTF_MSG(X)               //printf("%d %s>>MSG - %s() ", __LINE__, __FILE__, __FUNCTION__); printf X; printf("\n");
#define PRINTF_ERR(X)               printf("%d %s>>ERR - %s()", __LINE__, __FILE__, __FUNCTION__); printf X; printf("\n");
#define PRINTF_ERR_1(X)             printf("%d %s>>%s() ", __LINE__, __FILE__, __FUNCTION__); printf X; printf("\n");
#else
#include <android/log.h>
#define ANDROID_LOG_PRINT(...)		__android_log_print(3, __FUNCTION__, __VA_ARGS__)
#define PRINTF_ERR(params)	        ANDROID_LOG_PRINT params
#define PRINTF_MSG(params)	        //ANDROID_LOG_PRINT params
#endif //!ENABLE_BUILD_MW_AS_SO

#define MAX_NO_OF_REGIONS           8
#define NO_OF_ROWS_PER_REGION       6
#define NO_OF_PIXEL_LINES_PER_ROWS  30

#define MAX_NO_OF_ROWS              (MAX_NO_OF_REGIONS * NO_OF_ROWS_PER_REGION)
#define MAX_NO_OF_PIXEL_LINES       (MAX_NO_OF_REGIONS * NO_OF_ROWS_PER_REGION * NO_OF_PIXEL_LINES_PER_ROWS)

#define MAX_REGION_WIDTH            1920
#define MAX_REGION_HEIGHT           (NO_OF_ROWS_PER_REGION * NO_OF_PIXEL_LINES_PER_ROWS)

#define INVALID_SLOT                NULL
#define GC_COLOURS_AVAILABLE        256
#define MAX_DATA_STRING_LENGTH      48
#define BYTES_PER_PIXEL             4

#define SUBTITLE_TYPE_TXT           1
#define SUBTITLE_TYPE_BMP           2

typedef uint32_t SYSTEM_STATUS;

SYSTEMUTIL_CTX_Context f_mw2android_ctx = NULL;

#define SUBT_DATAPUSH_STACK_OVERHEAD    (196 * 1024)
#define SUBT_DATAPUSH_STACK_SIZE        ((MAX_REGION_WIDTH * MAX_REGION_HEIGHT * BYTES_PER_PIXEL) + \
                                            SUBT_DATAPUSH_STACK_OVERHEAD)
#define SUBT_DATAPUSHQ_SIZE             200

OS_EVENT 	*SUBT_DATAPUSH_EV_QUEUE;
void        *subt_data_push_queue[SUBT_DATAPUSHQ_SIZE];

static void Subt_Data_PushTask(void *param);

#ifdef FEATURE_TREBLE_SUPPORT
#define ANDROID_LOG_PRINT(...)	__android_log_print(3, "SUBT_API", __VA_ARGS__)
#define HIDL_SUBT_LOG_INFO(msg) ANDROID_LOG_PRINT msg

typedef void (* HIDL_SUBTITLE_EVENT_LISTENER_CB)(void * payload, uint32_t payloadSize, uint32_t data_type_size);
extern HIDL_SUBTITLE_EVENT_LISTENER_CB ANDROID_SUBT_SendMsgToHIDLClient;
#endif /* FEATURE_TREBLE_SUPPORT */

typedef struct _subt_text_info_
{
    TAG                     region_tag;
    BOOLEAN                 in_use;
    uint16_t                x;
    uint16_t                y;
    uint16_t                width;
    uint16_t                height;
    uint8_t                 string[MAX_DATA_STRING_LENGTH + 1];
    FONT_FORMAT_TRUECOLOUR  font_format;

    struct _subt_text_info_ *next;

}SUBT_TEXT_INFO;

typedef struct _subt_bmp_info_
{
    TAG                     region_tag;
    BOOLEAN                 in_use;
    uint16_t                x;
    uint16_t                y;
    uint16_t                width;
    uint16_t                height;
    uint32_t                *pdata;
    struct _subt_bmp_info_  *next;

}SUBT_BMP_INFO;

typedef struct _graphic_object_info_
{
    GRAPHIC_OBJ_TYPE    type;
    uint16_t            x,
                        y,
                        width,
                        height;
    uint16_t            display_width,
                        display_height;
    uint16_t            display_window_flag;
    uint16_t            display_window_min_x,
                        display_window_max_x;
    uint16_t            display_window_min_y,
                        display_window_max_y;
    uint16_t            num_colours;
    OSDYUVCOLOUR        palette[GC_COLOURS_AVAILABLE];
    uint32_t            trueColor[GC_COLOURS_AVAILABLE];
    BYTE                zOrder;
    uint32_t            *pst_region_buf;

} GRAPHIC_OBJECT_INFO;

typedef struct _subt_region_info_
{
    BOOLEAN                 in_use;
    TAG                     region_tag; //out
    GRAPHIC_OBJECT_INFO     st_graphic_object;
    uint8_t                 subt_type;
    union
    {
        SUBT_TEXT_INFO *pst_txt_info;
        SUBT_BMP_INFO  *pst_bmp_info;
    }type;

}SUBT_REGION_INFO;

BOOLEAN             is_subt_module_initialised = 0;
SUBT_REGION_INFO    *pst_region_info;
SUBT_TEXT_INFO      *pst_txt_data_info;
SUBT_BMP_INFO       *pst_bmp_data_info;

uint8_t bpp8data[MAX_REGION_WIDTH * BYTES_PER_PIXEL]; //buffer for bits decode

typedef struct _subt_pl_create_region_
{
    SUBT_REGION_INFO    *pst_region_info;;

} SUBT_PL_CREATE_REGION;

typedef struct _subt_pl_draw_txt_
{
    uint8_t subt_type;
    union
    {
    SUBT_TEXT_INFO  *pst_txt_info;
        SUBT_BMP_INFO   *pst_bmp_info;
    }type;

} SUBT_PL_DRAW;

typedef struct _subt_pl_display_
{
    TAG region_tag;

} SUBT_PL_DISPLAY;

typedef struct _subt_pl_clear_
{
    TAG         region_tag;
    uint32_t    bg_color; //argb

} SUBT_PL_CLEAR;

typedef struct _subt_pl_fill_color_
{
    TAG         region_tag;
    uint32_t    bg_color; //argb

} SUBT_PL_FILL_COLOR;

typedef struct _subt_pl_region_
{
    TAG region_tag;

} SUBT_PL_REMOVE;

typedef struct _subt_pl_hide_
{
    TAG region_tag;

} SUBT_PL_HIDE;

typedef struct _subt_pl_fill_rect_
{
    TAG         region_tag;
    uint32_t    fill_color; //argb
    uint16_t    x;
    uint16_t    y;
    uint16_t    w;
    uint16_t    h;

} SUBT_PL_FILL_RECT;

typedef struct _subt_pl_zorder_
{
    TAG         region_tag;
    uint8_t     zorder;

} SUBT_PL_ZORDER;

typedef struct _subt_pl_move_
{
    TAG         region_tag;
    uint32_t    fill_color; //argb
    uint16_t    src_x;
    uint16_t    src_y;
    uint16_t    src_w;
    uint16_t    src_h;
    uint16_t    dst_x;
    uint16_t    dst_y;

} SUBT_PL_MOVE;

#define SUBT_EV_CREATE_REGION       1
#define SUBT_EV_DRAW                2
#define SUBT_EV_DISPLAY             3
#define SUBT_EV_CLEAR               4
#define SUBT_EV_FILL_COLOR          5
#define SUBT_EV_REMOVE              6
#define SUBT_EV_HIDE                7
#define SUBT_EV_FILL_RECT           8
#define SUBT_EV_ZORDER              9
#define SUBT_EV_MOVE                10

int prepare_subt_data_create(uint32_t event_type, SUBT_REGION_INFO *pst_region_info);
int prepare_subt_data_draw_text(uint32_t event_type, SUBT_TEXT_INFO  *pst_txt_info);
int prepare_subt_data_display_region(uint32_t event_type, TAG region_tag);
int prepare_subt_data_clear_region(uint32_t event_type, TAG region_tag, uint8_t bg_color);
int prepare_subt_data_remove_region(uint32_t event_type, TAG region_tag);
int prepare_subt_data_zorder(uint32_t event_type, TAG region_tag, uint8_t zorder);
int prepare_subt_data_fill_rect(uint32_t event_type, TAG region_tag, uint32_t fill_color, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
int prepare_subt_data_move(uint32_t event_type, SUBT_PL_MOVE *pst_pl_move);

//#define OSQEASYPOSTSYNC

uint32_t ARGB2AYUV(uint32_t argb)
{
    int a = (int)((argb>> 24)&255);
    int r = (int)((argb>>16)&255);
    int g = (int)((argb>> 8)&255);
    int b = (int)((argb)&255);
    int y, u, v;

    y = ( (263 * r) + (516 * g) + (100 * b)) / 1024 + 16;
    u = (-(152 * r) - (298 * g) + (450 * b)) / 1024 + 128;
    v = ( (450 * r) - (377 * g) -  (73 * b)) / 1024 + 128;

    if (y < 0) y = 0; if (y > 255) y = 255;
    if (u < 0) u = 0; if (u > 255) u = 255;
    if (v < 0) v = 0; if (v > 255) v = 255;
    return ((a << 24) | (y << 16) | (u << 8) | (v));
}

STATUS APIRgb2Yuv(const OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv)
{
    uint32_t ayuv, argb;

    if(!yuv || !rgb)
    {
        PRINTF_ERR(("null error"));
        return ERROR;
    }
    argb = (rgb->transp << 24) | (rgb->r << 16) | (rgb->g << 8) | rgb->b;
    ayuv = ARGB2AYUV(argb);

    yuv->transp = ayuv >> 24;
    yuv->y = ayuv >> 16;
    yuv->u = ayuv >> 8;
    yuv->v = ayuv;

    PRINTF_MSG(("success"));

    return OK;
}

STATUS AttachBmpDataToRegion(SUBT_REGION_INFO *pst_region_data, SUBT_BMP_INFO *pst_bmp_data)
{
    if(NULL == pst_region_data->type.pst_bmp_info)
    {
        //pst_bmp_data->next = NULL;
        pst_region_data->type.pst_bmp_info = pst_bmp_data; //already null set in incoming ptr
    }
    else
    {
        pst_bmp_data->next = pst_region_data->type.pst_bmp_info;
        pst_region_data->type.pst_bmp_info = pst_bmp_data;
    }
    return OK;
}

STATUS attach_txtdata_with_region(SUBT_REGION_INFO *pst_region_data, SUBT_TEXT_INFO *pst_txt_data)
{
    if(NULL == pst_region_data->type.pst_txt_info)
    {
        //pst_txt_data->next = NULL;
        pst_region_data->type.pst_txt_info = pst_txt_data; //already null set in incoming ptr
    }
    else
    {
        pst_txt_data->next = pst_region_data->type.pst_txt_info;
        pst_region_data->type.pst_txt_info = pst_txt_data;
    }
    return OK;
}

SUBT_BMP_INFO* get_free_bmpdata_slot(void)
{
    int loop = 0;

    for(loop = 0; loop < MAX_NO_OF_PIXEL_LINES; ++loop)
    {
        if(!pst_bmp_data_info[loop].in_use)
        {
            PRINTF_MSG(("returned slot no %d, 0x%X", loop, &pst_bmp_data_info[loop]));
            //memset(&pst_bmp_data_info[loop], 0, sizeof(SUBT_BMP_INFO));
            return &pst_bmp_data_info[loop];
        }
    }
    return INVALID_SLOT;
}

SUBT_TEXT_INFO* get_free_textdata_slot(void)
{
    int loop = 0;

    for(loop = 0; loop < MAX_NO_OF_ROWS; ++loop)
    {
        if(!pst_txt_data_info[loop].in_use)
        {
            PRINTF_MSG(("returned slot no %d, 0x%X", loop, &pst_txt_data_info[loop]));
            //memset(&pst_txt_data_info[loop], 0, sizeof(SUBT_TEXT_INFO));
            return &pst_txt_data_info[loop];
        }
    }
    return INVALID_SLOT;
}

SUBT_REGION_INFO* get_free_region_slot(void)
{
    int loop = 0;

    for(loop = 0; loop < MAX_NO_OF_REGIONS; ++loop)
    {
        if(!pst_region_info[loop].in_use)
        {
            PRINTF_MSG(("returned slot no %d, 0x%X", loop, &pst_region_info[loop]));
            //memset(&pst_region_info[loop], 0, sizeof(SUBT_REGION_INFO));
            return &pst_region_info[loop];
        }
    }
    return INVALID_SLOT;
}

#define ENABLE_SUBT_MEMORY_TRACE

#ifdef ENABLE_SUBT_MEMORY_TRACE
void*   subt_memory_alloc_dbg(unsigned int req_size, unsigned int line, unsigned char *file);
void    subt_memory_free_dbg(void *ptr_free, unsigned int line, unsigned char *file);

#define subt_memory_alloc(_X_)  subt_memory_alloc_dbg(_X_, __LINE__, __FUNCTION__)
#define subt_memory_free(_X_)   subt_memory_free_dbg(_X_, __LINE__, __FUNCTION__)
#else
void*   subt_memory_alloc(unsigned int req_size);
void    subt_memory_free(void *ptr_free);
#endif //ENABLE_SUBT_MEMORY_TRACE

void SUBT_ANDROID_SendMsgToCATIS(void* payload, unsigned int payloadSize, int data_type_size)
{
    if(data_type_size == 2)
    {
    	unsigned int	loop	= 0;
    	unsigned short *pOut	= subt_memory_alloc(payloadSize * 2);
    	unsigned char  *pIn		= (unsigned char *)payload;

    	if(pOut)
    	{
    		for(loop = 0; loop < payloadSize; ++loop)
    		{
    			pOut[loop] = pIn[loop];
    		}
#ifdef FEATURE_TREBLE_SUPPORT
			if (ANDROID_SUBT_SendMsgToHIDLClient != NULL)
			{
				HIDL_SUBT_LOG_INFO(("%s %d %d> before callback!!!", __func__, __LINE__,payloadSize));
				(*ANDROID_SUBT_SendMsgToHIDLClient)(pOut, (payloadSize * 2), 2);
				subt_memory_free(pOut);
			}else
#endif /* FEATURE_TREBLE_SUPPORT */
			{
				ANDROID_SUBT_SendMsg(pOut, payloadSize * 2, 2);
				subt_memory_free(pOut);
            }
    	}
   }
   else if (data_type_size == 4)
   {
#ifdef FEATURE_TREBLE_SUPPORT
		if (ANDROID_SUBT_SendMsgToHIDLClient != NULL)
        {
            HIDL_SUBT_LOG_INFO(("%s %d %d> before callback!!!", __func__, __LINE__,payloadSize));
            (*ANDROID_SUBT_SendMsgToHIDLClient)(payload,payloadSize, 4);
        }else
#endif /* FEATURE_TREBLE_SUPPORT */
		ANDROID_SUBT_SendMsg(payload, payloadSize, 4);
   }
}

void SUBT_ANDROID_SendMsgToCATIS(void* payload, unsigned int payloadSize, int data_type_size);
void APIFree(void* ptr);
void* APIMalloc(size_t size);

void* Mw_To_Android_AllocMemFunc(uint32_t size)
{
    return subt_memory_alloc(size);
}

SYSTEM_STATUS Mw_To_Android_FreeMemFunc(void *ptr)
{
    if(ptr != NULL)
	{
        subt_memory_free(ptr);
		return SYSTEM_STATUS_OK;
	}
	return SYSTEM_STATUS_NOT_OK;
}

int MW2Android_Create_Context(void)
{
    int return_status = OK;

    if (NULL == f_mw2android_ctx)
    {
        if(SYSTEMUTIL_STATUS_OK != (return_status = SYSTEMUTIL_CTX_ContextCreate(&f_mw2android_ctx,
                                                                                    Mw_To_Android_AllocMemFunc,
                                                                                    Mw_To_Android_FreeMemFunc,
                                                                                    NULL,
                                                                                    NULL)))
        {
            PRINTF_ERR(("SYSTEMUTIL_CTX_ContextCreate -> failed"));
            return NOT_OK;
        }
    }
    else
    {
        PRINTF_MSG(("context already created"));
    }
    return OK;
}

int Init_SubtInterfaceModule(void)
{
    int             status;
    unsigned int    msgTaskPriority = 50;
    FONT            *subtitle_font  = NULL;
    int             loop            = 0;

    if(is_subt_module_initialised)
    {
        PRINTF_MSG(("SubtInterfaceModule already initialised"));
        return OK;
    }

    is_subt_module_initialised = 1;

    subt_mem_tracer_mutex_init();

    PRINTF_MSG(("size(SUBT_REGION_INFO) %d, count %d, allocating %d",
                                    sizeof(SUBT_REGION_INFO),
                                    MAX_NO_OF_REGIONS,
                                    (MAX_NO_OF_REGIONS * sizeof(SUBT_REGION_INFO))));

    if(NULL == (pst_region_info = subt_memory_alloc(MAX_NO_OF_REGIONS * sizeof(SUBT_REGION_INFO))))
    {
        PRINTF_ERR(("malloc failed size %d", MAX_NO_OF_REGIONS * sizeof(SUBT_REGION_INFO)));
        return NOT_OK;
    }
    memset(pst_region_info, 0, (MAX_NO_OF_REGIONS * sizeof(SUBT_REGION_INFO)));

    PRINTF_MSG(("size(SUBT_TEXT_INFO) %d, count %d, allocating %d",
                                    sizeof(SUBT_TEXT_INFO),
                                    MAX_NO_OF_ROWS,
                                    (MAX_NO_OF_ROWS * sizeof(SUBT_TEXT_INFO))));

    if(NULL == (pst_txt_data_info = subt_memory_alloc(MAX_NO_OF_ROWS * sizeof(SUBT_TEXT_INFO))))
    {
        PRINTF_ERR(("malloc failed size %d", MAX_NO_OF_ROWS * sizeof(SUBT_TEXT_INFO)));
        return NOT_OK;
    }
    memset(pst_txt_data_info, 0, (MAX_NO_OF_ROWS * sizeof(SUBT_TEXT_INFO)));

    PRINTF_MSG(("size(SUBT_BMP_INFO) %d, count %d, allocating %d",
                                    sizeof(SUBT_BMP_INFO),
                                    MAX_NO_OF_PIXEL_LINES,
                                    (MAX_NO_OF_PIXEL_LINES * sizeof(SUBT_BMP_INFO))));

    if(NULL == (pst_bmp_data_info = subt_memory_alloc(MAX_NO_OF_PIXEL_LINES * sizeof(SUBT_BMP_INFO))))
    {
        PRINTF_ERR(("malloc failed size %d", MAX_NO_OF_PIXEL_LINES * sizeof(SUBT_BMP_INFO)));
        return NOT_OK;
    }
    memset(pst_bmp_data_info, 0, (MAX_NO_OF_PIXEL_LINES * sizeof(SUBT_BMP_INFO)));

    if(NULL == (SUBT_DATAPUSH_EV_QUEUE = OSQCreate(subt_data_push_queue, SUBT_DATAPUSHQ_SIZE)))
    {
        PRINTF_ERR(("SUBT_DATAPUSH_EV_QUEUE is NULL"));
        return NOT_OK;
    }
    PRINTF_MSG(("SUBT_DATAPUSH_EV_QUEUE 0x%X", SUBT_DATAPUSH_EV_QUEUE));

    if(OK != OSTaskCreate(Subt_Data_PushTask,
                            NULL,
                            msgTaskPriority,
                            NULL,
                            NULL,
                            SUBT_DATAPUSH_STACK_SIZE))
    {
        PRINTF_ERR(("error in creating Subt_Data_PushTask"));
        return NOT_OK;
    }

    if(OK != (status = MW2Android_Create_Context()))
    {
        PRINTF_ERR(("MW2Android_Create_Context -> failed %d", status));
        return NOT_OK;
    }
    return OK;
}

static void Subt_Data_PushTask(void *param)
{
    size_t  MsgSize = 0;
	OSMsg	*msg	= NULL;
	uint8_t err     = 0;

    while(1)
    {
    	PRINTF_MSG(("about to wait for an event"));

		if(NULL == (msg = OSQPend(SUBT_DATAPUSH_EV_QUEUE, 0, &err)))
		{
			PRINTF_ERR(("Q empty"));
			continue;
		}

        PRINTF_MSG(("msg_event %d, entry", msg->msg_ev));
        //PRINTF_ERR(("msg_event %d, entry", msg->msg_ev));

        switch(msg->msg_ev)
        {
            case SUBT_EV_CREATE_REGION:
            {
                SUBT_PL_CREATE_REGION *pst_pl_create_region  = (SUBT_PL_CREATE_REGION *)msg->msg_pl;

                //TBD - add few params such as palette, display x, display y etc...
                prepare_subt_data_create(msg->msg_ev, pst_pl_create_region->pst_region_info);
            }
            break;

            case SUBT_EV_DRAW:
            {
                SUBT_PL_DRAW *pst_pl_draw = (SUBT_PL_DRAW *)msg->msg_pl;

                if(pst_pl_draw->subt_type == SUBTITLE_TYPE_BMP)
                {
                }
                else if(pst_pl_draw->subt_type == SUBTITLE_TYPE_TXT)
                {
                    prepare_subt_data_draw_text(msg->msg_ev, pst_pl_draw->type.pst_txt_info);
                }
            }
            break;

            case SUBT_EV_DISPLAY:
            {
                SUBT_PL_DISPLAY *pst_pl_display = (SUBT_PL_DISPLAY *)msg->msg_pl;

                prepare_subt_data_display_region(msg->msg_ev, pst_pl_display->region_tag);
            }
            break;

            case SUBT_EV_CLEAR:
            {
                SUBT_PL_CLEAR *pst_pl_clear = (SUBT_PL_CLEAR *)msg->msg_pl;

                prepare_subt_data_clear_region(msg->msg_ev, pst_pl_clear->region_tag, pst_pl_clear->bg_color);
            }
            break;

            case SUBT_EV_FILL_COLOR:
            {
                SUBT_PL_FILL_COLOR *pst_Pl_fillcolor = (SUBT_PL_FILL_COLOR *)msg->msg_pl;

                prepare_subt_data_clear_region(msg->msg_ev, pst_Pl_fillcolor->region_tag, pst_Pl_fillcolor->bg_color);
            }
            break;

            case SUBT_EV_REMOVE:
            {
                SUBT_PL_REMOVE *pst_pl_remove = (SUBT_PL_REMOVE *)msg->msg_pl;

                prepare_subt_data_remove_region(msg->msg_ev, pst_pl_remove->region_tag);
            }
            break;

            case SUBT_EV_HIDE:
            {
                SUBT_PL_HIDE *pst_pl_hide = (SUBT_PL_HIDE *)msg->msg_pl;

                prepare_subt_data_remove_region(msg->msg_ev, pst_pl_hide->region_tag);
            }
            break;

            case SUBT_EV_FILL_RECT:
            {
                SUBT_PL_FILL_RECT   *pst_pl_fill_rect = (SUBT_PL_FILL_RECT *)msg->msg_pl;

                prepare_subt_data_fill_rect(msg->msg_ev,
                                            pst_pl_fill_rect->region_tag,
                                            pst_pl_fill_rect->fill_color,
                                            pst_pl_fill_rect->x,
                                            pst_pl_fill_rect->y,
                                            pst_pl_fill_rect->w,
                                            pst_pl_fill_rect->h);
            }
            break;

            case SUBT_EV_ZORDER:
            {
                SUBT_PL_ZORDER  *pst_pl_zorder = (SUBT_PL_ZORDER *)msg->msg_pl;

                prepare_subt_data_zorder(msg->msg_ev, pst_pl_zorder->region_tag, pst_pl_zorder->zorder);
            }
            break;

            case SUBT_EV_MOVE:
            {
                SUBT_PL_MOVE *pst_pl_move = (SUBT_PL_MOVE *)msg->msg_pl;

                prepare_subt_data_move(msg->msg_ev, pst_pl_move);
            }
            break;
        }
        //PRINTF_ERR(("msg_event %d, exit", msg->msg_ev));
        PRINTF_MSG(("msg_event %d, exit", msg->msg_ev));

        if (msg->mailbox)
        {
            int returned_payload = 0;

            OSSyncResponse(&returned_payload, sizeof(returned_payload), msg->mailbox, 0, 0, 0, msg->mb_count);
        }
        OSFreeMsgBuffer(msg);
    }
}

int prepare_subt_data_create(uint32_t event_type, SUBT_REGION_INFO *pst_region_info)
{
    int                     status          = OK;
    SYSTEM_STATUS           sys_status      = NOT_OK;
    SYSTEMUTIL_JSON_Item    jsonObject      = NULL;
    unsigned char           *pbuffer        = NULL;

    if(NULL == (jsonObject = SYSTEMUTIL_JSON_Item_CreateObject(f_mw2android_ctx)))
    {
        PRINTF_ERR(("SYSTEMUTIL_JSON_Item_CreateObject -> failed"));
        return NOT_OK;
    }

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "event_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)event_type, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "region_tag",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->region_tag, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "object_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.type, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "x",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.x, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "y",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.y, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "width",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.width, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "height",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.height, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "display_width",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.display_width, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "display_height",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.display_height, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "display_window_flag",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.display_window_flag, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "display_window_min_x",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.display_window_min_x, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "display_window_max_x",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.display_window_max_x, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "display_window_min_y",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.display_window_min_y, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "display_window_max_y",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_region_info->st_graphic_object.display_window_max_y, f_mw2android_ctx));

     if(NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(jsonObject, f_mw2android_ctx)))
    {
        PRINTF_MSG(("buffer %d, %s", strlen(pbuffer) + 1, pbuffer));
        SUBT_ANDROID_SendMsgToCATIS(pbuffer, strlen(pbuffer) + 1, 2);
        Mw_To_Android_FreeMemFunc(pbuffer);
    }
    else
    {
        PRINTF_ERR(("NULLLLLL this should not happen"));
    }
    sys_status = SYSTEMUTIL_JSON_Item_Delete(jsonObject);

    return sys_status;
}

int prepare_subt_data_draw_text(uint32_t event_type, SUBT_TEXT_INFO  *pst_txt_info)
{
    int                     status          = OK;
    SYSTEM_STATUS           sys_status      = NOT_OK;
    SYSTEMUTIL_JSON_Item    jsonObject      = NULL;
    unsigned char           *pbuffer        = NULL;

    if(NULL == (jsonObject = SYSTEMUTIL_JSON_Item_CreateObject(f_mw2android_ctx)))
    {
        PRINTF_ERR(("SYSTEMUTIL_JSON_Item_CreateObject -> failed"));
        return NOT_OK;
    }

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "event_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)event_type, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "region_tag",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->region_tag, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "subt_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)SUBTITLE_TYPE_TXT, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "x",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->x, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "y",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->y, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "width",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->width, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "height",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->height, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "display_string",
                                SYSTEMUTIL_JSON_Item_CreateString((const char*)pst_txt_info->string, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "font_format_point_size",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.point_size, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "font_format_font_style",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.font_style, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "font_format_line_spacing",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.line_spacing, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "font_format_bg_colour",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.bg_colour, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "font_format_fg_colour",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.fg_colour, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "font_format_emphasis_bg",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.emphasis_bg, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "font_format_emphasis_fg",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.emphasis_fg, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "font_format_scaling_factor",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.scaling_factor, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "font_format_justification",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.justification, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "txt_edge_effect_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.edgeEffect.type, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "txt_edge_effect_boarderColor1",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.edgeEffect.boarderColor1, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "txt_edge_effect_boarderColor2",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.edgeEffect.boarderColor2, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "txt_edge_effect_boarderThickness_x",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.edgeEffect.boarderThickness_x, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "txt_edge_effect_boarderThickness_y",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_txt_info->font_format.edgeEffect.boarderThickness_y, f_mw2android_ctx));

    if(NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(jsonObject, f_mw2android_ctx)))
    {
        PRINTF_MSG(("buffer %d, %s", strlen(pbuffer) + 1, pbuffer));
        SUBT_ANDROID_SendMsgToCATIS(pbuffer, strlen(pbuffer) + 1, 2);
        Mw_To_Android_FreeMemFunc(pbuffer);
    }
    else
    {
        PRINTF_ERR(("NULLLLLL this should not happen"));
    }
    sys_status = SYSTEMUTIL_JSON_Item_Delete(jsonObject);

    return sys_status;
}

int prepare_subt_data_display_region(uint32_t event_type, TAG region_tag)
{
    SUBT_REGION_INFO        *pst_region = (SUBT_REGION_INFO *)region_tag;
    unsigned char           *pbuffer    = NULL;
    SYSTEMUTIL_JSON_Item    jsonObject  = NULL;
    int                     status      = OK;
    SYSTEM_STATUS           sys_status  = NOT_OK;

    if(pst_region->subt_type == SUBTITLE_TYPE_BMP)
    {
        unsigned int *payload   = NULL;
        unsigned int loop       = 0;
        unsigned int length     = (((pst_region->st_graphic_object.width *
                                    pst_region->st_graphic_object.height) + 6) * BYTES_PER_PIXEL);

        if(NULL == (payload = (uint32_t *)subt_memory_alloc(length)))
        {
            PRINTF_ERR(("malloc failed"));
            return NOT_OK;
        }
        payload[0] = event_type;
        payload[1] = region_tag; //region_tag
        payload[2] = 0; //pst_region->st_graphic_object.x;
        payload[3] = 0; //pst_region->st_graphic_object.y;
        payload[4] = pst_region->st_graphic_object.width;
        payload[5] = pst_region->st_graphic_object.height;

        memcpy(&payload[6], pst_region->st_graphic_object.pst_region_buf, (((pst_region->st_graphic_object.width *
                                    pst_region->st_graphic_object.height)) * BYTES_PER_PIXEL));

        PRINTF_MSG(("length : %d", length));

        SUBT_ANDROID_SendMsgToCATIS(payload, length/4, 4);

        subt_memory_free(payload);

        return 0;
    }

    if(NULL == (jsonObject = SYSTEMUTIL_JSON_Item_CreateObject(f_mw2android_ctx)))
    {
        PRINTF_ERR(("SYSTEMUTIL_JSON_Item_CreateObject -> failed"));
        return NOT_OK;
    }

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "event_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)event_type, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "region_tag",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)region_tag, f_mw2android_ctx));

    if(NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(jsonObject, f_mw2android_ctx)))
    {
        PRINTF_MSG(("buffer %d, %s", strlen(pbuffer) + 1, pbuffer));
        SUBT_ANDROID_SendMsgToCATIS(pbuffer, strlen(pbuffer) + 1, 2);
        Mw_To_Android_FreeMemFunc(pbuffer);
    }
    else
    {
        PRINTF_ERR(("NULLLLLL this should not happen"));
    }
    sys_status = SYSTEMUTIL_JSON_Item_Delete(jsonObject);

    return sys_status;
}

int prepare_subt_data_clear_region(uint32_t event_type, TAG region_tag, uint8_t bg_color)
{
    int                     status          = OK;
    SYSTEM_STATUS           sys_status      = NOT_OK;
    SYSTEMUTIL_JSON_Item    jsonObject      = NULL;
    unsigned char           *pbuffer        = NULL;

    if(NULL == (jsonObject = SYSTEMUTIL_JSON_Item_CreateObject(f_mw2android_ctx)))
    {
        PRINTF_ERR(("SYSTEMUTIL_JSON_Item_CreateObject -> failed"));
        return NOT_OK;
    }

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "event_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)event_type, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "region_tag",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)region_tag, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "bg_color",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)bg_color, f_mw2android_ctx));

    if(NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(jsonObject, f_mw2android_ctx)))
    {
        PRINTF_MSG(("buffer %d, %s", strlen(pbuffer) + 1, pbuffer));
        SUBT_ANDROID_SendMsgToCATIS(pbuffer, strlen(pbuffer) + 1, 2);
        Mw_To_Android_FreeMemFunc(pbuffer);
    }
    else
    {
        PRINTF_ERR(("NULLLLLL this should not happen"));
    }
    sys_status = SYSTEMUTIL_JSON_Item_Delete(jsonObject);

    return sys_status;
}

int prepare_subt_data_remove_region(uint32_t event_type, TAG region_tag)
{
    int                     status          = OK;
    SYSTEM_STATUS           sys_status      = NOT_OK;
    SYSTEMUTIL_JSON_Item    jsonObject      = NULL;
    unsigned char           *pbuffer        = NULL;

    if(NULL == (jsonObject = SYSTEMUTIL_JSON_Item_CreateObject(f_mw2android_ctx)))
    {
        PRINTF_ERR(("SYSTEMUTIL_JSON_Item_CreateObject -> failed"));
        return NOT_OK;
    }

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "event_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)event_type, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "region_tag",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)region_tag, f_mw2android_ctx));

    if(NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(jsonObject, f_mw2android_ctx)))
    {
        PRINTF_MSG(("buffer %d, %s", strlen(pbuffer) + 1, pbuffer));
        SUBT_ANDROID_SendMsgToCATIS(pbuffer, strlen(pbuffer) + 1, 2);
        Mw_To_Android_FreeMemFunc(pbuffer);
    }
    else
    {
        PRINTF_ERR(("NULLLLLL this should not happen"));
    }
    sys_status = SYSTEMUTIL_JSON_Item_Delete(jsonObject);

    return sys_status;
}

int prepare_subt_data_fill_rect(uint32_t event_type, TAG region_tag, uint32_t fill_color, uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    int                     status          = OK;
    SYSTEM_STATUS           sys_status      = NOT_OK;
    SYSTEMUTIL_JSON_Item    jsonObject      = NULL;
    unsigned char           *pbuffer        = NULL;

    if(NULL == (jsonObject = SYSTEMUTIL_JSON_Item_CreateObject(f_mw2android_ctx)))
    {
        PRINTF_ERR(("SYSTEMUTIL_JSON_Item_CreateObject -> failed"));
        return NOT_OK;
    }

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "event_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)event_type, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "region_tag",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)region_tag, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "bg_color",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)fill_color, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "x",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)x, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "y",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)y, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "w",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)w, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "h",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)h, f_mw2android_ctx));

    if(NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(jsonObject, f_mw2android_ctx)))
    {
        PRINTF_MSG(("buffer %d, %s", strlen(pbuffer) + 1, pbuffer));
        SUBT_ANDROID_SendMsgToCATIS(pbuffer, strlen(pbuffer) + 1, 2);
        Mw_To_Android_FreeMemFunc(pbuffer);
    }
    else
    {
        PRINTF_ERR(("NULLLLLL this should not happen"));
    }
    sys_status = SYSTEMUTIL_JSON_Item_Delete(jsonObject);

    return sys_status;
}

int prepare_subt_data_zorder(uint32_t event_type, TAG region_tag, uint8_t zorder)
{
    int                     status          = OK;
    SYSTEM_STATUS           sys_status      = NOT_OK;
    SYSTEMUTIL_JSON_Item    jsonObject      = NULL;
    unsigned char           *pbuffer        = NULL;

    if(NULL == (jsonObject = SYSTEMUTIL_JSON_Item_CreateObject(f_mw2android_ctx)))
    {
        PRINTF_ERR(("SYSTEMUTIL_JSON_Item_CreateObject -> failed"));
        return NOT_OK;
    }

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "event_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)event_type, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "region_tag",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)region_tag, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "zorder",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)zorder, f_mw2android_ctx));

    if(NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(jsonObject, f_mw2android_ctx)))
    {
        PRINTF_MSG(("buffer %d, %s", strlen(pbuffer) + 1, pbuffer));
        SUBT_ANDROID_SendMsgToCATIS(pbuffer, strlen(pbuffer) + 1, 2);
        Mw_To_Android_FreeMemFunc(pbuffer);
    }
    else
    {
        PRINTF_ERR(("NULLLLLL this should not happen"));
    }
    sys_status = SYSTEMUTIL_JSON_Item_Delete(jsonObject);

    return sys_status;
}

int prepare_subt_data_move(uint32_t event_type, SUBT_PL_MOVE *pst_pl_move)
{
    int                     status          = OK;
    SYSTEM_STATUS           sys_status      = NOT_OK;
    SYSTEMUTIL_JSON_Item    jsonObject      = NULL;
    unsigned char           *pbuffer        = NULL;

    if(NULL == (jsonObject = SYSTEMUTIL_JSON_Item_CreateObject(f_mw2android_ctx)))
    {
        PRINTF_ERR(("SYSTEMUTIL_JSON_Item_CreateObject -> failed"));
        return NOT_OK;
    }

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "event_type",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)event_type, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "region_tag",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_pl_move->region_tag, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "src_x",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_pl_move->src_x, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "src_y",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_pl_move->src_y, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "src_w",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_pl_move->src_w, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "src_h",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_pl_move->src_h, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "dst_x",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_pl_move->dst_x, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "dst_y",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_pl_move->dst_y, f_mw2android_ctx));

    sys_status = SYSTEMUTIL_JSON_Object_AddItem(
                                jsonObject,
                                "fill_color",
                                SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)pst_pl_move->fill_color, f_mw2android_ctx));

    if(NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(jsonObject, f_mw2android_ctx)))
    {
        PRINTF_MSG(("buffer %d, %s", strlen(pbuffer) + 1, pbuffer));
        SUBT_ANDROID_SendMsgToCATIS(pbuffer, strlen(pbuffer) + 1, 2);
        Mw_To_Android_FreeMemFunc(pbuffer);
    }
    else
    {
        PRINTF_ERR(("NULLLLLL this should not happen"));
    }
    sys_status = SYSTEMUTIL_JSON_Item_Delete(jsonObject);

    return sys_status;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCompDisplayDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer, to avoid crashing during concurrent accesss.
 *  Parameters    : None.
 *  Returns       : OK always.
 *
 *****************************************************************************/
STATUS SubCbActionCompDisplayDummyDVX (void)
{
    return (OK);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionResetDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    : None.
 *  Returns       : OK always.
 *
 *****************************************************************************/
STATUS SubCbActionResetDummyDVX (void)
{
    return (OK);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDrawTextTrueColorDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionDrawTextTrueColorDummyDVX(
            TAG region_tag,
            USHORT x,
            USHORT y,
            USHORT width,
            USHORT height,
            const UBYTE *string,
            const void *font_format)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetFontHeightDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionGetFontHeightDummyDVX(
            USHORT *height,
            void *font_format)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetStringWidthDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionGetStringWidthDummyDVX(
            USHORT *width,
            UBYTE *string,
            void *font_format)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionShowWindowDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionShowWindowDummyDVX(TAG region_tag)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionHideWindowDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionHideWindowDummyDVX(TAG region_tag)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionSetZOrderDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionSetZOrderDummyDVX(TAG region_tag,UBYTE zOrder)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionMoveAreaInWindowDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionMoveAreaInWindowDummyDVX(
            TAG region_tag,
            USHORT source_x,
            USHORT source_y,
            USHORT source_w,
            USHORT source_h,
            USHORT dest_x,
            USHORT dest_y,
            ULONG fill_color)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionFillColorDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionFillRectDummyDVX(
                TAG region_tag,
                USHORT x,
                USHORT y,
                USHORT w,
                USHORT h,
                ULONG fill_color)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDisplayDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionDisplayDummyDVX(
            TAG area_tag,
            USHORT *tag_index)
{
    return (FEATURE_NOT_SUPPORTED);
}

/* DV2 & DV3 functionalities */
/******************************************************************************
 *
 *  Function Name : SubCbActionCreateDVX
 *  Description   : Wrapper to GuiCreateGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : osdarea - carries area & color related information in case
 *                  of legacy graphics interface.
 *                : region_tag - handle used for all further processing related
 *                  to this object.
 *                : num_colours - number of colors inside the platte.
 *                : go_type - Type of subtitle object.
 *                : subtitle_object - carries area & color related information
 *                  in case of new graphics interface.
 *  Returns       : OK if create was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionCreateDVX(
            const OSDAREA *osdarea,
            TAG *region_tag,
            USHORT num_colours,
            GRAPHIC_OBJ_TYPE go_type,
            const GraphicObjectV2 *subtitle_object)
{
    int                     status              = 0,
                            i                   = 0,
                            returned_payload    = 0;

    uint32_t                argb                = 0,
                            ret_ev              = 0;

    OSDYUVCOLOUR            *colour_palette     = NULL;
    OSDRGBCOLOUR            rgba                = {0,0,0,0};

    SUBT_REGION_INFO        *pst_region_info    = NULL;
    SUBT_PL_CREATE_REGION   st_pl_create_region = {0};

    if((subtitle_object->data.st.width * subtitle_object->data.st.height) > (MAX_REGION_WIDTH * MAX_REGION_HEIGHT))
    {
        PRINTF_ERR(("can't push this data through datapush task"));
        return NOT_OK;
    }

    if(INVALID_SLOT == (pst_region_info = get_free_region_slot()))
    {
        PRINTF_ERR(("no free slot available"));
        return NOT_OK;
    }
    *region_tag = (TAG)pst_region_info;

    pst_region_info->in_use                                    = 1;
    pst_region_info->region_tag                               = (TAG)pst_region_info;
    pst_region_info->st_graphic_object.type                   = subtitle_object->type;
    pst_region_info->st_graphic_object.x                      = subtitle_object->data.st.x;
    pst_region_info->st_graphic_object.y                      = subtitle_object->data.st.y;
    pst_region_info->st_graphic_object.width                  = subtitle_object->data.st.width;
    pst_region_info->st_graphic_object.height                 = subtitle_object->data.st.height;
    pst_region_info->st_graphic_object.display_width          = subtitle_object->data.st.display_width;
    pst_region_info->st_graphic_object.display_height         = subtitle_object->data.st.display_height;
    pst_region_info->st_graphic_object.display_window_flag    = subtitle_object->data.st.display_window_flag;
    pst_region_info->st_graphic_object.display_window_min_x   = subtitle_object->data.st.display_window_min_x;
    pst_region_info->st_graphic_object.display_window_max_x   = subtitle_object->data.st.display_window_max_x;
    pst_region_info->st_graphic_object.display_window_min_y   = subtitle_object->data.st.display_window_min_y;
    pst_region_info->st_graphic_object.display_window_max_y   = subtitle_object->data.st.display_window_max_y;
    pst_region_info->st_graphic_object.num_colours            = subtitle_object->data.st.num_colours;
    pst_region_info->st_graphic_object.zOrder                 = subtitle_object->data.st.zOrder;

    memcpy(&pst_region_info->st_graphic_object.palette[0],
            subtitle_object->data.st.palette,
            sizeof(pst_region_info->st_graphic_object.palette));

    if(NULL != (colour_palette = (OSDYUVCOLOUR *)(&pst_region_info->st_graphic_object.palette[0])))
    {
        for(i = 0; i < pst_region_info->st_graphic_object.num_colours; i++)
        {
            if((colour_palette[i].transp == 0))
            {
                argb = 0x00000000;
            }
            else
            {
                APIYuv2Rgb(&colour_palette[i], &rgba);
                argb = ((colour_palette[i].transp) << 24) | ((rgba.r) << 16) | ((rgba.g) << 8) | (rgba.b);
            }
            PRINTF_MSG(("index %d, argb 0x%08X", i, argb));
            pst_region_info->st_graphic_object.trueColor[i] = argb;
        }
    }
    else
    {
        PRINTF_ERR(("colour_palette is NULL"));
    }

    pst_region_info->st_graphic_object.pst_region_buf = (uint32_t *)subt_memory_alloc(
                                                                            subtitle_object->data.st.width *
                                                                            subtitle_object->data.st.height *
                                                                            BYTES_PER_PIXEL);
    if(pst_region_info->st_graphic_object.pst_region_buf == NULL)
    {
        PRINTF_ERR(("malloc failed"));
        return NOT_OK;
    }

    PRINTF_MSG(("tag 0x%X, sizeof(SUBT_REGION_INFO) %d, sizeof((SUBT_PL_CREATE_REGION)) %d, pst_region_buf 0x%X",
                                                         pst_region_info,
                                                         sizeof(SUBT_REGION_INFO),
                                                         sizeof(SUBT_PL_CREATE_REGION),
                                                         pst_region_info->st_graphic_object.pst_region_buf));

    PRINTF_MSG(("tag 0x%X, type %d, st.x %d, st.y %d, st.w %d, st.h %d, st.dis_w %d, st.dis_h %d, dis_win_flag %d, minx %d, maxx %d, miny %d, maxy %d, ncolors %d, zorder %d",
                        (TAG)pst_region_info,
                        subtitle_object->type,
                        subtitle_object->data.st.x,
                        subtitle_object->data.st.y,
                        subtitle_object->data.st.width,
                        subtitle_object->data.st.height,
                        subtitle_object->data.st.display_width,
                        subtitle_object->data.st.display_height,
                        subtitle_object->data.st.display_window_flag,
                        subtitle_object->data.st.display_window_min_x,
                        subtitle_object->data.st.display_window_max_x,
                        subtitle_object->data.st.display_window_min_y,
                        subtitle_object->data.st.display_window_max_y,
                        subtitle_object->data.st.num_colours,
                        subtitle_object->data.st.zOrder));

    st_pl_create_region.pst_region_info = pst_region_info;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_create_region,
                        sizeof(SUBT_PL_CREATE_REGION),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_CREATE_REGION,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_create_region,
                        sizeof(SUBT_PL_CREATE_REGION),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_CREATE_REGION,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* OSQEASYPOSTSYNC */
    return OK;
}

STATUS GuiDrawTextTrueColor(TAG         region_tag,
                            USHORT      x,
                            USHORT      y,
                            USHORT      width,
                            USHORT      height,
                            const UBYTE string[],
                            const FONT_FORMAT_TRUECOLOUR *font_format)
{
    SUBT_REGION_INFO    *pst_region_info    = (SUBT_REGION_INFO *)region_tag;
    SUBT_TEXT_INFO      *pst_txt_info       = NULL;
    SUBT_PL_DRAW        st_pl_draw          = {0};
    int                 status              = 0;
    int                 returned_payload    = 0;
    uint32_t            ret_ev              = 0;
    uint8_t             string_len          = 0;

    if(INVALID_SLOT == (pst_txt_info = get_free_textdata_slot()))
    {
        PRINTF_ERR(("no free data slot available"));
        return NOT_OK;
    }

    if(OK != (status = attach_txtdata_with_region(pst_region_info, pst_txt_info)))
    {
        PRINTF_ERR(("no free txt data slot available in region info"));
        return NOT_OK;
    }
    pst_region_info->subt_type = SUBTITLE_TYPE_TXT;

    pst_txt_info->in_use      = 1;
    pst_txt_info->region_tag = region_tag;
    pst_txt_info->x          = x;
    pst_txt_info->y          = y;
    pst_txt_info->width      = width;
    pst_txt_info->height     = height;

    if(MAX_DATA_STRING_LENGTH < (string_len = strlen(string)))
    {
        PRINTF_ERR(("incoming string is too big -- string_len %d", string_len));
        return NOT_OK;
    }
    memcpy(pst_txt_info->string, string, strlen(string)); //string buffer already set to 0
    memcpy(&pst_txt_info->font_format, font_format, sizeof(FONT_FORMAT_TRUECOLOUR));

    PRINTF_MSG(("region_tag 0x%X, %d %d %d %d, bufferred -> %s",
                            pst_txt_info->region_tag,
                            pst_txt_info->x,
                            pst_txt_info->y,
                            pst_txt_info->width,
                            pst_txt_info->height,
                            pst_txt_info->string));

    PRINTF_MSG(("%d %d %d %d %d %d %d %d %d - %d %d %d %d %d",
                            pst_txt_info->font_format.point_size,
                            pst_txt_info->font_format.font_style,
                            pst_txt_info->font_format.line_spacing,
                            pst_txt_info->font_format.bg_colour,
                            pst_txt_info->font_format.fg_colour,
                            pst_txt_info->font_format.emphasis_bg,
                            pst_txt_info->font_format.emphasis_fg,
                            pst_txt_info->font_format.scaling_factor,
                            pst_txt_info->font_format.justification,
                            pst_txt_info->font_format.edgeEffect.type,
                            pst_txt_info->font_format.edgeEffect.boarderColor1,
                            pst_txt_info->font_format.edgeEffect.boarderColor2,
                            pst_txt_info->font_format.edgeEffect.boarderThickness_x,
                            pst_txt_info->font_format.edgeEffect.boarderThickness_y));

    PRINTF_MSG(("%d %d %d %d %d %d %d %d %d - %d %d %d %d %d",
                            font_format->point_size,
                            font_format->font_style,
                            font_format->line_spacing,
                            font_format->bg_colour,
                            font_format->fg_colour,
                            font_format->emphasis_bg,
                            font_format->emphasis_fg,
                            font_format->scaling_factor,
                            font_format->justification,
                            font_format->edgeEffect.type,
                            font_format->edgeEffect.boarderColor1,
                            font_format->edgeEffect.boarderColor2,
                            font_format->edgeEffect.boarderThickness_x,
                            font_format->edgeEffect.boarderThickness_y));

    PRINTF_MSG(("sizeof(SUBT_TEXT_INFO) %d, sizeof((SUBT_PL_DRAW)) %d",
                                                         sizeof(SUBT_TEXT_INFO), sizeof(SUBT_PL_DRAW)));
    st_pl_draw.subt_type            = SUBTITLE_TYPE_TXT;
    st_pl_draw.type.pst_txt_info    = pst_txt_info;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_draw,
                        sizeof(SUBT_PL_DRAW),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_DRAW,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_draw,
                        sizeof(SUBT_PL_DRAW),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_DRAW,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* OSQEASYPOSTSYNC */
    return OK;
}

#include <unistd.h>
/******************************************************************************
 *
 *  Function Name : SubCbActionDrawRowDVX
 *  Description   : Wrapper to GuiDrawGraphicObjectRow() to
 *                  assign to funcPtr.
 *  Parameters    : region_tag - handle obtained during GuiCreateGraphicObject().
 *                : x - horizontal position of the object in region.
 *                : y - vertical position of the object in region.
 *                : indata - pointer to object data content.
 *                : width - length of the data content.
 *                : align_buffer - Unused boolean just for prototype
 *                  compatibility.
 *  Returns       : OK if Drawing successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionDrawRowDVX(
                                TAG region_tag,
                                USHORT x,
                                USHORT y,
                                UBYTE *bm_src_data,
                                USHORT width,
                                BOOLEAN align_buffer)
{
    STATUS              status          = OK;
    BYTE                bits_per_pixel;
    COLOUR_DEPTH        colour_depth;
    uint8_t             hscale  = 1,
                        vscale  = 1;
    uint32_t            bm_width,
                        bm_height,
                        buf_offset;
    SUBT_REGION_INFO    *pst_region_info    = (SUBT_REGION_INFO *)region_tag;
    SUBT_BMP_INFO       *pst_bmp_info       = NULL;
    SUBT_PL_DRAW        st_pl_draw          = {0};
    int                 returned_payload    = 0;
    uint32_t            ret_ev              = 0;
    uint8_t             *bpp_buff[5]         =
    {
            "BPP1"
        ,   "BPP2"
        ,   "BPP4"
        ,   "BPP8"
    };

    PRINTF_MSG(("region_tag 0x%X, %d %d %d %d, x %d, y %d, width %d, a_buffer %d",
                            pst_region_info->region_tag,
                            pst_region_info->st_graphic_object.x,
                            pst_region_info->st_graphic_object.y,
                            pst_region_info->st_graphic_object.width,
                            pst_region_info->st_graphic_object.height,
                            x, y, width, align_buffer));

    if(width > MAX_REGION_WIDTH) //max width
    {
        PRINTF_ERR(("Invalid width, bm_width %d", width));
        return NOT_OK;
    }

    if(INVALID_SLOT == (pst_bmp_info = get_free_bmpdata_slot()))
    {
        PRINTF_ERR(("no free data slot available"));
        return NOT_OK;
    }

    if(OK != (status = AttachBmpDataToRegion(pst_region_info, pst_bmp_info)))
    {
        PRINTF_ERR(("no free bmp data slot available in region info"));
        return NOT_OK;
    }
    pst_region_info->subt_type = SUBTITLE_TYPE_BMP;

    pst_bmp_info->in_use        = 1;
    pst_bmp_info->region_tag    = pst_region_info->region_tag;
    pst_bmp_info->x             = x;
    pst_bmp_info->y             = y;
    pst_bmp_info->width         = width;
    pst_bmp_info->height        = 1;

    buf_offset                  = (y * pst_region_info->st_graphic_object.width) + x;
    pst_bmp_info->pdata         = (uint32_t *)(pst_region_info->st_graphic_object.pst_region_buf + buf_offset);

    bm_width        = width;
    bm_height       = 1;
    colour_depth    = THIRTYTWO_BIT_COLOURS;

    //PRINTF_MSG(("num_colours %d, pdata 0x%X", pst_region_info->st_graphic_object.num_colours, pst_bmp_info->pdata));
    switch(pst_region_info->st_graphic_object.num_colours)
    {
        case 2:
            bits_per_pixel = BPP1;
        break;

        case 4:
            bits_per_pixel = BPP2;
        break;

        case 16:
            bits_per_pixel = BPP4;
        break;

        case 256:
            bits_per_pixel = BPP8;
        break;

        default:
            bits_per_pixel = BPP4;
        break;
    }

    /* Decode the bitmap & form the 32bit raw data for each line*/
    {
        uint32_t        inner           = 0;
        const uint8_t   *bm_data        = bm_src_data;
        const uint8_t   *act_bm_data    = NULL;
        uint8_t         *tbm_data       = NULL;
        uint32_t        *scratch_row    = NULL;
        uint32_t        *row_out32      = NULL;
        uint32_t        row_num         = 0;

        if(bits_per_pixel == BPP8) /* Not much to be done in case of BPP8 */
        {
            bm_data = bm_src_data;
        }
        else       /* Prepare 8-bit bitmap data for rendering */
        {
            uint32_t    pixelsPerByte;
            uint8_t     byteRead;
            uint32_t    datalength;
            uint32_t    i, j;

            tbm_data = &bpp8data[0];

            PRINTF_MSG(("bits_per_pixel %d, %s", bits_per_pixel, bpp_buff[bits_per_pixel]));

            /* Get the 8bit data from 1bpp, 2bpp or 4bpp  */
            switch(bits_per_pixel)
            {
                case BPP1:
                {
                    uint32_t width      = bm_width;
                    uint32_t padding    = 0;

                    pixelsPerByte   = 8; /* 8/1 */
                    bm_data         = tbm_data;
                    padding         = (width % pixelsPerByte);

                    if(padding)
                    {
                        padding = (pixelsPerByte-padding);
                    }

                    act_bm_data = bm_src_data;
                    datalength  = ((bm_width+padding)* bm_height)/pixelsPerByte;

                    PRINTF_MSG(("width %d, bm_width %d, bm_height %d, datalength %d", width, bm_width, bm_height, datalength));

                    for(i = 0; i < datalength; i++) /* For each byte */
                    {
                        byteRead = *act_bm_data++;
                        for(j = 0; j< pixelsPerByte && width; j++, width--)
                        {
                            *tbm_data++ = 0x01 & (byteRead>>(7-j));
                        }

                        if(width==0)
                        {
                            width = bm_width;
                        }
                    }
                    bm_data = &bpp8data[0];
                }
                break;

                case BPP2:
                {
                    uint32_t width      = bm_width;
                    uint32_t padding    = 0;

                    pixelsPerByte   = 4; /* BitsPerByte/BitsPerPixel */
                    padding         = (width%pixelsPerByte);

                    if(padding)
                    {
                        padding = pixelsPerByte-padding;
                    }

                    act_bm_data = bm_src_data;
                    datalength  = ((bm_width+padding) * bm_height) / pixelsPerByte;

                    PRINTF_MSG(("width %d, bm_width %d, bm_height %d, datalength %d, padding %d",
                            width, bm_width, bm_height, datalength, padding));

                    for(i = 0; i < datalength; i++) /* For each byte read */
                    {
                        byteRead = *act_bm_data++;
                        for(j = 0; j< pixelsPerByte && width; j++,width--)
                        {
                            *tbm_data++ = 0x03 & (byteRead>>((3-j)*2));
                        }

                        if(width == 0)
                        {
                            width = bm_width;
                        }
                    }
                    bm_data = &bpp8data[0];
                }
                break;

                case BPP4:
                {
                    uint32_t width      = bm_width;
                    uint32_t padding    = 0;

                    pixelsPerByte   = 2; /* 8/4 */
                    padding         = (width%pixelsPerByte);

                    if(padding)
                    {
                        padding = pixelsPerByte - padding;
                    }

                    act_bm_data = bm_src_data;
                    datalength  = ((bm_width+padding)*bm_height)/pixelsPerByte;

                    PRINTF_MSG(("bm_width %d, bm_height %d, padding %d, pixelsPerByte %d, datalength %d", bm_width, bm_height, padding, pixelsPerByte, datalength));

                    for(i = 0; i < datalength ; i++) /* For each byte read */
                    {
                        j           = 0;
                        byteRead    = *act_bm_data++;

                        for(j = 0; (j < pixelsPerByte) && width; j++, width--)
                        {
                            *tbm_data++ = 0x0F & (byteRead>>(j==0?4:0));
                        }

                        if(width==0)
                        {
                            width = bm_width;
                        }
                    }
                    bm_data = &bpp8data[0];
                }
                break;

                default:
                    break;
            }
        }

        //fill the true color value in the pdata
        scratch_row = pst_bmp_info->pdata;
        for(row_num = 0; row_num < bm_height; row_num++)
        {
            row_out32 = scratch_row;

            for(inner = 0; inner < bm_width; inner++)
            {
                static uint32_t argb = 0, index = 0;

                index   = *bm_data++;
                argb    = pst_region_info->st_graphic_object.trueColor[index];
                //argb  = *(((uint32_t *)(pst_region_info->st_graphic_object.trueColor))+(*bm_data++));
                *row_out32++ = argb;
            }
         }
    }
    PRINTF_MSG(("width %d, bm_width %d, pst_bmp_info->width %d", width, bm_width, pst_bmp_info->width));

    st_pl_draw.subt_type            = SUBTITLE_TYPE_BMP;
    st_pl_draw.type.pst_bmp_info    = pst_bmp_info;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_draw,
                        sizeof(SUBT_PL_DRAW),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_DRAW,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_draw,
                        sizeof(SUBT_PL_DRAW),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_DRAW,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* OSQEASYPOSTSYNC */
    return status;
}
/******************************************************************************
 *
 *  Function Name : SubCbActionDrawTextTrueColorDVX
 *  Description   : Wrapper to GuiDrawTextTrueColor() to
 *                  assign to funcPtr.
 *  Parameters    : region_tag - handle obtained during GuiCreateGraphicObject().
 *                : x - horizontal position of the text in the Graphic object.
 *                : y - vertical position of the text in the Graphic object.
 *                : width - width of the text .
 *                : height - height of the text
 *                : string - text string
 *                : font_format - pointer to the font format.
 *  Returns       : OK if Drawing successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionDrawTextTrueColorDVX(
            TAG region_tag,
            USHORT x,
            USHORT y,
            USHORT width,
            USHORT height,
            const UBYTE *string,
            const void *font_format)
{
    STATUS status = NOT_OK;

#ifdef GRAPHICS_DV3_USED
    status = GuiDrawTextTrueColor(region_tag, x, y, width, height,string,(FONT_FORMAT_TRUECOLOUR *)font_format);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionDrawTextTrueColorDVX", "status[%d]", status));
#endif
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetFontHeightDVX
 *  Description   : Wrapper to GraphicObject_GetFontHeight() to
 *                  assign to funcPtr.
 *  Parameters    : height - actual height of the font for a point size.[out]
 *                : font_format - pointer to the font format, containing the point size.
 *  Returns       : OK if successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionGetFontHeightDVX(
            USHORT *height,
            void *font_format)
{
    STATUS status = NOT_OK;

#ifdef CDI
    status = GuiGetFontHeight((FONT_FORMAT_TRUECOLOUR *)font_format, height);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionGetFontHeightDVX", "status[%d]", status));
#endif /* CDI */

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetStringWidthDVX
 *  Description   : Wrapper to GraphicObject_GetStringWidth() to
 *                  assign to funcPtr.
 *  Parameters    : width - actual width of the string [out]
 *                      : string - text string [in]
 *                      : font_format - pointer to the font format.
 *  Returns       : OK if successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionGetStringWidthDVX(
            USHORT *width,
            UBYTE *string,
            void *font_format)
{
    STATUS status = NOT_OK;

#ifdef CDI
    status = GuiGetStringWidth((FONT_FORMAT_TRUECOLOUR *)font_format, string, width);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionGetStringWidthDVX", "status[%d]", status));
#endif /* CDI */

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionShowWindowDVX
 *  Description   : Wrapper to GuiDisplayGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : region_tag - handle obtained during GuiCreateGraphicObject().
 *  Returns       : OK if Display successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionShowWindowDVX(TAG region_tag)
{
    int                 status;
    int                 returned_payload    = 0;
    uint32_t            ret_ev              = 0;
    SUBT_REGION_INFO    *pst_region_info      = (SUBT_REGION_INFO *)region_tag;
    SUBT_PL_DISPLAY     st_pl_display         = {0};

    PRINTF_MSG(("region_tag 0x%X, subt_type %d, %d %d %d %d",
                            pst_region_info->region_tag,
                            pst_region_info->subt_type,
                            pst_region_info->st_graphic_object.x,
                            pst_region_info->st_graphic_object.y,
                            pst_region_info->st_graphic_object.width,
                            pst_region_info->st_graphic_object.height));

    if(pst_region_info->subt_type == SUBTITLE_TYPE_BMP)
    {
        //test code to dump in to file
        //write_data_into_file(pst_region_info);
    }

    st_pl_display.region_tag = region_tag;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_display,
                        sizeof(SUBT_PL_DISPLAY),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_DISPLAY,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_display,
                        sizeof(SUBT_PL_DISPLAY),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_DISPLAY,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* OSQEASYPOSTSYNC */
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionHideWindowDVX
 *  Description   : Wrapper to GraphicObject_HideObject() to
 *                  assign to funcPtr.
 *  Parameters    : region_tag - handle obtained during GuiCreateGraphicObject().
 *  Returns       : OK if Hide successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionHideWindowDVX(TAG region_tag)
{
    int                 status              = NOT_OK,
                        loop                = 0;
    int                 returned_payload    = 0;
    uint32_t            ret_ev              = 0;
    SUBT_PL_HIDE        st_pl_hide          = {0};
    SUBT_REGION_INFO    *pst_region_info      = (SUBT_REGION_INFO *)region_tag;

    PRINTF_MSG(("send data to catis - region_tag 0x%X", region_tag));

    st_pl_hide.region_tag = region_tag;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_hide,
                        sizeof(SUBT_PL_HIDE),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_HIDE,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_hide,
                        sizeof(SUBT_PL_HIDE),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_HIDE,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* OSQEASYPOSTSYNC */
    return status;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionSetZOrderDVX
 *  Description   : Wrapper to GraphicObject_SetZOrder() to
 *                  assign to funcPtr.
 *  Parameters    : region_tag - handle obtained during GuiCreateGraphicObject().
 *                      : zOrder - priority of the window to be set.[in]
 *  Returns       : OK if successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionSetZOrderDVX(TAG region_tag, UBYTE zOrder)
{
    int                 status              = NOT_OK,
                        loop                = 0;
    int                 returned_payload    = 0;
    uint32_t            ret_ev              = 0;
    SUBT_PL_ZORDER      st_pl_zorder        = {0};
    SUBT_REGION_INFO    *pst_region_info    = (SUBT_REGION_INFO *)region_tag;

    PRINTF_MSG(("send data to catis - region_tag 0x%X", region_tag));

    st_pl_zorder.region_tag   = region_tag;
    st_pl_zorder.zorder       = zOrder;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_zorder,
                        sizeof(SUBT_PL_ZORDER),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_HIDE,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_zorder,
                        sizeof(SUBT_PL_ZORDER),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_HIDE,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* OSQEASYPOSTSYNC */
    return status;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionMoveAreaInWindowDVX
 *  Description   : Wrapper to GraphicObject_MoveBlockWithInObjectAndFillColor() to
 *                  assign to funcPtr.
 *  Parameters    : region_tag - handle obtained during GuiCreateGraphicObject().
 *                : source_x - source x position from which the area to be moved in Graphic Object.
 *                : source_y - source y position  from which the area to be moved in Graphic Object.
 *                : source_w - Width of the area to be moved in Graphic Object.
 *                : source_h - Height of the area to be moved in Graphic Object.
 *                : dest_x - destination x position to which the area to be moved in Graphic Object.
 *                : dest_y - destination y position to which the area to be moved in Graphic Object.
 *                : fill_color - After moving the area, the color by which the remaining area to be filled with.
 *  Returns       : OK if Drawing successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionMoveAreaInWindowDVX(
            TAG region_tag,
            USHORT source_x,
            USHORT source_y,
            USHORT source_w,
            USHORT source_h,
            USHORT dest_x,
            USHORT dest_y,
            ULONG fill_color)
{
    int                 status              = NOT_OK;
    int                 returned_payload    = 0;
    int                 inner               = 0,
                        outer               = 0;
    int                 ptr_len             = 0,
                        tmp_cnt             = 0;
    unsigned int        *ptr                = NULL,
                        *ptr_tmp            = NULL;
    uint32_t            ret_ev              = 0;
    SUBT_PL_MOVE        st_pl_move            = {0};
    SUBT_REGION_INFO    *pst_region_info      = (SUBT_REGION_INFO *)region_tag;

    if(NULL == (ptr = (unsigned int *)pst_region_info->st_graphic_object.pst_region_buf))
    {
        PRINTF_ERR(("region buffer is NULL"));
        return status;
    }

    if(NULL == (ptr_tmp = subt_memory_alloc(source_w * source_h * BYTES_PER_PIXEL)))
    {
        PRINTF_ERR(("malloc failure"));
        return status;
    }
    PRINTF_MSG(("region_tag 0x%X, ptr 0x%X, argb 0x%08X, x %d, y %d, w %d, h %d",
                                        region_tag, ptr, fill_color, source_x, source_y, source_w, source_h));

    ptr = ptr + (source_y * pst_region_info->st_graphic_object.width) + source_x;
    //copy to local
    for(outer = 0; outer < source_h; ++outer)
    {
        for(inner = 0; inner < source_w; ++inner)
        {
            ptr_tmp[tmp_cnt]    = ptr[inner];
            ptr[inner]          = fill_color; //ayappanc, validate it again, is for other area also
            ++tmp_cnt;
        }
        ptr = ptr + pst_region_info->st_graphic_object.width;
    }

    ptr = (unsigned int *)pst_region_info->st_graphic_object.pst_region_buf;
    ptr = ptr + (dest_y * pst_region_info->st_graphic_object.width) + dest_y;
    tmp_cnt = 0;
    //update in region buffer
    for(outer = 0; outer < source_h; ++outer)
    {
        for(inner = 0; inner < source_w; ++inner)
        {
            ptr[inner] = ptr_tmp[tmp_cnt];
            ++tmp_cnt;
        }
        ptr = ptr + pst_region_info->st_graphic_object.width;
    }
    subt_memory_free(ptr_tmp); //please check this, how it is missed... TBD

    st_pl_move.region_tag = region_tag;
    st_pl_move.fill_color = fill_color;
    st_pl_move.src_x      = source_x;
    st_pl_move.src_y      = source_y;
    st_pl_move.src_w      = source_w;
    st_pl_move.src_h      = source_h;
    st_pl_move.dst_x      = dest_x;
    st_pl_move.dst_y      = dest_y;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_move,
                        sizeof(SUBT_PL_MOVE),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_MOVE,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_move,
                        sizeof(SUBT_PL_MOVE),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_MOVE,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* #if 0 */
    return status;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDisplayDVX
 *  Description   : Wrapper to GuiDisplayGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject()
 *                : tag_index - Unused pointer just for prototype compatibility
 *  Returns       : OK if displayed successfully, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionDisplayDVX(
                        TAG     area_tag,
                        USHORT  *tag_index)
{
    int                 status;
    int                 returned_payload    = 0;
    uint32_t            ret_ev              = 0;
    SUBT_REGION_INFO    *pst_region_info    = (SUBT_REGION_INFO *)area_tag;
    SUBT_PL_DISPLAY     st_pl_display       = {0};

    PRINTF_MSG(("region_tag 0x%X, subt_type %d, %d %d %d %d",
                            pst_region_info->region_tag,
                            pst_region_info->subt_type,
                            pst_region_info->st_graphic_object.x,
                            pst_region_info->st_graphic_object.y,
                            pst_region_info->st_graphic_object.width,
                            pst_region_info->st_graphic_object.height));

    if(pst_region_info->subt_type == SUBTITLE_TYPE_BMP)
    {
        //test code to dump in to file
        //write_data_into_file(pst_region_info);
    }

    st_pl_display.region_tag = area_tag;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_display,
                        sizeof(SUBT_PL_DISPLAY),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_DISPLAY,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_display,
                        sizeof(SUBT_PL_DISPLAY),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_DISPLAY,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* #if 0 */
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionMoveDVX
 *  Description   :
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject()
 *                : i_HNDRG - Unused region handle just for prototype
 *                  compatibility.
 *                : pg_region - Unused pointer just for prototype compatibility
 *  Returns       : returns NULL_AREA_TAG always.
 *
 *****************************************************************************/
TAG SubCbActionMoveDVX(
            TAG area_tag,
            HNDRG i_HNDRG,
            PG_REGION *pg_region)
{
    /*TODO: Implement the moving of region once it is supported by Graphics*/
    return ((TAG)NULL_AREA_TAG);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionRemoveDVX
 *  Description   : Wrapper to GuiRemoveGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject().
 *  Returns       : OK if remove was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionRemoveDVX(TAG area_tag)
{
    int                 status              = NOT_OK,
                        loop                = 0;
    int                 returned_payload    = 0;
    uint32_t            ret_ev              = 0;
    SUBT_PL_REMOVE      st_pl_remove          = {0};
    SUBT_REGION_INFO    *pst_region_info      = (SUBT_REGION_INFO *)area_tag;

    PRINTF_MSG(("send data to catis - region_tag 0x%X", area_tag));

    if(pst_region_info->st_graphic_object.pst_region_buf)
    {
        subt_memory_free((void *)pst_region_info->st_graphic_object.pst_region_buf);
    }

    if(pst_region_info->subt_type == SUBTITLE_TYPE_TXT)
    {
        SUBT_TEXT_INFO  *pst_txt_tmp = pst_region_info->type.pst_txt_info,
                        *pst_txt_pre = NULL;
        while(pst_txt_tmp)
        {
            pst_txt_pre   = pst_txt_tmp;
            pst_txt_tmp   = pst_txt_tmp->next;

            memset(pst_txt_pre, 0, sizeof(SUBT_TEXT_INFO));
        }
        pst_region_info->type.pst_txt_info = NULL;
    }
    else if(pst_region_info->subt_type == SUBTITLE_TYPE_BMP)
    {
        SUBT_BMP_INFO   *pst_bmp_tmp = pst_region_info->type.pst_bmp_info,
                        *pst_bmp_pre = NULL;
        while(pst_bmp_tmp)
        {
            pst_bmp_pre   = pst_bmp_tmp;
            pst_bmp_tmp   = pst_bmp_tmp->next;

            memset(pst_bmp_pre, 0, sizeof(SUBT_BMP_INFO));
        }
        pst_region_info->type.pst_bmp_info = NULL;
    }
    memset(pst_region_info, 0, sizeof(SUBT_REGION_INFO));

    st_pl_remove.region_tag = area_tag;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_remove,
                        sizeof(SUBT_PL_REMOVE),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_REMOVE,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_remove,
                        sizeof(SUBT_PL_REMOVE),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_REMOVE,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* #if 0 */
    return status;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionClearDVX
 *  Description   : Wrapper to GuiClearGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : region_tag - handle obtained during GuiCreateGraphicObject().
 *                : bg_colour - value for the backround colour.
 *  Returns       : OK if clear was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionClearDVX(
                TAG region_tag,
                UBYTE bg_colour)
{
    int                 status              = NOT_OK;
    int                 returned_payload    = 0;
    int                 loop                = 0;
    int                 ptr_len             = 0;
    unsigned int        *ptr                = NULL;
    uint32_t            ret_ev              = 0;
    SUBT_PL_CLEAR       st_pl_clear          = {0};
    SUBT_REGION_INFO    *pst_region_info    = (SUBT_REGION_INFO *)region_tag;

    PRINTF_MSG(("send data to catis - region_tag 0x%X, bg_colour %d, argb 0x%08X",
                                    region_tag, bg_colour, pst_region_info->st_graphic_object.trueColor[bg_colour]));

    ptr     = (unsigned int *)pst_region_info->st_graphic_object.pst_region_buf;
    ptr_len = pst_region_info->st_graphic_object.width * pst_region_info->st_graphic_object.height;

    if(ptr == NULL)
    {
        PRINTF_ERR(("region buffer is NULL"));
        return status;
    }

    //clear the data
    for(loop = 0; loop < ptr_len; ++loop)
    {
        ptr[loop] = pst_region_info->st_graphic_object.trueColor[bg_colour];
    }

    if(pst_region_info->subt_type == SUBTITLE_TYPE_TXT)
    {
        SUBT_TEXT_INFO  *pst_txt_tmp = pst_region_info->type.pst_txt_info,
                        *pst_txt_pre = NULL;
        while(pst_txt_tmp)
        {
            pst_txt_pre   = pst_txt_tmp;
            pst_txt_tmp   = pst_txt_tmp->next;

            memset(pst_txt_pre, 0, sizeof(SUBT_TEXT_INFO));
        }
        pst_region_info->type.pst_txt_info = NULL;
    }
    else if(pst_region_info->subt_type == SUBTITLE_TYPE_BMP)
    {
        SUBT_BMP_INFO   *pst_bmp_tmp = pst_region_info->type.pst_bmp_info,
                        *pst_bmp_pre = NULL;
        while(pst_bmp_tmp)
        {
            pst_bmp_pre   = pst_bmp_tmp;
            pst_bmp_tmp   = pst_bmp_tmp->next;

            memset(pst_bmp_pre, 0, sizeof(SUBT_BMP_INFO));
        }
        pst_region_info->type.pst_bmp_info = NULL;
    }

    st_pl_clear.region_tag    = region_tag;
    st_pl_clear.bg_color      = pst_region_info->st_graphic_object.trueColor[bg_colour];

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_clear,
                        sizeof(SUBT_PL_CLEAR),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_CLEAR,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_clear,
                        sizeof(SUBT_PL_CLEAR),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_CLEAR,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* #if 0 */
    return status;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionFillColorDVX
 *  Description   : Wrapper to GraphicObject_FillRectInObject() to
 *                  assign to funcPtr.
 *  Parameters    : region_tag - handle obtained during GuiCreateGraphicObject().
 *                : x - x position from which the fill to be performed in Graphic Object.
 *                : y - y position  from which the fill to be performed in Graphic Object.
 *                : w - Width of the area to be filled with color in Graphic Object.
 *                : h - Height of the area to be filled with color in Graphic Object.
 *                : fill_color - the color by which the area to be filled with.
 *  Returns       : OK if clear was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionFillRectDVX(
                TAG region_tag,
                USHORT x,
                USHORT y,
                USHORT w,
                USHORT h,
                ULONG fill_color)
{
    int                 status              = NOT_OK;
    int                 returned_payload    = 0;
    int                 inner               = 0,
                        outer               = 0;
    int                 ptr_len             = 0;
    unsigned int        *ptr                = NULL;
    uint32_t            ret_ev              = 0;
    SUBT_PL_FILL_RECT   st_pl_fillrect      = {0};
    SUBT_REGION_INFO    *pst_region_info    = (SUBT_REGION_INFO *)region_tag;

    ptr     = (unsigned int *)pst_region_info->st_graphic_object.pst_region_buf;
    ptr_len = pst_region_info->st_graphic_object.width * pst_region_info->st_graphic_object.height;

    PRINTF_MSG(("region_tag 0x%X, ptr 0x%X, argb 0x%08X, x %d, y %d, w %d, h %d",
                                            region_tag, ptr, fill_color, x, y, w, h));
    if(ptr == NULL)
    {
        PRINTF_ERR(("region buffer is NULL"));
        return status;
    }

    ptr = ptr + (y * pst_region_info->st_graphic_object.width) + x;

    for(outer = 0; outer < h; ++outer)
    {
        for(inner = 0; inner < w; ++inner)
        {
            ptr[inner] = fill_color;
        }
        ptr = ptr + pst_region_info->st_graphic_object.width;
    }

    st_pl_fillrect.region_tag = region_tag;
    st_pl_fillrect.fill_color = fill_color;

    st_pl_fillrect.x  = x;
    st_pl_fillrect.y  = y;
    st_pl_fillrect.w  = w;
    st_pl_fillrect.h  = h;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_fillrect,
                        sizeof(SUBT_PL_FILL_RECT),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_FILL_RECT,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_fillrect,
                        sizeof(SUBT_PL_FILL_RECT),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_FILL_RECT,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* #if 0 */
    return status;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetBPPDVX
 *  Description   : Wrapper to GuiGetGraphicObjectBPP() to
 *                  assign to funcPtr.
 *  Parameters    : region_tag - handle obtained during GuiCreateGraphicObject().
 *                : bits_per_pixel - pointer to carry bits per pixel information
 *  Returns       : OK if Get BPP successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionGetBPPDVX(
                TAG region_tag,
                BPP *bits_per_pixel)
{
    SUBT_REGION_INFO *pst_region_info = (SUBT_REGION_INFO *)region_tag;

    switch(pst_region_info->st_graphic_object.num_colours)
    {
        case 4:
            *bits_per_pixel = BPP2;
        break;

        case 16:
            *bits_per_pixel = BPP4;
        break;

        case 256:
            *bits_per_pixel = BPP8;
        break;

        default:
            *bits_per_pixel = BPP4;
        break;
    }

    PRINTF_MSG(("num_colours %d, *bits_per_pixel %d", pst_region_info->st_graphic_object.num_colours, *bits_per_pixel));
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCalcDelayDVX
 *  Description   : Wrapper to add correction offset to subtitle PTS value.
 *  Parameters    : signed_diff - pointer to hold the calculated value.
 *  Returns       : NOT_OK if signed_diff ptr == NULL, otherwise returns OK.
 *
 *****************************************************************************/
STATUS SubCbActionCalcDelayDVX(long *signed_diff)
{
    STATUS status = NOT_OK;

    if(NULL != signed_diff)
    {
       /*
        * Dont reduce this offset value to 4 from 10. If this offset is 10
        * then subtitle page missing is happening with TC-HD subtitle stream.
        */
        (*signed_diff) -= EXTENDED_OFFSET;
        status = OK;
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                            "SubCbActionCalcDelayDVX", "status[%d]", status));

    }
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCompPopulateDVX
 *  Description   : Wrapper to GuiPopulateCompositeGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject()
 *                : tag_index - pointer to keep track of number objects
 *                  populated in one go.
 *  Returns       : OK if populate was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionCompPopulateDVX(
                TAG area_tag,
                USHORT *tag_index)
{
    uint16_t composite_go_index = 0;
    STATUS status = NOT_OK;

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionCompPopulateDVX", "Called"));
    if(NULL != tag_index)
    {
        composite_go_index = (*tag_index);
        status = GuiPopulateCompositeGraphicObject(area_tag, composite_go_index);
        (*tag_index)++;
    }

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionCompPopulateDVX", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCompDisplayDVX
 *  Description   : Wrapper to GuiDisplayCompositeGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : None.
 *  Returns       : OK if composite display was successful,
 *                  otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionCompDisplayDVX(void)
{
    STATUS status = NOT_OK;

    status = GuiDisplayCompositeGraphicObject();
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionCompDisplayDVX", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCompResetDVX
 *  Description   : Wrapper to GuiResetCompositeGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : None.
 *  Returns       : OK if composite reset was successful,
 *                  otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionCompResetDVX(void)
{
    STATUS status = NOT_OK;

    status = GuiResetCompositeGraphicObject();
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionCompResetDVX", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionFillColourDummyDV2
 *  Description   : This function will be called to fill background colour.
 *
 *  Parameters    : region_tag
 *                  colourInARGB
 *  Returns       :
 *
 *****************************************************************************/

STATUS SubCbActionFillColourDVX(TAG region_tag, ULONG colourInARGB)
{
    int                 status              = NOT_OK;
    int                 returned_payload    = 0;
    int                 loop                = 0;
    int                 ptr_len             = 0;
    unsigned int        *ptr                = NULL;
    uint32_t            ret_ev              = 0;
    SUBT_PL_FILL_COLOR  st_pl_fillcolor     = {0};
    SUBT_REGION_INFO    *pst_region_info    = (SUBT_REGION_INFO *)region_tag;

    PRINTF_MSG(("send data to catis - region_tag 0x%X, InARGB 0x%08X", region_tag, colourInARGB));

    ptr     = (unsigned int *)pst_region_info->st_graphic_object.pst_region_buf;
    ptr_len = pst_region_info->st_graphic_object.width * pst_region_info->st_graphic_object.height;

    if(ptr == NULL)
    {
        PRINTF_ERR(("region buffer is NULL"));
        return status;
    }

    //fill color
    for(loop = 0; loop < ptr_len; ++loop)
    {
        ptr[loop] = colourInARGB;
    }

    st_pl_fillcolor.region_tag    = region_tag;
    st_pl_fillcolor.bg_color      = colourInARGB;

/* aychella/22Jan2019 - For testing */
#ifdef OSQEASYPOSTSYNC
    if(OK != (status = OSQEasyPostSync(&st_pl_fillcolor,
                        sizeof(SUBT_PL_FILL_COLOR),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_FILL_COLOR,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload))))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSync %d", status));
    }
#else
    if(OK != (status = OSQEasyPostSyncTimeout(&st_pl_fillcolor,
                        sizeof(SUBT_PL_FILL_COLOR),
                        SUBT_DATAPUSH_EV_QUEUE,
                        0,
                        0,
                        SUBT_EV_FILL_COLOR,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        0)))
    {
        PRINTF_ERR(("error in posting - OSQEasyPostSyncTimeout %d", status));
    }
#endif /* #if 0 */
    return status;
}

/******************************************************************************
 *
 *  Function Name : SetSubtitleActionCallback
 *  Description   : Assigns appropriate interface API to generic function
 *                  pointer mechanism depending on the status of enable_ias,
 *                  iapp_running &  enable_multigo.
 *
 *  Parameters    : None.
 *  Returns       : None.
 *
 *****************************************************************************/
void SetSubtitleActionCallback(void)
{
    uint32_t enable_ias = IsInteractiveSubtitleEnabled();
    BOOLEAN iapp_running = IsInteractiveAppRunning();
    BOOLEAN enable_multigo = IsMultiple_GO_ForSubtitlesEnabled();

    printf("CAN : SetSubtitleActionCallback : init\n");

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetSubtitleActionCallback", "Called"));
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetSubtitleActionCallback", "enable_interactive_apps_subtitles[%d]", enable_ias));
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetSubtitleActionCallback", "interactiveapp_running[%d]", iapp_running));
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetSubtitleActionCallback", "enable_multiple_go_for_subtitles[%d]", enable_multigo));

    Init_SubtInterfaceModule();

    if((GetNativeRenderSupport() == TRUE) && (iapp_running == TRUE) && enable_ias)
    {
        /*
         * Case: Latest CORE with Latest Graphics in DV3-HD asset in CDI platform
         * Native Rendering of subtitle
         */
        sub_cb_actions.SubCbActionCreate            = SubCbActionCreateDVX;
        sub_cb_actions.SubCbActionDrawRow           = SubCbActionDrawRowDVX;
        sub_cb_actions.SubCbActionDisplay           = SubCbActionDisplayDVX;
        sub_cb_actions.SubCbActionMove              = SubCbActionMoveDVX;                       //not required
        sub_cb_actions.SubCbActionRemove            = SubCbActionRemoveDVX;
        sub_cb_actions.SubCbActionClear             = SubCbActionClearDVX;
        sub_cb_actions.SubCbActionGetBPP            = SubCbActionGetBPPDVX;
        sub_cb_actions.SubCbActionCalcDelay         = SubCbActionCalcDelayDVX;                  // revisit
        sub_cb_actions.SubCbActionCompPopulate      = SubCbActionDisplayDVX;
        sub_cb_actions.SubCbActionFillColour        = SubCbActionFillColourDVX;
        sub_cb_actions.SubCbActionDrawTextTrueColor = SubCbActionDrawTextTrueColorDVX;
        sub_cb_actions.SubCbActionMoveAreaInWindow  = SubCbActionMoveAreaInWindowDVX;
        sub_cb_actions.SubCbActionGetFontHeight     = SubCbActionGetFontHeightDVX;              // tbd
        sub_cb_actions.SubCbActionGetStringWidth    = SubCbActionGetStringWidthDVX;             // tbd
        sub_cb_actions.SubCbActionShowWindow        = SubCbActionShowWindowDVX;
        sub_cb_actions.SubCbActionHideWindow        = SubCbActionHideWindowDVX;
        sub_cb_actions.SubCbActionSetZOrder         = SubCbActionSetZOrderDVX;
        sub_cb_actions.SubCbActionFillRect          = SubCbActionFillRectDVX;
        /*
         * In Native rendering supported graphics, all deprecated API's
         * (composite object related) were Removed. So,
         * Assigned Stub instead of NULL, to avoid crashing
         */
        sub_cb_actions.SubCbActionCompDisplay = SubCbActionCompDisplayDummyDVX;
        sub_cb_actions.SubCbActionCompReset = SubCbActionResetDummyDVX;

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetSubtitleActionCallback", "DV3-Native Rendering Interface Associated"));
    }
    else if ((GetNativeRenderSupport() == FALSE) && (iapp_running == TRUE) && enable_ias)
    {
        /*
        * Case : Latest CORE with Old Graphics (No Native Rendering support),
        *        Latest CORE with Latest Graphics (SD Asset Projects only)
        *        DV2 iApp rendering case also.
        * iApp manages subtitle display. So, continue the flow as it is
        * Which we had before refactoring.
        */
        sub_cb_actions.SubCbActionCreate            = SubCbActionCreateDVX;
        sub_cb_actions.SubCbActionDrawRow           = SubCbActionDrawRowDVX;
        sub_cb_actions.SubCbActionDisplay           = SubCbActionDisplayDVX;
        sub_cb_actions.SubCbActionMove              = SubCbActionMoveDVX;
        sub_cb_actions.SubCbActionRemove            = SubCbActionRemoveDVX;
        sub_cb_actions.SubCbActionClear             = SubCbActionClearDVX;
        sub_cb_actions.SubCbActionGetBPP            = SubCbActionGetBPPDVX;
        sub_cb_actions.SubCbActionCalcDelay         = SubCbActionCalcDelayDVX;
        sub_cb_actions.SubCbActionFillColour        = SubCbActionFillColourDVX;
        sub_cb_actions.SubCbActionDrawTextTrueColor = SubCbActionDrawTextTrueColorDummyDVX;
        sub_cb_actions.SubCbActionMoveAreaInWindow  = SubCbActionMoveAreaInWindowDummyDVX;
        sub_cb_actions.SubCbActionGetFontHeight     = SubCbActionGetFontHeightDummyDVX;
        sub_cb_actions.SubCbActionGetStringWidth    = SubCbActionGetStringWidthDummyDVX;
        sub_cb_actions.SubCbActionShowWindow        = SubCbActionShowWindowDummyDVX;
        sub_cb_actions.SubCbActionHideWindow        = SubCbActionHideWindowDummyDVX;
        sub_cb_actions.SubCbActionSetZOrder         = SubCbActionSetZOrderDummyDVX;
        sub_cb_actions.SubCbActionFillRect          = SubCbActionFillRectDummyDVX;

        if (enable_multigo == TRUE)
        {
            sub_cb_actions.SubCbActionCompPopulate  = SubCbActionCompPopulateDVX;
            sub_cb_actions.SubCbActionCompDisplay   = SubCbActionCompDisplayDVX;
            sub_cb_actions.SubCbActionCompReset     = SubCbActionCompResetDVX;
        }
        else
        {
            /* core_config_params.enable_multiple_go_for_subtitles == FALSE */
            sub_cb_actions.SubCbActionCompPopulate  = SubCbActionDisplayDVX;

            /* Assigned Stub instead of NULL, to avoid crashing */
            sub_cb_actions.SubCbActionCompDisplay   = SubCbActionCompDisplayDummyDVX;
            sub_cb_actions.SubCbActionCompReset     = SubCbActionResetDummyDVX;
        }
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetSubtitleActionCallback", "iAPP Interface Associated"));
    }
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetSubtitleActionCallback", "status[%d]", OK));
}

/******************************************************************************
 *
 *  Function Name : SetNativeRenderSupport
 *  Description   : Sets the Native render support status of Graphics.
 *
 *  Parameters    : status - Set TRUE to f_is_native_render if the graphics
 *                  supports Native rendering, Otherwise FALSE.
 *  Returns       : None.
 *
 *****************************************************************************/
void SetNativeRenderSupport(void)
{
    if(GuiIsNativeRenderSupported() == OK)
    {
        f_sub_native_render_ = TRUE;
    }
    else
    {
        f_sub_native_render_ = FALSE;
    }
}

/******************************************************************************
 *
 *  Function Name : GetNativeRenderSupport
 *  Description   : Returns Native render support status of Graphics
 *  Parameters    : None.
 *  Returns       : TRUE if the graphics supports Native rendering.
 *                  Otherwise FALSE.
 *
 *****************************************************************************/
BOOLEAN GetNativeRenderSupport(void)
{
    return (f_sub_native_render_);
}

/* aychella/20Apr2018 - For testing */
#if 0
header[00] = 0x42
header[01] = 0x4D 	2 bytes - signature

header[02] = 0x96
header[03] = 0x7A
header[04] = 0x02
header[05] = 0x00 	4 bytes - image_size(header + data)

header[06] = 0x00
header[07] = 0x00
header[08] = 0x00
header[09] = 0x00 	4 bytes - reserved

header[10] = 0x36
header[11] = 0x00
header[12] = 0x00
header[13] = 0x00 	4 bytes - offset to start of image data in bytes

header[14] = 0x28
header[15] = 0x00
header[16] = 0x00
header[17] = 0x00 	4 bytes - BITMAPINFOHEADER

header[18] = 0x44
header[19] = 0x02
header[20] = 0x00
header[21] = 0x00 	4 bytes - width

header[22] = 0x46
header[23] = 0x00
header[24] = 0x00
header[25] = 0x00 	4 bytes - height

header[26] = 0x01
header[27] = 0x00 2 bytes - number of planes in the image, must be 1

header[28] = 0x20
header[29] = 0x00 	2 bytes - number of bits per pixel (1, 4, 8, or 24)

header[30] = 0x00
header[31] = 0x00
header[32] = 0x00
header[33] = 0x00 	4 bytes - compression types

header[34] = 0x60
header[35] = 0x7A
header[36] = 0x02
header[37] = 0x00 	4 bytes - raw data size

header[38] = 0x00
header[39] = 0x00
header[40] = 0x00
header[41] = 0x00 	4 bytes - horizontal resolution in pixels per meter (unreliable)

header[42] = 0x00
header[43] = 0x00
header[44] = 0x00
header[45] = 0x00 	4 bytes - vertical resolution in pixels per meter (unreliable)

header[46] = 0x00
header[47] = 0x00
header[48] = 0x00
header[49] = 0x00 	4 bytes - number of colors in image, or zero

header[50] = 0x00
header[51] = 0x00
header[52] = 0x00
header[53] = 0x00 	4 bytes - number of important colors, or zero
#endif /* #if 0 */

#define BMP_HEADER_SIZE     54
void write_data_into_file(SUBT_REGION_INFO *pst_region_info)
{
    int                     loop            = 0;
    static  int             file_no         = 1;
    static  unsigned char   file_raw[15]   = {0};
    static  unsigned char   file_bmp[15]   = {0};

    FILE        *fd_bmp         = NULL,
                *fd_raw         = NULL;
    uint32_t    written_len_1   = 0,
                written_len_2   = 0,
                data_length     = 0,
                data_hdr_length = 0;
    unsigned char        *ptr = NULL;
    uint8_t     bmp_header[BMP_HEADER_SIZE] =
    {
        0x42, 0x4D, 0xCC, 0xCC, 0xCC, 0xCC, 0x00, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x00, 0x28, 0x00,
        0x00, 0x00, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0x01, 0x00, 0x20, 0x00, 0x00, 0x00,
        0x00, 0x00, 0xCC, 0xCC, 0xCC, 0xCC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };

    sprintf(file_raw, "%03d", file_no);
    sprintf(file_bmp, "%03d.bmp", file_no);
    ++file_no;

	if(NULL == (fd_raw = fopen(file_raw, "wb")))
	{
		PRINTF_ERR(("file open in wb+ failed"));
		return NOT_OK;
	}

	if(!pst_region_info->st_graphic_object.pst_region_buf)
	{
		PRINTF_ERR(("Null pointer"));
		return NOT_OK;
	}

	data_length     = pst_region_info->st_graphic_object.width * pst_region_info->st_graphic_object.height * BYTES_PER_PIXEL;
	written_len_2 = fwrite((void *)pst_region_info->st_graphic_object.pst_region_buf,
	                        1,
	                        data_length,
	                        fd_raw);

    PRINTF_MSG(("file_name %s, written_len %d, data_length %d, w %d, h %d",
            file_raw,
            written_len_2,
            data_length,
            pst_region_info->st_graphic_object.width,
            pst_region_info->st_graphic_object.height));

    /* aychella/24Apr2018 - For testing */
#if 0
	if(NULL == (fd_bmp = fopen(file_bmp, "wb")))
	{
		PRINTF_ERR(("file open in wb+ failed"));
		return NOT_OK;
	}
	data_hdr_length = data_length + BMP_HEADER_SIZE;

	bmp_header[2] = (data_hdr_length & 0x000000FF);
	bmp_header[3] = (data_hdr_length & 0x0000FF00) >> 8;
	bmp_header[4] = (data_hdr_length & 0x00FF0000) >> 16;
	bmp_header[5] = (data_hdr_length & 0xFF000000) >> 24;

	bmp_header[18] = (pst_region_info->st_graphic_object.width & 0x000000FF);
	bmp_header[19] = (pst_region_info->st_graphic_object.width & 0x0000FF00) >> 8;
	bmp_header[20] = 0x00;
	bmp_header[21] = 0x00;

	bmp_header[22] = (pst_region_info->st_graphic_object.height & 0x000000FF);
	bmp_header[23] = (pst_region_info->st_graphic_object.height & 0x0000FF00) >> 8;
	bmp_header[24] = 0x00;
	bmp_header[25] = 0x00;

	bmp_header[34] = (data_length & 0x000000FF);
	bmp_header[35] = (data_length & 0x0000FF00) >> 8;
	bmp_header[36] = (data_length & 0x00FF0000) >> 16;
	bmp_header[37] = (data_length & 0xFF000000) >> 24;


	written_len_1 = fwrite((void *)bmp_header, 1, BMP_HEADER_SIZE, fd_bmp);
    ptr = (unsigned char *)pst_region_info->st_graphic_object.pst_region_buf;
    for(loop = 0; loop < data_length; ++loop)
    {
	    fwrite((void *)&ptr[(data_length - 1) - loop],
	                        1,
	                        1,
	                        fd_bmp);
        ++written_len_2;
    }

    PRINTF_MSG(("file_name %s, written_len_1_2 %d %d, 0x%X, 0x%X, w %d, h %d",
            file_raw,
            written_len_1,
            written_len_2,
            data_length,
            data_hdr_length,
            pst_region_info->st_graphic_object.width,
            pst_region_info->st_graphic_object.height));
#endif /* #if 0 */

    if(fd_raw)
    {
       fclose(fd_raw);
    }

    if(fd_bmp)
    {
       fclose(fd_bmp);
    }
}

unsigned char *ptr[12] =
{
        "SUBT_EV_NONE"
    ,   "SUBT_EV_CREATE_REGION"
    ,   "SUBT_EV_DRAW"
    ,   "SUBT_EV_DISPLAY"
    ,   "SUBT_EV_CLEAR"
    ,   "SUBT_EV_FILL_COLOR"
    ,   "SUBT_EV_REMOVE"
    ,   "SUBT_EV_HIDE"
    ,   "SUBT_EV_FILL_RECT"
    ,   "SUBT_EV_ZORDER"
    ,   "SUBT_EV_MOVE"
};

int is_it_subt_datapush_ev_queue(unsigned int ptr_q)
{
    if(ptr_q == (unsigned int)SUBT_DATAPUSH_EV_QUEUE)
    {
        return 1;
    }
    return 0;
}

int print_timetaken_2_process_event(ULONG msg_ev, unsigned int time_in_milli)
{
    PRINTF_ERR(("%d milliseconds to proceess event %d %s", time_in_milli, msg_ev, ptr[msg_ev]));
}

#define MAX_FILE_NAME   128

typedef struct _Mutexinfo_t
{
    OS_EVENT        *os_event;
    unsigned char   task_id;
    unsigned char   locked_count;

    unsigned int    init_line_no;
    unsigned char   init_file[MAX_FILE_NAME + 1];

    unsigned int    lock_line_no;
    unsigned char   lock_file[MAX_FILE_NAME + 1];

}Mutex_t;

unsigned int Subt_Mutex_Lock(Mutex_t* MutexInfo);
unsigned int Subt_Mutex_Unlock(Mutex_t* MutexInfo);

#ifdef ENABLE_SUBT_MEMORY_TRACE
#define HEADER_SIZE                 4
#define FOOTER_SIZE                 4

//#define MAX_FILE_NAME             128
#define MAX_NO_OF_SUBT_MEM_TRACER   100
unsigned int subt_mem_tracer_allocated_slots;

typedef struct _tag_subt_memory_trace
{
    unsigned int    in_use;
    unsigned int    count;
    unsigned int    index;
    unsigned char   file_name[MAX_FILE_NAME + 2];
    unsigned int    line;
    int             act_req_size;
    int             request_size;
    void            *ptr_returned;
    unsigned int    *ptr_header;
    unsigned int    *ptr_footer;

} subt_memory_trace;

Mutex_t             *subt_mem_tracer_mutex;
subt_memory_trace   subt_mem_tracer[MAX_NO_OF_SUBT_MEM_TRACER];

subt_memory_trace* subt_mem_tracer_get_free_slot(void)
{
    int                 loop            = 0,
                        status          = 0;
    subt_memory_trace   *pst_mem_trace  = NULL;

    Subt_Mutex_Lock(subt_mem_tracer_mutex);
    for(loop = 0; loop < MAX_NO_OF_SUBT_MEM_TRACER; ++loop)
    {
        if(!subt_mem_tracer[loop].in_use)
        {
            subt_mem_tracer[loop].in_use = TRUE;
            subt_mem_tracer[loop].index  = loop;
            pst_mem_trace = &subt_mem_tracer[loop];
            ++subt_mem_tracer_allocated_slots;
            break;
        }
    }
    Subt_Mutex_Unlock(subt_mem_tracer_mutex);

    return pst_mem_trace;
}

void subt_mem_tracer_release_slot(subt_memory_trace *pst_mem_trace)
{
    Subt_Mutex_Lock(subt_mem_tracer_mutex);

    pst_mem_trace->in_use = FALSE;

    free(pst_mem_trace->ptr_header);
    --subt_mem_tracer_allocated_slots;

    pst_mem_trace->ptr_header   = NULL;
    pst_mem_trace->ptr_footer   = NULL;
    pst_mem_trace->ptr_returned = NULL;

    Subt_Mutex_Unlock(subt_mem_tracer_mutex);
}

subt_memory_trace* subt_mem_tracer_get_match_slot(void *ptr)
{
    int                 loop            = 0;
    subt_memory_trace   *pst_mem_trace  = NULL;

    if(NULL == subt_mem_tracer_mutex)
    {
        unsigned int *ptr = NULL;

        PRINTF_ERR(("this should not happen, box about to crash"));
        sleep(5);
        *ptr = 0x12345 / 0;
    }

    Subt_Mutex_Lock(subt_mem_tracer_mutex);
    for(loop = 0; loop < MAX_NO_OF_SUBT_MEM_TRACER; ++loop)
    {
        if(subt_mem_tracer[loop].in_use && (subt_mem_tracer[loop].ptr_returned == ptr))
        {
            pst_mem_trace = &subt_mem_tracer[loop];
            break;
        }
    }
    Subt_Mutex_Unlock(subt_mem_tracer_mutex);

    if(pst_mem_trace == NULL)
    {
        PRINTF_ERR(("memory tracer [0x%X] slot not available, %d %d", ptr, loop, MAX_NO_OF_SUBT_MEM_TRACER));
    }

    if(pst_mem_trace == NULL)
    {
        unsigned int *ptr = NULL;

        subt_mem_tracer_print_slots();

        PRINTF_ERR(("this should not happen, box about to crash"));
        sleep(5);
        *ptr = 0x12345 / 0;
    }
    return pst_mem_trace;
}

void subt_mem_tracer_print_no_allocated_slots(void)
{
    Subt_Mutex_Lock(subt_mem_tracer_mutex);
    PRINTF_ERR(("subt_mem_tracer_allocated_slots %d", subt_mem_tracer_allocated_slots));
    Subt_Mutex_Unlock(subt_mem_tracer_mutex);
}

void subt_mem_tracer_print_slots(void)
{
    int                 loop            = 0;
    subt_memory_trace   *ptr_mem_trace  = NULL;

    if(NULL == subt_mem_tracer_mutex)
    {
        PRINTF_ERR(("mutex not initialised"));
        return;
    }

    Subt_Mutex_Lock(subt_mem_tracer_mutex);

    for(loop = 0; loop < MAX_NO_OF_SUBT_MEM_TRACER; ++loop)
    {
        if(subt_mem_tracer[loop].in_use)
        {
            ptr_mem_trace = &subt_mem_tracer[loop];

            PRINTF_ERR(("count %05d, index %03d, from->%d %s, hp 0x%X, fp 0x%X, rp 0x%X, size %d, 0x%X 0x%X",
                    ptr_mem_trace->count,
                    loop,
                    ptr_mem_trace->line,
                    ptr_mem_trace->file_name,
                    ptr_mem_trace->ptr_header,
                    ptr_mem_trace->ptr_footer,
                    ptr_mem_trace->ptr_returned,
                    ptr_mem_trace->request_size,
                    *(ptr_mem_trace->ptr_header),
                    *(ptr_mem_trace->ptr_footer)));
        }
    }
    Subt_Mutex_Unlock(subt_mem_tracer_mutex);

    return;
}

void subt_mem_tracer_check_mem_overflow(void)
{
    if(NULL == subt_mem_tracer_mutex)
    {
        PRINTF_ERR(("mutex not initialised"));
        return;
    }

    Subt_Mutex_Lock(subt_mem_tracer_mutex);
    {
        int                 loop            = 0;
        subt_memory_trace   *ptr_mem_trace  = NULL;

        for(loop = 0; loop < MAX_NO_OF_SUBT_MEM_TRACER; ++loop)
        {
            if(subt_mem_tracer[loop].in_use)
            {
                ptr_mem_trace = &subt_mem_tracer[loop];

                if((*(ptr_mem_trace->ptr_header) != 0xDEADBEAF) || (*(ptr_mem_trace->ptr_footer) != 0xDEADBEAF))
                {
                    unsigned int *ptr = NULL;

                    PRINTF_ERR(("mem corrupted - count %05d, index %03d, from->%d %s, hp 0x%X, fp 0x%X, rp 0x%X, size %d, 0x%X 0x%X",
                            ptr_mem_trace->count,
                            ptr_mem_trace->index,
                            ptr_mem_trace->line,
                            ptr_mem_trace->file_name,
                            ptr_mem_trace->ptr_header,
                            ptr_mem_trace->ptr_footer,
                            ptr_mem_trace->ptr_returned,
                            ptr_mem_trace->request_size,
                            *(ptr_mem_trace->ptr_header),
                            *(ptr_mem_trace->ptr_footer)));

                    //sleep(5);
                    //*ptr = 0x12345 / 0;
                }
            }
        }
    }
    Subt_Mutex_Unlock(subt_mem_tracer_mutex);

    return;
}
#endif //ENABLE_SUBT_MEMORY_TRACE

void subt_mem_tracer_mutex_init(void)
{
#ifdef ENABLE_SUBT_MEMORY_TRACE
    PRINTF_ERR(("init"));

    if(NULL == subt_mem_tracer_mutex)
    {
        if(NULL == (subt_mem_tracer_mutex = malloc(sizeof(Mutex_t))))
        {
            PRINTF_ERR(("malloc failed"));
            return NOT_OK;
        }
        else if(NULL == (subt_mem_tracer_mutex->os_event = (OS_EVENT *)OSSemCreate(1)))
        {
            PRINTF_ERR(("semaphore create failed"));
            return NOT_OK;
        }
        subt_mem_tracer_mutex->task_id      = 0xFF;
        subt_mem_tracer_mutex->locked_count = 0U;
    }
#endif //ENABLE_SUBT_MEMORY_TRACE
}

#define BYTES_PER_WORD  4

#ifdef ENABLE_SUBT_MEMORY_TRACE
void* subt_memory_alloc_dbg(unsigned int req_size, unsigned int line, unsigned char *file)
#else
void* subt_memory_alloc(unsigned int req_size)
#endif //ENABLE_SUBT_MEMORY_TRACE
{
    unsigned int    *ptr_header     = NULL;
    unsigned int    *ptr_footer     = NULL;
    unsigned int    *ptr_return     = NULL;
    unsigned int    mod_req_size    = ((req_size + 3) & 0xFFFFFFFC);
    unsigned int    tot_size        = mod_req_size;
    static unsigned int count       = 0;

#ifdef ENABLE_SUBT_MEMORY_TRACE
    subt_memory_trace   *ptr_mem_trace     = NULL;
    tot_size = HEADER_SIZE + mod_req_size + FOOTER_SIZE;
#endif //ENABLE_SUBT_MEMORY_TRACE

    if(NULL == (ptr_return = ptr_header = malloc(tot_size)))
    {
        PRINTF_ERR(("malloc failed for tot_size %d", tot_size));
        return NULL;
    }

#ifdef ENABLE_SUBT_MEMORY_TRACE
    if(NULL == (ptr_mem_trace = subt_mem_tracer_get_free_slot()))
    {
        PRINTF_ERR(("memory tracer slot not available for size %d from %d %s",
                                                                    mod_req_size, line, file));
        subt_mem_tracer_print_slots();
        return NULL;
    }
    ptr_footer  = (unsigned int *)(((unsigned int)ptr_header) + HEADER_SIZE + mod_req_size);
    ptr_return  = (((unsigned int)ptr_header) + HEADER_SIZE);

    *ptr_header = 0xDEADBEAF;
    *ptr_footer = 0xDEADBEAF;

    strncpy(ptr_mem_trace->file_name, file, MAX_FILE_NAME);
    ptr_mem_trace->file_name[MAX_FILE_NAME] = 0;

    ptr_mem_trace->line         = line;
    ptr_mem_trace->count        = ++count;
    ptr_mem_trace->act_req_size = req_size;
    ptr_mem_trace->request_size = mod_req_size;
    ptr_mem_trace->ptr_header   = ptr_header;
    ptr_mem_trace->ptr_footer   = ptr_footer;
    ptr_mem_trace->ptr_returned = ptr_return;
#endif //ENABLE_SUBT_MEMORY_TRACE

    return ((void *)ptr_return);
}

#ifdef ENABLE_SUBT_MEMORY_TRACE
void subt_memory_free_dbg(void *ptr_free, unsigned int line, unsigned char *file)
#else
void subt_memory_free(void *ptr_free)
#endif //ENABLE_SUBT_MEMORY_TRACE
{
#ifdef ENABLE_SUBT_MEMORY_TRACE
    void                *ptr            = NULL;
    subt_memory_trace   *ptr_mem_trace  = NULL;
    unsigned int        *ptr_header     = NULL;
    unsigned int        *ptr_footer     = NULL;

    if(NULL != (ptr_mem_trace = subt_mem_tracer_get_match_slot((((unsigned int)ptr_free)))))
    {
        ptr_header  = (unsigned int *)(((unsigned int)ptr_free) - HEADER_SIZE);
        ptr_footer  = (unsigned int *)(((unsigned int)ptr_header) + HEADER_SIZE + ptr_mem_trace->request_size);

        if((ptr_header != ptr_mem_trace->ptr_header) || (ptr_footer != ptr_mem_trace->ptr_footer) ||
            (0xDEADBEAF != *(ptr_mem_trace->ptr_header)) || (0xDEADBEAF != *(ptr_mem_trace->ptr_footer)))
        {
            unsigned int *ptr_ = NULL;

            PRINTF_ERR(("this should not happen - from->%d %s, hp 0x%X, fp 0x%X, rp 0x%X, size %d, 0x%X 0x%X",
                    ptr_mem_trace->line,
                    ptr_mem_trace->file_name,
                    ptr_mem_trace->ptr_header,
                    ptr_mem_trace->ptr_footer,
                    ptr_mem_trace->ptr_returned,
                    ptr_mem_trace->request_size,
                    *(ptr_mem_trace->ptr_header),
                    *(ptr_mem_trace->ptr_footer),
                    line,
                    file));

            sleep(5);
            *ptr_ = 1 / 0;
        }
        subt_mem_tracer_release_slot(ptr_mem_trace);
    }
#else
    free(ptr_free);
#endif //ENABLE_SUBT_MEMORY_TRACE
}

unsigned int Subt_Mutex_Lock(Mutex_t* MutexInfo)
{
    unsigned int    return_status = NOT_OK;
    unsigned char   sem_error;
    unsigned char   task_id;

    if(NULL != MutexInfo)
    {
        task_id = OSGetTaskID();

        if(MutexInfo->task_id == task_id)
        {
            ++MutexInfo->locked_count;
            return_status = OK;
        }
        else
        {
            OSSemPend((OS_EVENT *)MutexInfo->os_event, 0, &sem_error);

            if(OK == sem_error)
            {
                MutexInfo->locked_count++;
                MutexInfo->task_id = task_id;
                return_status = OK;
            }
            else
            {
                PRINTF_ERR(("sem_error %d", sem_error));
            }
        }
    }
    else
    {
        PRINTF_ERR(("received mutex is NULL - task_id %d\n", task_id));
        return_status = NOT_OK;
    }
    return return_status;
}

unsigned int Subt_Mutex_Unlock(Mutex_t* MutexInfo)
{
    unsigned int    return_status = NOT_OK;
    unsigned char   task_id;

    if(NULL != MutexInfo)
    {
        task_id = OSGetTaskID();

        if(task_id == MutexInfo->task_id)
        {
            if(0 != MutexInfo->locked_count)
            {
                --MutexInfo->locked_count;
                if(0 == MutexInfo->locked_count)
                {
                    MutexInfo->task_id = 0xFF;
                    OSSemPost((OS_EVENT *)MutexInfo->os_event);
                    return_status = OK;
                }
                else
                {
                    return_status = OK;
                }
            }
        }
    }
    else
    {
        PRINTF_ERR(("received mutex is NULL - task_id %d\n", task_id));
        return_status = NOT_OK;
    }
    return return_status;
}

unsigned int Subt_Mutex_Destroy(Mutex_t* MutexInfo)
{
    (void)MutexInfo;
    PRINTF_ERR(("."));
    return OK;
}


