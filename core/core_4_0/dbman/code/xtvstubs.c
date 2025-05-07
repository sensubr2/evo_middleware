/*******************************************************************************/
/*******************************************************************************/
/*******************************************************************************/
/******************   ******   *****             *****   **************   ******/
/*******************   ****   ******             ******   ************   *******/
/********************   **   ************   ************   **********   ********/
/*********************      *************   *************   ********   *********/
/**********************    **************   **************   ******   **********/
/**********************    **************   ***************   ****   ***********/
/*********************      *************   ****************   **   ************/
/********************   **   ************   *****************      *************/
/*******************   ****   ***********   ******************    **************/
/******************   ******   **********   *******************  ***************/
/*******************************************************************************/
/*******************************************************************************/
/*******************************************************************************/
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
*  Project Name        :    Xtv
*  Task/Module Name    :    HDI Stubs
*  File Name           :    XtvStubs.c
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    Falsifies HDI functions in the
*                      :    absence of manufacturer code.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
******************************************************************************/

#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "dbm_pre.h" /* pre integration header */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif
#include "ucos.h"
#include "coretask.h"
#include "ucosst20.h"
#include "ucosdrv.h"

#include "section.h"
#include "subtable.h"
#include "table.h"
#include "allocwdg.h"
#include "pristack.h"
#include "schduler.h"
#include "allocctl.h"
#include "allocwdg.h"
#include "filtctl.h"
#include "apidbm.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xstubapi.h"

typedef struct
{
  DEVICE_NO device_num;
  XCONNECTION xconnection;
}XC_LIST;

/* EVENT HANDLERS */
static void AddSectionToFakeFilters(XTV_PL_ADD_SECTION *payload, OS_EVENT *readers_queue, USHORT mailbox_count);
static void RemoveSectionFromFakeFilters(XTV_PL_REMOVE_SECTION *payload, OS_EVENT *readers_queue, USHORT mailbox_count);

static STATUS XtvCreateNewXconnection(XTV_PL_CREATE_X_CONNECTION *pld, OS_EVENT *readers_queue, USHORT mailbox_count);
static STATUS XtvDestroyXconnection(XTV_PL_DESTROY_X_CONNECTION *pld);
static STATUS XtvGetXconnection(XTV_PL_GET_G_X_CONNECTION *payload, OS_EVENT *readers_queue, USHORT mailbox_count);

/* FAKE FILTER TASK */
static FILTER_ALLOCATION f_fake_allocation[MAX_NUM_OF_PSI_FILTERS];

OS_EVENT *XTV_EV_QUEUE;

XCONNECTION g_eitsc_x_connection = 0x0000;
static XCONNECTION f_next_x_connection = 0x0000;
static BOOLEAN first_xc = TRUE;

XC_LIST f_xc_list[MAX_X_CONNECTIONS] = {0, XCONNECTION_INVALID,
                                        1, XCONNECTION_INVALID,
                                        2, XCONNECTION_INVALID,
                                        3, XCONNECTION_INVALID,
                                        4, XCONNECTION_INVALID,
                                        5, XCONNECTION_INVALID,
                                        6, XCONNECTION_INVALID,
                                        7, XCONNECTION_INVALID,
                                        8, XCONNECTION_INVALID,
                                        9, XCONNECTION_INVALID,
                                        10, XCONNECTION_INVALID,
                                        11, XCONNECTION_INVALID,
                                        12, XCONNECTION_INVALID,
                                        13, XCONNECTION_INVALID,
                                        14, XCONNECTION_INVALID};

