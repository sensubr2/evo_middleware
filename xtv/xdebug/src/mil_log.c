/*****************************************************************************\
  Copyright (C) 2006-7 : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  Written by:
  12/1/2007

  \*****************************************************************************/

/*****************************************************************************\
  \Include files
  \*****************************************************************************/

/* Define this at the very beginning to enable Milestone Tests
   If you don't understand what that means, it's not for you... */
/* #define XDEBUG_MILESTONES_TEST */

/* system include files */
#include <stdio.h>
#include <string.h>
#ifdef XDEBUG_MILESTONES

/* project include files */
#include "xdebug_ng.h"
#include "mil_debug_api.h"
#include "../export/mil_epg_api.h"
#include "../export/mil_ver_api.h"
#include "general.h"
#include "xporting.h"
#include "tdate.h"
#include "xtvser_common.h"
#include "alarm.h"
#include "xutils.h"
#include "xsnprintf.h"
#ifdef XDEBUG_MILESTONES_TEST										 /* TEST CODE */
#include "mil_xtv_xdbgtest_milestones.h"
#endif
#include "mil_xtv_xdebug_milestones.h"

/* All these files need to be present, but not necessarily contain any data */
#include "mil_xtv_auto_gen_data.h"
#include "mil_epg_auto_gen_data.h"
#include "mil_verifier_auto_gen_data.h"
#include "mil_ocp_auto_gen_data.h"
#include "mil_xtv_auto_gen_data.c"
#include "mil_epg_auto_gen_data.c"
#include "mil_verifier_auto_gen_data.c"
#include "mil_ocp_auto_gen_data.c"

/*****************************************************************************\
  \Definitions
  \*****************************************************************************/
XDEBUG_DEFINE_FILE("mil_log.c", XDBG)
#if 0 /* Reset indentation from the macros above */
;
#endif
#define _in_
#define _out_
#define _in_out_
#define PUBFUNC
#define PRVFUNC static
/* If we're using D2S, we need two bytes to print each byte */
#define MIL_MAX_MSG_LEN (XDEBUG_MAX_MSG_LEN/2u)
/*****************************************************************************\
  \Constants
  \*****************************************************************************/
/*If any files of the generated files are empty, replace their contents with stubs */
#ifndef _MIL_XTV_CRC_DEF
#define _MIL_XTV_CRC_DEF 0
#define _MIL_XTV_MAX_MILESTONES_DEF 0
#define mil_xtv_str_bitmap 0
#endif											 /* _MIL_XTV_CRC_DEF */
#ifndef _MIL_EPG_CRC_DEF
#define _MIL_EPG_CRC_DEF 0
#define _MIL_EPG_MAX_MILESTONES_DEF 0
#define mil_epg_str_bitmap 0
#endif											 /* _MIL_EPG_CRC_DEF */
#ifndef _MIL_VERIFIER_CRC_DEF
#define _MIL_VERIFIER_CRC_DEF 0
#define _MIL_VERIFIER_MAX_MILESTONES_DEF 0
#define mil_verifier_str_bitmap 0
#endif											 /* _MIL_VERIFIER_CRC_DEF */
#ifndef _MIL_OCP_CRC_DEF
#define _MIL_OCP_CRC_DEF 0
#define _MIL_OCP_MAX_MILESTONES_DEF 0
#define mil_ocp_str_bitmap 0
#endif											 /* _MIL_OCP_CRC_DEF */
/*****************************************************************************\
  \Variables
  \*****************************************************************************/
/* The three arrays below contain information about the milestones per component. mil_str_bitmap and mil_max_milestones are
 * referenced by mil_debug_api.h (as extern types) */
/* Array of CRC values */
static XULONG   mil_crc[] = { 0u,
    (XULONG) _MIL_XTV_CRC_DEF,
    (XULONG) _MIL_EPG_CRC_DEF,
    (XULONG) _MIL_VERIFIER_CRC_DEF,
    (XULONG) _MIL_OCP_CRC_DEF
};

/* Array of all the bitmaps. */
XUCHAR         *mil_str_bitmap[] = { 0u,
    mil_xtv_str_bitmap,
    mil_epg_str_bitmap,
    mil_verifier_str_bitmap,
    mil_ocp_str_bitmap
};

/* Maximum number of milestones per component */
int             mil_max_milestones[] = { 0,
    _MIL_XTV_MAX_MILESTONES_DEF,
    _MIL_EPG_MAX_MILESTONES_DEF,
    _MIL_VERIFIER_MAX_MILESTONES_DEF,
    _MIL_OCP_MAX_MILESTONES_DEF
};

/* Milestone sequence ID */
static XUCHAR   Cur_msg_no = 0xFFu;	/* Start at 0xFF so we loop to 0 */

/* Timer for the periodic (60s) control messages */
static ALARM_REL MIL_Alarm;

static XUCHAR   Mil_Comp_Ids[XDEBUG_MAX_COMPONENT];
static XUCHAR   Mil_EPG_Comp_Id;
static XUCHAR   Mil_OCP_Comp_Id;
static XUCHAR   Mil_VER_Comp_Id;

static int      MIL_Init_Was_Called = XDEBUG_NOT_INITIALIZED;

/*****************************************************************************\
  \Functions prototypes
  \*****************************************************************************/

PRVFUNC XSTATUS add_param(XUCHAR * mil_msg_p, XUCHAR is_string, const void *param, int *offset);
PRVFUNC void    dummy_print(const XUCHAR * buffer, XUCHAR group_id);
#ifdef XDEBUG_MILESTONES_TEST										 /* TEST CODE */
PRVFUNC void    MIL_test(void);
#endif
PRVFUNC void    MIL_SendControl(void);
PRVFUNC void    MIL_Control(XUCHAR * mil_msg_p, XUCHAR seq_no);
PRVFUNC XSTATUS MIL_Timer(ALARM_REL * timer);
PRVFUNC XSTATUS MIL_get_group_id(XULONG comp, XULONG sub_comp, XUCHAR * group_id);
PRVFUNC XSTATUS GetBitmap(const char *str, XUCHAR * bitmap);