/*******************************************************************************
 *
 *  Function Name : XtvTask
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void XtvTask(void *pdata)
{
  OSMsg *msg;
  UBYTE err;
  ULONG event;
  void *payload;

  /*Wait for the task syncronisation semaphore */
  OSSemPend (task_sync_sem, OS_NO_TIMEOUT, &err);

  /*Now return the semaphore back to the system */
  OSSemPost(task_sync_sem);

  for(;;)
  {
    /*Wait to extract an event from the dsmcc engine queue */
    msg = OSQPend(XTV_EV_QUEUE, OS_NO_TIMEOUT, &err);

    event = msg->msg_ev;
    payload = msg->msg_pl;

    switch(event)
    {
      case XTV_EV_ADD_SECTION:
        AddSectionToFakeFilters((XTV_PL_ADD_SECTION *)payload, msg->mailbox, msg->mb_count);
        break;

      case XTV_EV_REMOVE_SECTION:
        RemoveSectionFromFakeFilters((XTV_PL_REMOVE_SECTION *)payload, msg->mailbox, msg->mb_count);
        break;

      case XTV_EV_GET_G_X_CONNECTION:
        XtvGetXconnection((XTV_PL_GET_G_X_CONNECTION *)payload, msg->mailbox, msg->mb_count);
        break;

      case XTV_EV_CREATE_X_CONNECTION:
        XtvCreateNewXconnection((XTV_PL_CREATE_X_CONNECTION *)payload, msg->mailbox, msg->mb_count);
        break;

      case XTV_EV_DESTROY_X_CONNECTION:
        XtvDestroyXconnection((XTV_PL_DESTROY_X_CONNECTION *)payload);
        break;

      default:
        break;
     }
    /*Free the OS msg buffer*/

    OSFreeMsgBuffer(msg);
  }
}

/*******************************************************************************
 *
 *  Function Name : AddSectionToFakeFilters
 *  Description   : This function will add a fsubtable to the
 *                  fake filter allocation structure
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void AddSectionToFakeFilters(XTV_PL_ADD_SECTION *payload, OS_EVENT *readers_queue, USHORT mailbox_count)
{
  USHORT i = 0;
  STATUS status = NOT_OK;
  XTV_PL_RET_PAYLOAD ret_payload;

  /* find a free slot */
  while(i<DBMAN_num_section_filters)
  {
    if(f_fake_allocation[i].allocated == FALSE)
    {
      f_fake_allocation[i].allocated = TRUE;
      f_fake_allocation[i].device_no = payload->device_no;
      f_fake_allocation[i].sub_table_params = *payload->sub_table_filter_params_p;
      f_fake_allocation[i].acquisition_event_qualifier = payload->event_qualifier;

      f_fake_allocation[i].timeout_tag = payload->request_tag;
      f_fake_allocation[i].acquisition_tag = payload->acquisition_tag_p;
      f_fake_allocation[i].sub_table = ((FILTER_ALLOCATION *)payload->request_tag)->sub_table;

      status = OK;
      break;
    }
    i++;
  }

  status = OK;

  if(status != OK)
  {
    status = NO_SECTION_FILTER;
  }


  ret_payload.status = status;
  ret_payload.xconnection = XCONNECTION_INVALID;

  OSSyncResponse(&ret_payload,
                 sizeof(XTV_PL_RET_PAYLOAD),
                 readers_queue,
                 XTV_TASK,
                 payload->readers_task_id,
                 XTV_EV_RET_PAYLOAD,
                 mailbox_count);
}

/*******************************************************************************
 *
 *  Function Name : RemoveSectionFromFakeFilters
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void RemoveSectionFromFakeFilters(XTV_PL_REMOVE_SECTION *payload, OS_EVENT *readers_queue, USHORT mailbox_count)
{
  USHORT i = 0;
  STATUS status = NOT_OK;
  XTV_PL_RET_PAYLOAD ret_payload;

  while(i<DBMAN_num_section_filters)
  {
    if((f_fake_allocation[i].device_no == payload->device_no) &&
       (f_fake_allocation[i].allocated == TRUE) &&
       (f_fake_allocation[i].acquisition_tag == payload->acquisition_tag))
    {
      f_fake_allocation[i].allocated = FALSE;
      status = OK;
      break;
    }
    i++;
  }

  status = OK;

  if(status != OK)
  {
    /* there are no free filters */
    status =  NO_ACQUISITION;
  }

  ret_payload.status = status;
  ret_payload.xconnection = XCONNECTION_INVALID;

  OSSyncResponse(&ret_payload,
                 sizeof(XTV_PL_RET_PAYLOAD),
                 readers_queue,
                 XTV_TASK,
                 payload->readers_task_id,
                 XTV_EV_RET_PAYLOAD,
                 mailbox_count);
}