/*****************************************************************************\
  \Functions bodies
  \*****************************************************************************/

/*===========================================================================*/
void MIL_ver_log(XUCHAR sub_comp_id, XUCHAR mil_id, XULONG stat, const void *p1, const void *p2, const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8)
{
    XUCHAR          msg_no;
    if (XSTATUS_OK == MIL_get_msg_no(&msg_no)) {
	XUCHAR         *start_msg_p;
	XULONG          task_id = X_NDS_OS_Get_Task_Handle();
	XUCHAR          buf[MIL_MAX_MSG_LEN];
	start_msg_p = buf;
	memset((void *) start_msg_p, 0, sizeof (buf));
	memcpy((void *) &start_msg_p[_MIL_MSG_DATA_STAT_POS], (const void *) &stat, (size_t) 4);
	start_msg_p[_MIL_MSG_DATA_COMP_POS] = (XUCHAR) MS_COMP_VERIFIER;
	start_msg_p[_MIL_MSG_DATA_SUBCOMP_POS] = sub_comp_id;
	start_msg_p[_MIL_MSG_DATA_MIL_ID_POS] = mil_id;
	memcpy((void *) &start_msg_p[_MIL_MSG_DATA_START + (4 * _MIL_MSG_DATA_TASK_ID_LPOS)], (const void *) &task_id, (size_t) 4);
	MIL_old_log(start_msg_p, msg_no, p1, p2, p3, p4, p5, p6, p7, p8);
    }
    return;
}

/*===========================================================================*/
void MIL_epg_log(XUCHAR sub_comp_id, XUCHAR mil_id, XULONG task_id, XULONG stat, const void *p1, const void *p2, const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8)
{
    XUCHAR          msg_no;
    if (XSTATUS_OK == MIL_get_msg_no(&msg_no)) {
	XUCHAR         *start_msg_p;
	XUCHAR          buf[MIL_MAX_MSG_LEN];
	start_msg_p = buf;
	memset(start_msg_p, 0, sizeof (buf));
	memcpy((void *) &start_msg_p[_MIL_MSG_DATA_STAT_POS], (const void *) &stat, (size_t) 4);
	start_msg_p[_MIL_MSG_DATA_COMP_POS] = (XUCHAR) MS_COMP_EPG;
	start_msg_p[_MIL_MSG_DATA_SUBCOMP_POS] = sub_comp_id;
	start_msg_p[_MIL_MSG_DATA_MIL_ID_POS] = mil_id;
	memcpy((void *) &start_msg_p[_MIL_MSG_DATA_START + (4 * _MIL_MSG_DATA_TASK_ID_LPOS)], (const void *) &task_id, (size_t) 4);
	MIL_old_log(start_msg_p, msg_no, p1, p2, p3, p4, p5, p6, p7, p8);
    }
    return;
}

/*===========================================================================*/
void MIL_epg_log2(XUCHAR sub_comp_id, XUCHAR mil_id, char *mil_id_str, XULONG task_id, XULONG stat, const void *p1, const void *p2, const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8)
{
    XUCHAR          msg_no;
    if (XSTATUS_OK == MIL_get_msg_no(&msg_no)) {
	XUCHAR         *start_msg_p;
	XUCHAR          buf[MIL_MAX_MSG_LEN];
	start_msg_p = buf;
	memset(start_msg_p, 0, sizeof (buf));
	memcpy((void *) &start_msg_p[_MIL_MSG_DATA_STAT_POS], (const void *) &stat, (size_t) 4);
	start_msg_p[_MIL_MSG_DATA_COMP_POS] = (XUCHAR) MS_COMP_EPG;
	start_msg_p[_MIL_MSG_DATA_SUBCOMP_POS] = sub_comp_id;
	start_msg_p[_MIL_MSG_DATA_MIL_ID_POS] = mil_id;
	memcpy((void *) &start_msg_p[_MIL_MSG_DATA_START + (4 * _MIL_MSG_DATA_TASK_ID_LPOS)], (const void *) &task_id, (size_t) 4);
	MIL_old_log2(start_msg_p, mil_id_str, msg_no, p1, p2, p3, p4, p5, p6, p7, p8);
    }
    return;
}

/*===========================================================================*/
/*lint -save -e960 *//* var_args */
void MIL_log(int num_args, XULONG stat, XULONG comp, XULONG sub_comp, XULONG mil_id, char *mil_id_str, ...)
    /*lint -restore */
{
    XUCHAR         *start_msg_p;
    XUCHAR          msg_no;
    XUCHAR          buf[MIL_MAX_MSG_LEN];
    XULONG          task_id = X_NDS_OS_Get_Task_Handle();
    XULONG          time = X_NDS_OS_Get_Time_In_Ticks();
    int             offset;
    XUCHAR          bitmap;
#if 0
    XUCHAR         *bitmap_ptr;
#endif											 /* 0 */
    XUCHAR          group_id;
    va_list         args;
    XULONG          i = 0u;
    int             tmp;
    void           *v;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(MIL_log);

    if (XSTATUS_OK != MIL_get_msg_no(&msg_no)) {
	return;
    }

    start_msg_p = buf;
    memset(start_msg_p, 0, sizeof (buf));

    start_msg_p[_MIL_MSG_SOM_POS] = _MIL_SOM;
    start_msg_p[_MIL_MSG_SEQ_POS] = msg_no;
    start_msg_p[_MIL_MSG_CHECKSUM_POS] = 0u;
    start_msg_p[_MIL_MSG_TYPE_POS] = _MIL_TYPE_DATA;

    memcpy((void *) &start_msg_p[_MIL_MSG_DATA_STAT_POS], (const void *) &stat, (size_t) 4);
    start_msg_p[_MIL_MSG_DATA_COMP_POS] = (XUCHAR) comp;
    start_msg_p[_MIL_MSG_DATA_SUBCOMP_POS] = (XUCHAR) sub_comp;
    start_msg_p[_MIL_MSG_DATA_MIL_ID_POS] = (XUCHAR) mil_id;
    memcpy((void *) &start_msg_p[_MIL_MSG_DATA_START + (4 * _MIL_MSG_DATA_TASK_ID_LPOS)], (const void *) &task_id, (size_t) 4);
    memcpy((void *) &start_msg_p[_MIL_MSG_DATA_START + (4 * _MIL_MSG_DATA_TICKS_LPOS)], (const void *) &time, (size_t) 4);

    /* Split up for ease of debugging */
#if 0
    bitmap_ptr = mil_str_bitmap[comp];
    if (bitmap_ptr == 0u) {
	XDEBUG_ERROR_1(XDEBUG_NO_STACK_CK_FLAG, "Can't print Milestones for Component %d!", comp);
	return;
    }
    bitmap = bitmap_ptr[((sub_comp - 1u) * (XULONG) mil_max_milestones[comp]) + (mil_id - 1u)];
#endif
    if (XSTATUS_OK != GetBitmap(mil_id_str, &bitmap)) {
	XDEBUG_ERROR_1(XDEBUG_NO_STACK_CK_FLAG, "Can't get a bitmap for milestone %s", mil_id_str);
	return;
    }

    offset = 0;

    status = XSTATUS_OK;

    va_start(args, mil_id_str);
    while ((status == XSTATUS_OK) && (i < (XULONG) num_args)) {
	if (bitmap & (XUCHAR) (0x1u << i)) {
	    /* String */
	    /*lint -save -e* */
	    v = (void *) va_arg(args, char *);
	    /*lint -restore */
	} else {
	    /* long */
	    /*lint -save -e* */
	    tmp = va_arg(args, int);
	    /*lint -restore */
	    v = (void *) &tmp;
	}
	status = add_param(&start_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << i), v, &offset);
	i++;
    }

    if (XSTATUS_OK != status) {
	return;
    }

    if (XSTATUS_OK != MIL_get_group_id(comp, sub_comp, &group_id)) {
	return;
    }

    start_msg_p[_MIL_MSG_LEN_POS] = (XUCHAR) _MIL_MSG_DATA_FIXED_SIZE + (XUCHAR) offset;

    if (status == XSTATUS_OK) {
	dummy_print(start_msg_p, group_id);
    }
    return;
}

XSTATUS MIL_get_group_id(XULONG comp, XULONG sub_comp, XUCHAR * group_id)
{
    XDEBUG_DEFINE_FUNC(MIL_get_group_id);

    switch (comp) {
	case MS_COMP_OCP:
	    *group_id = Mil_OCP_Comp_Id;
	    break;
	case MS_COMP_EPG:
	    /* FIXME: Per EPG subcomponent filtering */
	    *group_id = Mil_EPG_Comp_Id;
	    break;
	case MS_COMP_VERIFIER:
	    *group_id = Mil_VER_Comp_Id;
	    break;
	case MS_COMP_XTV:
	    *group_id = Mil_Comp_Ids[sub_comp];
	    break;
	default:
	    XDEBUG_ERROR_1(0u, "Unknown group: %d!", *group_id);
	    break;
    }
    return XSTATUS_OK;
}

/*===========================================================================*/
void MIL_old_log(XUCHAR * mil_msg_p, XUCHAR seq_no, const void *p1, const void *p2, const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8)
{

    XUCHAR          bitmap;
    XUCHAR         *bitmap_ptr;
    XULONG          sysId;
    XULONG          compId;
    XULONG          milId;
    XSTATUS         stat;
    XULONG          timeInTicks = X_NDS_OS_Get_Time_In_Ticks();
    XUCHAR          group_id;
    int             offset;
    XDEBUG_DEFINE_FUNC(MIL_old_log);

    /* Extract the information from the buffer (keeps the prototype simple) */
    sysId = (XULONG) mil_msg_p[_MIL_MSG_DATA_COMP_POS];
    compId = (XULONG) mil_msg_p[_MIL_MSG_DATA_SUBCOMP_POS];
    milId = (XULONG) mil_msg_p[_MIL_MSG_DATA_MIL_ID_POS];

    /* Split up for ease of debugging */
    bitmap_ptr = mil_str_bitmap[sysId];
    if (bitmap_ptr == 0) {
	XDEBUG_ERROR_1(XDEBUG_NO_STACK_CK_FLAG, "Can't print Milestones for Component %d!", compId);
	return;
    }

    bitmap = bitmap_ptr[((compId - 1u) * (XULONG) mil_max_milestones[sysId]) + (milId - 1u)];

    mil_msg_p[_MIL_MSG_SOM_POS] = _MIL_SOM;
    mil_msg_p[_MIL_MSG_SEQ_POS] = seq_no;
    mil_msg_p[_MIL_MSG_CHECKSUM_POS] = 0u;
    mil_msg_p[_MIL_MSG_TYPE_POS] = _MIL_TYPE_DATA;

    /* Since we're not (necessarily) aligned, we can't use a XULONG * for this */
    memcpy((void *) &mil_msg_p[_MIL_MSG_DATA_START + (4 * _MIL_MSG_DATA_TICKS_LPOS)], (const void *) &timeInTicks, (size_t) 4);

    offset = 0;

    stat = XSTATUS_OK;
    if ((stat == XSTATUS_OK) && (p1 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 0), p1, &offset);
    }
    if ((stat == XSTATUS_OK) && (p2 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 1), p2, &offset);
    }
    if ((stat == XSTATUS_OK) && (p3 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 2), p3, &offset);
    }
    if ((stat == XSTATUS_OK) && (p4 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 3), p4, &offset);
    }
    if ((stat == XSTATUS_OK) && (p5 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 4), p5, &offset);
    }
    if ((stat == XSTATUS_OK) && (p6 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 5), p6, &offset);
    }
    if ((stat == XSTATUS_OK) && (p7 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 6), p7, &offset);
    }
    if ((stat == XSTATUS_OK) && (p8 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 7), p8, &offset);
    }

    mil_msg_p[_MIL_MSG_LEN_POS] = (XUCHAR) _MIL_MSG_DATA_FIXED_SIZE + (XUCHAR) offset;

    if (XSTATUS_OK != MIL_get_group_id(sysId, compId, &group_id)) {
	return;
    }

    /*UDPSend(mil_msg_p, _MIL_MSG_DATA_START + _MIL_DATA_FIXED_DATA_SIZE + offset); */
    if (stat == XSTATUS_OK) {
	dummy_print(mil_msg_p, group_id);
    }

}