/*******************************************************************************
 *
 *  Function Name : CreateXconnection
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
XCONNECTION CreateXconnection(void)
{
  UBYTE task_id;
  DBM_PL_XCONNECTION_INFORMATION payload;
  XTV_PL_CREATE_X_CONNECTION pld;
  ULONG ret_ev;
  XTV_PL_RET_PAYLOAD ret_pl;

  task_id = OSGetTaskID();

  pld.taskid = task_id;

  /* Create new x-connection in XTV task */
  if(OSQEasyPostSync(&pld,
                     sizeof(XTV_PL_CREATE_X_CONNECTION),
                     XTV_EV_QUEUE,
                     task_id,
                     XTV_TASK,
                     XTV_EV_CREATE_X_CONNECTION,
                     &ret_ev,
                     &ret_pl,
                     sizeof(XTV_PL_RET_PAYLOAD)) == OK)
  {
    /* send creation event to DB Manager */
    payload.xconnection = ret_pl.xconnection;

    /* we will have to ignore the eit-sc problem for the moment */
    if(first_xc == TRUE)
    {
      g_eitsc_x_connection = ret_pl.xconnection;
      first_xc = FALSE;
    }

    payload.eitsc_xconnection = g_eitsc_x_connection;

    /* send new X-Connection event to DBM */
    OSQEasyPost(&payload,
                sizeof(DBM_PL_XCONNECTION_INFORMATION),
                DBM_EV_QUEUE,
                task_id,
                DBM_TASK,
                DBM_EV_XCONNECTION_CREATED);
  }

  return(ret_pl.xconnection);
}

/*******************************************************************************
 *
 *  Function Name : DestroyXconnection
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS DestroyXconnection(XCONNECTION xconnection)
{
  UBYTE task_id;
  DBM_PL_XCONNECTION_INFORMATION payload;
  XTV_PL_DESTROY_X_CONNECTION pld;

  /* send creation event to DB Manager */
  task_id = OSGetTaskID();

  pld.xconnection = xconnection;

  /* post event to XTV task */
  OSQEasyPost((void *)&pld,
              sizeof(XTV_PL_DESTROY_X_CONNECTION),
              XTV_EV_QUEUE,
              task_id,
              XTV_TASK,
              XTV_EV_DESTROY_X_CONNECTION);

  payload.xconnection = xconnection;
  payload.eitsc_xconnection = g_eitsc_x_connection;

  /* post event to DBM task */
  OSQEasyPost((void *)&payload,
              sizeof(DBM_PL_XCONNECTION_INFORMATION),
              DBM_EV_QUEUE,
              task_id,
              DBM_TASK,
              DBM_EV_XCONNECTION_DESTROYED);
  return(OK);
}