/*===========================================================================*/
void MIL_old_log2(XUCHAR * mil_msg_p, char *mil_id_str, XUCHAR seq_no, const void *p1, const void *p2, const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8)
{

    XUCHAR          bitmap;
#if 0
    XUCHAR         *bitmap_ptr;
#endif											 /* 0 */
    XULONG          sysId;
    XULONG          compId;
#if 0
    XULONG          milId;
#endif											 /* 0 */
    XSTATUS         stat;
    XULONG          timeInTicks = X_NDS_OS_Get_Time_In_Ticks();
    XUCHAR          group_id;
    int             offset;
    XDEBUG_DEFINE_FUNC(MIL_old_log);

    /* Extract the information from the buffer (keeps the prototype simple) */
    sysId = (XULONG) mil_msg_p[_MIL_MSG_DATA_COMP_POS];
    compId = (XULONG) mil_msg_p[_MIL_MSG_DATA_SUBCOMP_POS];

#if 0
    /* Split up for ease of debugging */
    bitmap_ptr = mil_str_bitmap[sysId];
    if (bitmap_ptr == 0) {
	XDEBUG_ERROR_1(XDEBUG_NO_STACK_CK_FLAG, "Can't print Milestones for Component %d!", compId);
	return;
    }

    bitmap = bitmap_ptr[((compId - 1u) * (XULONG) mil_max_milestones[sysId]) + (milId - 1u)];
#endif											 /* 0 */

    if (XSTATUS_OK != GetBitmap(mil_id_str, &bitmap)) {
	XDEBUG_ERROR_1(XDEBUG_NO_STACK_CK_FLAG, "Can't get a bitmap for milestone %s", mil_id_str);
	return;
    }

    mil_msg_p[_MIL_MSG_SOM_POS] = _MIL_SOM;
    mil_msg_p[_MIL_MSG_SEQ_POS] = seq_no;
    mil_msg_p[_MIL_MSG_CHECKSUM_POS] = 0u;
    mil_msg_p[_MIL_MSG_TYPE_POS] = _MIL_TYPE_DATA;

    /* Since we're not (necessarily) aligned, we can't use a XULONG * for this */
    memcpy((void *) &mil_msg_p[_MIL_MSG_DATA_START + (4 * _MIL_MSG_DATA_TICKS_LPOS)], (const void *) &timeInTicks, (size_t) 4);

    offset = 0;

    stat = XSTATUS_OK;
    if ((stat == XSTATUS_OK) && (p1 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 0), p1, &offset);
    }
    if ((stat == XSTATUS_OK) && (p2 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 1), p2, &offset);
    }
    if ((stat == XSTATUS_OK) && (p3 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 2), p3, &offset);
    }
    if ((stat == XSTATUS_OK) && (p4 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 3), p4, &offset);
    }
    if ((stat == XSTATUS_OK) && (p5 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 4), p5, &offset);
    }
    if ((stat == XSTATUS_OK) && (p6 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 5), p6, &offset);
    }
    if ((stat == XSTATUS_OK) && (p7 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 6), p7, &offset);
    }
    if ((stat == XSTATUS_OK) && (p8 != NULL)) {
	stat = add_param(&mil_msg_p[_MIL_MSG_DATA_PARAMS], bitmap & (XUCHAR) (0x1u << 7), p8, &offset);
    }

    mil_msg_p[_MIL_MSG_LEN_POS] = (XUCHAR) _MIL_MSG_DATA_FIXED_SIZE + (XUCHAR) offset;

    if (XSTATUS_OK != MIL_get_group_id(sysId, compId, &group_id)) {
	return;
    }

    /*UDPSend(mil_msg_p, _MIL_MSG_DATA_START + _MIL_DATA_FIXED_DATA_SIZE + offset); */
    if (stat == XSTATUS_OK) {
	dummy_print(mil_msg_p, group_id);
    }

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS add_param(XUCHAR * mil_msg_p, XUCHAR is_string, const void *param, int *offset)
{
    /*!<
      \Description: Add a parameter to the array
      \Parameters:
      \- mil_msg_p : Pointer to the beginning of the buffer
      \- is_string : string or integer
      \- param     : pointer to the item to be added
      \- offset    : offset
      \Returns: None.
      \*--------------------------------------------------------------------------- */
    XUCHAR          cur_len = 0u;

    if (!is_string) {
	/* Make sure we have space available */
	if ((*offset + _MIL_MSG_DATA_FIXED_SIZE + 5 + (int) sizeof (p_type)) < (int) MIL_MAX_MSG_LEN) {
	    /* param contains the address of a p_type (aka user data) */
	    memcpy((void *) &mil_msg_p[*offset], param, sizeof (p_type));
	    *offset += (int) sizeof (p_type);
	} else {
	    XUCHAR          seq_no;
	    XUCHAR          comp;
	    XUCHAR          subcomp;
	    XUCHAR          mil_id;
	    XULONG          stat;
	    seq_no = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_SEQ_POS);
	    comp = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_COMP_POS);
	    subcomp = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_SUBCOMP_POS);
	    mil_id = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_SUBCOMP_POS);
	    memcpy((void *) &stat, (const void *) ((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_STAT_POS), (size_t) 4);

	    MIL_LOG_5(XSTATUS_ERROR, LONG_MILESTONE_ABORTED__SEQ_NO_d_COMP_ID_d_SUBCOMP_ID_d_MIL_ID_d_STAT_d, seq_no, comp, subcomp, mil_id, stat);
	    return XSTATUS_ERROR;
	}
    } else {
	/* We have a string; copy */
	/* param contains the address (as a p_type) of the target data */
	const XUCHAR   *source = param;
	XUCHAR         *dest = (mil_msg_p + *offset);
	/*We use a do ... while loop to make sure we also copy the null, but that means we have to check for space at the beginning */
	if ((*offset + _MIL_MSG_DATA_FIXED_SIZE + 5) >= (int) MIL_MAX_MSG_LEN) {
	    XUCHAR          seq_no;
	    XUCHAR          comp;
	    XUCHAR          subcomp;
	    XUCHAR          mil_id;
	    XULONG          stat;
	    seq_no = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_SEQ_POS);
	    comp = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_COMP_POS);
	    subcomp = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_SUBCOMP_POS);
	    mil_id = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_SUBCOMP_POS);
	    memcpy((void *) &stat, (const void *) ((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_STAT_POS), (size_t) 4);

	    MIL_LOG_5(XSTATUS_ERROR, LONG_MILESTONE_ABORTED__SEQ_NO_d_COMP_ID_d_SUBCOMP_ID_d_MIL_ID_d_STAT_d, seq_no, comp, subcomp, mil_id, stat);
	    return XSTATUS_ERROR;
	}
	do {
	    (*offset)++;
	    cur_len++;
	} while ((*(dest++) = *(source++)) && ((*offset + _MIL_MSG_DATA_FIXED_SIZE + 5) < (int) MIL_MAX_MSG_LEN) && (cur_len <= 64u));

	/* Did we finish legally, or did we run off the end */
	if ((*offset + _MIL_MSG_DATA_FIXED_SIZE + 5) >= (int) MIL_MAX_MSG_LEN) {
	    XUCHAR          seq_no;
	    XUCHAR          comp;
	    XUCHAR          subcomp;
	    XUCHAR          mil_id;
	    XULONG          stat;
	    seq_no = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_SEQ_POS);
	    comp = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_COMP_POS);
	    subcomp = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_SUBCOMP_POS);
	    mil_id = *((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_SUBCOMP_POS);
	    memcpy((void *) &stat, (const void *) ((mil_msg_p - _MIL_MSG_DATA_PARAMS) + _MIL_MSG_DATA_STAT_POS), (size_t) 4);

	    MIL_LOG_5(XSTATUS_ERROR, LONG_MILESTONE_ABORTED__SEQ_NO_d_COMP_ID_d_SUBCOMP_ID_d_MIL_ID_d_STAT_d, seq_no, comp, subcomp, mil_id, stat);
	    return XSTATUS_ERROR;
	}
    }																							 /* is_string */
    return XSTATUS_OK;
}

void MIL_Start(void)
{
    XSTATUS         stat;
    XDEBUG_DEFINE_FUNC(MIL_Start);

    /* Configure Timer */
    MIL_Alarm.milli = 60 * MILI_PER_SEC;
    MIL_Alarm.timer_proc = MIL_Timer;
    MIL_Alarm.userdata = XNULL;
    MIL_Alarm.repeat = XTRUE;
    stat = ALARM_SetREL(&MIL_Alarm);

    if (stat != XSTATUS_OK) {
	XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG, "Couldn't set an alarm for Milestones: Error 0x%X", stat);
    }
    /*Send the first control message now */
    MIL_SendControl();

#ifdef XDEBUG_MILESTONES_TEST
    MIL_test();
#endif

    return;

}

/*===========================================================================*/
void MIL_Init(void)
{

    if (MIL_Init_Was_Called != XDEBUG_NOT_INITIALIZED) {
	return;
    }

    MIL_Init_Was_Called = XDEBUG_INITIALIZING;

    memset(Mil_Comp_Ids, 0, sizeof (Mil_Comp_Ids));

    (void) XDEBUG_RegisterComp("PSCM", &Mil_Comp_Ids[_MIL_G_PSCM], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("PVR", &Mil_Comp_Ids[_MIL_G_PVR], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("RCM", &Mil_Comp_Ids[_MIL_G_RCM], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("MDI", &Mil_Comp_Ids[_MIL_G_MDI], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("XPSH", &Mil_Comp_Ids[_MIL_G_XPSH], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("CRID", &Mil_Comp_Ids[_MIL_G_CRID], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("REMB", &Mil_Comp_Ids[_MIL_G_REMB], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("XDB", &Mil_Comp_Ids[_MIL_G_XDB], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("XDEV", &Mil_Comp_Ids[_MIL_G_XDEV], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("SERS", &Mil_Comp_Ids[_MIL_G_SERS], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("XDBG", &Mil_Comp_Ids[_MIL_G_DBG], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("XRPC", &Mil_Comp_Ids[_MIL_G_XRPC], XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("EPG", &Mil_EPG_Comp_Id, XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("OCP", &Mil_OCP_Comp_Id, XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
    (void) XDEBUG_RegisterComp("VER", &Mil_VER_Comp_Id, XTRUE, NORMAL_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);

    MIL_Init_Was_Called = XDEBUG_INITIALIZED;

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetBitmap(const char *str, XUCHAR * bitmap)
{
    size_t          len;
    int             i;
    XULONG          var_num;
    XBOOL           found;
    XDEBUG_DEFINE_FUNC(GetBitmap);

    len = xstrnlen(str, 255);
    *bitmap = 0u;

    if (len == (size_t) 0) {
	return XSTATUS_ERROR;
    }

    /* Find the beginning of the parameters */
    found = XFALSE;
    for (i = 0; i < ((int) len - 1); i++) {
	if ((str[i] == '_') && (str[i + 1] == '_')) {
	    found = XTRUE;
	    break;
	}
    }
    if (!found) {
	return XSTATUS_ERROR;
    }

    /* Skip the __ */
    i += 2;

    /* Look for parameters */
    var_num = 0u;
    while (i < (int) len) {												 /* This test can use the NULL byte at the end; no harm will be done... */
	int             j = i;
	if (str[j] == '_') {
	    j++;
	    if ((str[j] == 'x') || (str[j] == 'u')) {
		j++;
	    }
	    if ((str[j] == 'c') || (str[j] == 's') || (str[j] == 'd') || (str[j] == 'x') || (str[j] == '\0' /* if MIL ~= /VAR_x$/ */ )) {
		var_num++;
	    }
	    if ((str[j] == 's') || (str[j] == 'b')) {
		*bitmap |= (XUCHAR) (0x1u << var_num);
		var_num++;
	    }
	    /* No sense checking the d,u,x, or s... */
	    i = j + 1;
	} else {
	    i++;
	}
    }

#if 0
    while (++i < (int) len) {
	if (!in_name && (str[i] == '_')) {
	    in_name = XTRUE;
	    continue;
	} else if (in_name && (str[i] == '_')) {
	    in_name = XFALSE;
	    continue;
	} else if (in_name) {
	    continue;
	} else if (!in_name) {
	    if ((str[i] == 'd') || (str[i] == 'x') || (str[i] == 'u')) {
		/* Digit */
	    } else if (str[i] == 's') {
		/* String */
		*bitmap |= (XUCHAR) (0x1u << var_num);
	    } else {
		/* Error */
	    }
	    var_num++;
	} else {
	    XDEBUG_ASSERT_ZERO("This can't happen!");
	}
    }
#endif
    return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
/* We can't make timer "const" */
/*lint -save -e818 */
PRVFUNC XSTATUS MIL_Timer(ALARM_REL * timer)
    /*!<
      \Description: What to do when the timer ticks
      \Parameters:
      \- timer : timer
      \Returns: XSTATUS_OK.
      \*--------------------------------------------------------------------------- */
{
    MIL_SendControl();
    return XSTATUS_OK;
}

/*lint -restore */

/*---------------------------------------------------------------------------*/
PRVFUNC void MIL_SendControl(void)
    /*!<
      \Description: Send a control message
      \Parameters:
      \Returns: none
      \*--------------------------------------------------------------------------- */
{
    XUCHAR          msg_no;

    if (XSTATUS_OK == MIL_get_msg_no(&msg_no)) {
	XUCHAR         *start_msg_p;
	XUCHAR          buf[MIL_MAX_MSG_LEN];
	start_msg_p = buf;
	memset(start_msg_p, 0, sizeof (buf));
	MIL_Control(start_msg_p, msg_no);
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void MIL_Control(XUCHAR * mil_msg_p, XUCHAR seq_no)
    /*!<
      \Description: Create and send a control message
      \Parameters:
      \- mil_msg_p : Pointer to the beginning of the buffer
      \- seq_no    : sequence number
      \Returns: none
      \*--------------------------------------------------------------------------- */
{
    unsigned char   is_little_endian;
    long            endian_check = 1;
    long           *endian_check_p;
    long            temp_data;
    XTIME           milAnsiDate;
    XUCHAR          crc_bitmap;
    XSTATUS         status;
    XULONG          i;

    mil_msg_p[_MIL_MSG_SOM_POS] = _MIL_SOM;
    mil_msg_p[_MIL_MSG_SEQ_POS] = seq_no;
    mil_msg_p[_MIL_MSG_CHECKSUM_POS] = 0u;
    mil_msg_p[_MIL_MSG_TYPE_POS] = _MIL_TYPE_CONTROL;

    /* Little endian machines will store XULONG 1 as 01000000, thus, a char pointer to the first byte will yield 01
       Big endian machines will store XULONG 1 as 00000001, thus, a char pointer to the first byte will yield 00 */
    endian_check_p = &endian_check;
    is_little_endian = (*(char *) endian_check_p == 1);
    mil_msg_p[_MIL_MSG_CONTROL_ENDIAN_POS] = is_little_endian;

    if (XSTATUS_OK != TDATE_GetTimeZone(&temp_data)) {
	temp_data = 0;
    }
    memcpy((void *) &mil_msg_p[_MIL_MSG_CONTROL_START + (4 * _MIL_MSG_CONTROL_TZ_LPOS)], (const void *) &temp_data, (size_t) 4);
    temp_data = (long) X_NDS_OS_Time_Tick_Per_Sec();
    memcpy((void *) &mil_msg_p[_MIL_MSG_CONTROL_START + (4 * _MIL_MSG_CONTROL_TPS_LPOS)], (const void *) &temp_data, (size_t) 4);
    temp_data = (long) X_NDS_OS_Get_Time_In_Ticks();
    memcpy((void *) &mil_msg_p[_MIL_MSG_CONTROL_START + (4 * _MIL_MSG_CONTROL_TICKS_LPOS)], (const void *) &temp_data, (size_t) 4);

    status = TDATE_GetCurrent(&milAnsiDate);
    if (status == XSTATUS_OK) {
	memcpy((void *) &mil_msg_p[_MIL_MSG_CONTROL_START + (4 * _MIL_MSG_CONTROL_SECS_LPOS)], (const void *) &milAnsiDate.time, (size_t) 4);
	memcpy((void *) &mil_msg_p[_MIL_MSG_CONTROL_START + (4 * _MIL_MSG_CONTROL_MILLI_LPOS)], (const void *) &milAnsiDate.milli, (size_t) 4);
    } else {
	memset((void *) &mil_msg_p[_MIL_MSG_CONTROL_START + (4 * _MIL_MSG_CONTROL_SECS_LPOS)], 0, (size_t) 4);
	memset((void *) &mil_msg_p[_MIL_MSG_CONTROL_START + (4 * _MIL_MSG_CONTROL_MILLI_LPOS)], 0, (size_t) 4);
    }

    crc_bitmap = 0x1Eu;														 /* 00011110 */

    for (i = 1u; (i <= 8u) && (i < ((XULONG) sizeof (mil_crc) / (XULONG) sizeof (XULONG))); i++) {
	memcpy((void *) &mil_msg_p[_MIL_MSG_CONTROL_CRC_BITMAP_POS + 1 + (4 * i)], (const void *) &mil_crc[i], (size_t) 4);
    }
    mil_msg_p[_MIL_MSG_CONTROL_CRC_BITMAP_POS] = crc_bitmap;
    /*Size is 1 (endian) + 5 * longs + 1 (crc bitmap) + number_crc's * long) */
    mil_msg_p[_MIL_MSG_LEN_POS] = (XUCHAR) _MIL_MSG_CONTROL_FIXED_SIZE + ((XUCHAR) 4 * (XUCHAR) sizeof (XULONG));
    dummy_print(mil_msg_p, Mil_Comp_Ids[_MIL_G_DBG]);

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void dummy_print(const XUCHAR * buffer, XUCHAR group_id)
    /*!<
      \Description: Print a buffer (currently via serial)
      \Parameters:
      \- buffer : Pointer to the beginning of the buffer
      \Returns: none
      \*--------------------------------------------------------------------------- */
{
#ifdef XDEBUG_LEVEL_FATAL_ENABLED								 /* In nondebug, this function produces a warning. Note that it's meaningless in nondebug, anyway... */
    int             length = (int) buffer[_MIL_MSG_LEN_POS] + 5;
    char            ascii[2u * MIL_MAX_MSG_LEN];
    int             cur_pos = 0;
    char            cur_byte;
    XDEBUG_FILE_INFO fileInfo;
    XDEBUG_FUNC_INFO funcInfo;
    XDEBUG_MSG_INFO2 msgInfo;
    XUCHAR         *tmp_group_id;

    /* Convert to ASCII (upper case) */
    for (cur_pos = 0; (cur_pos < length) && (((2 * cur_pos) + 1) < (int) sizeof (ascii)); cur_pos++) {
	cur_byte = (char) ((buffer[cur_pos] & 0xF0u) >> 4u);
	ascii[2 * cur_pos] = (char) ((cur_byte < 10) ? (cur_byte + '0') : ((cur_byte - 10) + 'A'));
	cur_byte = (char) (buffer[cur_pos] & 0x0Fu);
	ascii[(2 * cur_pos) + 1] = (char) ((cur_byte < 10) ? (cur_byte + '0') : ((cur_byte - 10) + 'A'));
    }
    /* Append a NULL */
    ascii[2 * cur_pos] = '\0';

    /* The actual reporting must be done as the component itself. */
    /* FIXME: use a special level */
    /* Use the ERROR level to reduce the risk of it being disabled (and to increase the priority so it can be sent if the buffer is full */
    memset((void *) &fileInfo, 0, sizeof (fileInfo));
    memset((void *) &funcInfo, 0, sizeof (funcInfo));
    tmp_group_id = &group_id;
    msgInfo.groupId = &tmp_group_id;
    msgInfo.fileInfo = &fileInfo;
    msgInfo.funcInfo = &funcInfo;
    (void) XDEBUG_NG_Format_Msg(&msgInfo, 0, XDEBUG_LEVEL_ERROR | XDEBUG_RAW_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "\n@|%s\n\n", ascii);

#endif											 /* XDEBUG_FLD_COMPILE_LEVEL */
    return;
}

/*===========================================================================*/
XSTATUS MIL_get_msg_no(XUCHAR * msg_no)
{
    if (MIL_Init_Was_Called != XDEBUG_INITIALIZED) {
	return XSTATUS_ERROR;
    }

    START_CRITICAL;
    *msg_no = ++Cur_msg_no;
    END_CRITICAL;

    return XSTATUS_OK;
}

XSTATUS MIL_Register(XULONG comp, unsigned long private_data)
{
    XDEBUG_DEFINE_FUNC(MIL_Register);

    XDEBUG_MILESTONE_2(0u, "New MIL_Register: Comp %d, Private Data 0x%X", comp, private_data);
    mil_crc[comp] = private_data;

    if (MIL_Init_Was_Called != XDEBUG_INITIALIZED) {
	MIL_SendControl();
    }

    return XSTATUS_OK;
}

#ifdef XDEBUG_MILESTONES_TEST
void MIL_test(void)
{
    XUCHAR          d1 = 0xD1;
    XUSHORT         d2 = 0xD2D2;
    XULONG          d3 = 0xD3D3D3;
    XULONG          d4 = 0xD4D4D4D4;
    char            str1[] = "str1";
    char            str2[] = "str2str2";
    char            str3[] = "str3str3str3";
    char            str4[] = "str4str4str4str4";
    char           *p_str1;
    char           *p_str2;
    p_str1 = str1;
    p_str2 = str2;

    /* Regular (variable prints) */
    MIL_LOG_0(1, NO_PARAMS__);
    MIL_LOG_1(2, ONE_PARAM_INT__DIGIT1_d, d1);
    MIL_LOG_1(3, ONE_PARAM_STR__STR1_s, str1);
    MIL_LOG_2(4, TWO_PARAMS_BOTH_INT__DIGIT1_d_DIGIT2_d, d1, d2);
    MIL_LOG_2(5, TWO_PARAMS_BOTH_STR__STR1_s_STR2_s, str1, str2);
    MIL_LOG_2(6, TWO_PARAMS_INT_STR__DIGIT1_d_STR1_s, d1, str1);
    MIL_LOG_2(7, TWO_PARAMS_STR_INT__STR1_s_DIGIT1_d, str1, d1);
    MIL_LOG_8(8, EIGHT_PARAMS_STR_INT_STR_INT_STR_INT_STR_INT__STR1_s_DIGIT1_d_STR2_s_DIGIT2_d_STR3_s_DIGIT3_d_STR3_s_DIGIT3_d, str1, d1, str2, d2, str3, d3, str4, d4);
    /* String pointers */
    MIL_LOG_1(0x10, ONE_PARAM_STR__STR1_s, p_str1);
    MIL_LOG_2(0x11, TWO_PARAMS_BOTH_STR__STR1_s_STR2_s, p_str1, p_str2);
    MIL_LOG_2(0x12, TWO_PARAMS_INT_STR__DIGIT1_d_STR1_s, d1, p_str1);
    MIL_LOG_2(0x13, TWO_PARAMS_STR_INT__STR1_s_DIGIT1_d, p_str1, d1);
    /* Constant Integers */
    MIL_LOG_1(0x20, ONE_PARAM_INT__DIGIT1_d, 0xABCD);
    /* Regression */
    MIL_LOG_0(0x100, NO_PARAMS__);
    MIL_LOG_1(0x101, ONE_PARAM__DIGIT1_d, 0x1);
    MIL_LOG_2(0x102, TWO_PARAMS__DIGIT1_d_DIGIT2_d, 0x1, 0x12);
    MIL_LOG_3(0x103, THREE_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d, 0x1, 0x12, 0x123);
    MIL_LOG_4(0x104, FOUR_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d_DIGIT4_d, 0x1, 0x12, 0x123, 0x1234);
    MIL_LOG_5(0x105, FIVE_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d_DIGIT4_d_DIGIT5_d, 0x1, 0x12, 0x123, 0x1234, 0x12345);
    MIL_LOG_6(0x106, SIX_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d_DIGIT4_d_DIGIT5_d_DIGIT6_d, 0x1, 0x12, 0x123, 0x1234, 0x12345, 0x123456);
    MIL_LOG_7(0x107, SEVEN_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d_DIGIT4_d_DIGIT5_d_DIGIT6_d_DIGIT7_d, 0x1, 0x12, 0x123, 0x1234, 0x12345, 0x123456, 0x1234567);
    MIL_LOG_8(0x108, EIGHT_PARAMS__DIGIT1_d_DIGIT2_d_DIGIT3_d_DIGIT4_d_DIGIT5_d_DIGIT6_d_DIGIT7_d_DIGIT8_d, 0x1, 0x12, 0x123, 0x1234, 0x12345, 0x123456, 0x1234567, 0x12345678);
    MIL_LOG_1(0x111, ONE_PARAM__STR1_s, "A");
    MIL_LOG_2(0x112, TWO_PARAMS__STR1_s_STR2_s, "A", "AB");
    MIL_LOG_3(0x113, THREE_PARAMS__STR1_s_STR2_s_STR3_s, "A", "AB", "ABC");
    MIL_LOG_4(0x114, FOUR_PARAMS__STR1_s_STR2_s_STR3_s_STR4_s, "A", "AB", "ABC", "ABCD");
    MIL_LOG_5(0x115, FIVE_PARAMS__STR1_s_STR2_s_STR3_s_STR4_s_STR5_s, "A", "AB", "ABC", "ABCD", "ABCDE");
    MIL_LOG_6(0x116, SIX_PARAMS__STR1_s_STR2_s_STR3_s_STR4_s_STR5_s_STR6_s, "A", "AB", "ABC", "ABCD", "ABCDE", "ABCDEF");
    MIL_LOG_7(0x117, SEVEN_PARAMS__STR1_s_STR2_s_STR3_s_STR4_s_STR5_s_STR6_s_STR7_s, "A", "AB", "ABC", "ABCD", "ABCDE", "ABCDEF", "ABCDEFG");
    MIL_LOG_8(0x118, EIGHT_PARAMS__STR1_s_STR2_s_STR3_s_STR4_s_STR5_s_STR6_s_STR7_s_STR8_s, "A", "AB", "ABC", "ABCD", "ABCDE", "ABCDF", "ABCDEFG", "ABCDFGH");
    o_printf("\n\nMHM: Test code: End!\n\n");
    return;
}
#endif

#else

#include "mil_debug_api.h"
#include "../export/mil_epg_api.h"
#include "../export/mil_ver_api.h"

/* Stubs so the bridge et al can always be compiled */

void MIL_ver_log(XUCHAR sub_comp_id, XUCHAR mil_id, XULONG stat, const void *p1, const void *p2, const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8)
{
    /* Stub function */
    (void) sub_comp_id;
    (void) mil_id;
    (void) stat;
    (void) p1;
    (void) p2;
    (void) p3;
    (void) p4;
    (void) p5;
    (void) p6;
    (void) p7;
    (void) p8;

    return;
}

void MIL_epg_log(XUCHAR sub_comp_id, XUCHAR mil_id, XULONG task_id, XULONG stat, const void *p1, const void *p2, const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8)
{
    /* Stub function */
    (void) sub_comp_id;
    (void) mil_id;
    (void) task_id;
    (void) stat;
    (void) p1;
    (void) p2;
    (void) p3;
    (void) p4;
    (void) p5;
    (void) p6;
    (void) p7;
    (void) p8;

    return;
}

/*lint -save -e960 *//* var_args */
void MIL_log(int num_args, XULONG stat, XULONG comp, XULONG sub_comp, XULONG mil_id, char *mil_id_str, ...)
    /*lint -restore */
{
    /* Stub function */
    (void) num_args;
    (void) stat;
    (void) comp;
    (void) sub_comp;
    (void) mil_id;
    (void) mil_id_str;
    return;
}

/*lint -save -e818 *//* const pointer (stub) */
void MIL_old_log(XUCHAR * mil_msg_p, XUCHAR seq_no, const void *p1, const void *p2, const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8)
{
    /* Stub function */
    (void) mil_msg_p;
    (void) seq_no;
    (void) p1;
    (void) p2;
    (void) p3;
    (void) p4;
    (void) p5;
    (void) p6;
    (void) p7;
    (void) p8;

    return;
}

/*lint -restore */

/*lint -save -e818 *//* const pointer (stub) */
void MIL_epg_log2(XUCHAR sub_comp_id, XUCHAR mil_id, char *mil_id_str, XULONG task_id, XULONG stat, const void *p1, const void *p2, const void *p3, const void *p4, const void *p5, const void *p6, const void *p7, const void *p8)
{
    /* Stub function */
    (void) sub_comp_id;
    (void) mil_id;
    (void) mil_id_str;
    (void) task_id;
    (void) stat;
    (void) p1;
    (void) p2;
    (void) p3;
    (void) p4;
    (void) p5;
    (void) p6;
    (void) p7;
    (void) p8;

    return;
}

/*lint -restore */

XSTATUS MIL_Register(XULONG comp, unsigned long private_data)
{
    (void) comp;
    (void) private_data;
    return XSTATUS_ERROR;
}

#endif											 /* XDEBUG_MILESTONES */