/*******************************************************************************
 *
 *  Function Name : HDIRequestSectionAcquisitionXt
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
HDI_STATUS HDIRequestSectionAcquisitionXt(DEVICE_NO device_no,
                                          SUB_TABLE_PARAMS *sub_table_filter_params_p,
                                          ACQUISITION_PARAMS *acquisition_filter_params_p,
                                          USHORT event_qualifier,
                                          TAG request_tag,
                                          TAG *acquisition_tag_p)
{
  STATUS status = NOT_OK;
  XTV_PL_ADD_SECTION payload;
  XTV_PL_RET_PAYLOAD ret_payload;
  ULONG ret_ev;
  UBYTE task_id;

  task_id = OSGetTaskID();

  payload.device_no = device_no;
  payload.sub_table_filter_params_p = sub_table_filter_params_p;
  payload.acquisition_filter_params_p = acquisition_filter_params_p;
  payload.event_qualifier = event_qualifier;
  payload.request_tag = request_tag;
  payload.acquisition_tag_p = *acquisition_tag_p;
  payload.readers_task_id = task_id;

  status = OSQEasyPostSync(&payload,
                           sizeof(XTV_PL_ADD_SECTION),
                           XTV_EV_QUEUE,
                           task_id,
                           XTV_TASK,
                           XTV_EV_ADD_SECTION,
                           &ret_ev,
                           &ret_payload,
                           sizeof(XTV_PL_RET_PAYLOAD));

  if(status == OK)
  {
    status = ret_payload.status;
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : HDICancelSectionAcquisitionXt
 *  Description   :
 *
 *  Parameters    : DEVICE_NO device_no,
 *                : TAG acquisition_tag
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
HDI_STATUS HDICancelSectionAcquisitionXt(DEVICE_NO device_no,
                                         TAG acquisition_tag)
{
  STATUS status = NOT_OK;
  XTV_PL_REMOVE_SECTION payload;
  XTV_PL_RET_PAYLOAD ret_payload;
  ULONG ret_ev;
  UBYTE task_id;

  task_id = OSGetTaskID();

  payload.device_no = device_no;
  payload.acquisition_tag = acquisition_tag;
  payload.readers_task_id = task_id;

  status = OSQEasyPostSync(&payload,
                           sizeof(XTV_PL_REMOVE_SECTION),
                           XTV_EV_QUEUE,
                           task_id,
                           XTV_TASK,
                           XTV_EV_REMOVE_SECTION,
                           &ret_ev,
                           &ret_payload,
                           sizeof(XTV_PL_RET_PAYLOAD));

  if(status == OK)
  {
    status = ret_payload.status;
  }
  return(status);
}

XCONNECTION Get_g_x_connection(ULONG index)
{
  XTV_PL_GET_G_X_CONNECTION pld;
  XTV_PL_RET_PAYLOAD ret_pld;
  ULONG ret_ev;

  pld.taskid = OSGetTaskID();
  pld.index = index;

  if(OSQEasyPostSync(&pld,
                     sizeof(XTV_PL_GET_G_X_CONNECTION),
                     XTV_EV_QUEUE,
                     pld.taskid,
                     XTV_TASK,
                     XTV_EV_GET_G_X_CONNECTION,
                     &ret_ev,
                     &ret_pld,
                     sizeof(XTV_PL_RET_PAYLOAD)) == OK)
  {
    return(ret_pld.xconnection);
  }
  return(XCONNECTION_INVALID);
}

static STATUS XtvGetXconnection(XTV_PL_GET_G_X_CONNECTION *pld, OS_EVENT *readers_queue, USHORT mailbox_count)
{
  XTV_PL_RET_PAYLOAD ret_pld;


  if(pld->index < MAX_X_CONNECTIONS)
  {
    ret_pld.xconnection = f_xc_list[pld->index].xconnection;
    ret_pld.status = OK;
  }

  OSSyncResponse(&ret_pld,
                 sizeof(XTV_PL_RET_PAYLOAD),
                 readers_queue,
                 XTV_TASK,
                 pld->taskid,
                 XTV_EV_RET_PAYLOAD,
                 mailbox_count);
  return(OK);
}

static STATUS XtvCreateNewXconnection(XTV_PL_CREATE_X_CONNECTION *pld, OS_EVENT *readers_queue, USHORT mailbox_count)
{
  XTV_PL_RET_PAYLOAD ret_pl;
  USHORT i;

  for(i=0;i<MAX_X_CONNECTIONS;i++)
  {
    if(f_xc_list[i].xconnection == XCONNECTION_INVALID)
    {
      f_xc_list[i].xconnection = f_next_x_connection;

      ret_pl.xconnection = f_next_x_connection++;
      ret_pl.status = OK;

      OSSyncResponse(&ret_pl,
                     sizeof(XTV_PL_RET_PAYLOAD),
                     readers_queue,
                     XTV_TASK,
                     pld->taskid,
                     XTV_EV_RET_PAYLOAD,
                     mailbox_count);
      break;
    }
  }
  return(OK);
}

static STATUS XtvDestroyXconnection(XTV_PL_DESTROY_X_CONNECTION *pld)
{
  USHORT i;

  for(i=0;i<MAX_X_CONNECTIONS;i++)
  {
    if(f_xc_list[i].xconnection == pld->xconnection)
    {
      f_xc_list[i].xconnection = XCONNECTION_INVALID;
    }
  }
  return(OK);
}

