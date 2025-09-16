
/********************************/
/*      INCLUDES      */
/********************************/
#include <stdio.h>
//#include <unistd.h>
#include "string.h"
#include "rasp_defs.h"
#include "raspfifo.h"
#include "rasp.h"


/********************************/
/*      DEFINITIONS      */
/********************************/

/*      DSS      */

#define DSS_SCID(tsp_buf) ((tsp_buf[0] & 0x0F)<<4) + tsp_buf[1]
#define DSS_BB_BIT(tsp_buf) tsp_buf[0] & 0x40
#define DSS_EVEN_SCRAMBLED 0
#define DSS_ODD_SCRAMBLED  1
#define DSS_SCRAMBLING_VALUE(tsp_buf) (tsp_buf[0] & 0x30) >> 4
#define DSS_IS_AUXILIARY_PACKET(tsp_buf) ((tsp_buf[2] & 0x0F) == 0)
#define DSS_HAS_RTS(tsp_buf) ((tsp_buf[3] & 0x3F) == 0x00 || (tsp_buf[3] & 0x3F) == 0x03)
#define DSS_RTS(tsp_buf) (unsigned long)((((unsigned char)tsp_buf[6])<<24) + \
                                          (((unsigned char)tsp_buf[7])<<16)+ \
                                          (((unsigned char)tsp_buf[8])<<8)+ \
                                          (((unsigned char)tsp_buf[9])))
#define DSS_HAS_TIME_CODE(tsp_buf) ((tsp_buf[3] & 0x3F) == 0x04)
#define DSS_TIME_CODE(tsp_buf) (0)

//#define RASP_CLOCK_RATE 100
#define NUM_PAYLOAD_BUFFERS    30
#define MAX_PAYLOAD_LENGTH    130

// Time Code Flag event can be simulated by firing this event before two
// bb bits that appear within the last three packet on the video scid.
#define SIMULATE_TIME_CODE 1

typedef struct
{
  XCONNECTION connectionHandle;
  int packetNumber;
  char data[MAX_PAYLOAD_LENGTH];
} EVENT_PAYLOAD_BUFFER;


typedef struct
{
  XCONNECTION connectionHandle;
  XUSHORT     scid;
  XUCHAR      fromByte;
  XUCHAR      toByte;
  XUCHAR*     replaceData;
  void* nextRule;
} PACKET_REPLACE_DATA_RULE;

typedef struct
{
  PACKET_REPLACE_DATA_RULE rule;
  PACKET_REPLACE_DATA_RULE* nextRule;
} RULE_LIST_ITEM;

/********************************/
/*      GLOBALS        */
/********************************/
RaspModule g_module = {0,0,0};
RaspHandle g_rasps[RASP_MAX_XCONNS];
void* g_raspsSemaphores[RASP_MAX_XCONNS];
void* g_raspTaskCreationSemaphore;
EVENT_PAYLOAD_BUFFER g_pPayloadBuffers[NUM_PAYLOAD_BUFFERS];
int g_iLastBufferIndex;

static RASP_CAPS raspCapabilities =
{
  0xFFFFFFFF,   /* supported_events */
  0,            /* event_timer_rate x*/
  1,            /* num_rasps  */
  10,           /* max_event_num_in_fifo  */
  NUM_PAYLOAD_BUFFERS,  /* num_of_payload_buffers */
  16,           /* number_of_filters  */
  1,            /* event_generation_every_slot_time      */
  1,            /* PCR_stamp  */
  1,            /* local_clock_stamp  */
  1,            /* trigger_by_event */
  1,            /* trigger_by_time  */
};


/********************************/
/************************************************************/
/*  UTILITY FUNCTIONS */
/************************************************************/

/* prototypes */
static void ResetRaspHandle(RaspHandle * prh);

/************************************************************/
RaspHandle* XconnToRaspHandle(XCONNECTION xconn)
/************************************************************/
{

  int idx;
  for (idx =0; idx <= g_module.m_numActiveRaspHandles;idx++)
  {
    if (xconn == g_rasps[idx].m_xconnection)
      return &g_rasps[idx];
  }
  return XNULL;
}




ScidHandle* RaspHandleToScidHandle(RaspHandle* pRaspHandle, XUSHORT scid)
{
  int i;
  for (i=0 ; i<pRaspHandle->m_numActiveScids ; ++i)
  {
    if (pRaspHandle->m_scids[i].m_scid == scid)
      return &pRaspHandle->m_scids[i];
  }
  return XNULL;
}

/************************************************************/
//XSTATUS ScidHandleFromScid(XUSHORT scid,RaspHandle** ppRaspHandle, ScidHandle** ppScidHandle)
/************************************************************/
/*
  THIS IS VERY TEMPORARY, SINCE SCID IS NOT GURANTEED TO BE
  UNIQUE ACROSS XCONNECTIONS, WE MUST HAVE SOME PLATFORM DEPENDENT
  WAY OF MAPPING TSP_CALLBACK TO XCONNECTION (MAYBE TUNER_ID/FILTER_ID?)
*/
/*
{

  int rasscidx, scididx;
  for (rasscidx =0; rasscidx <= g_module.m_numActiveRaspHandles;rasscidx++)
  {
    for (scididx = 0;scididx < g_rasps[rasscidx].m_numActiveScids;scididx++)
    if (scid == g_rasps[rasscidx].m_scids[scididx].m_scid)
    {
      *ppRaspHandle = & g_rasps[rasscidx];
      *ppScidHandle = &g_rasps[rasscidx].m_scids[scididx];




      return X_OK;
    }
  }
  return X_ERROR;
}
*/
/************************************************************/
RaspHandle * CreateRaspHandle(XCONNECTION xconn)
/************************************************************/
{
  int idx,i;
  for (idx =0; idx <= g_module.m_numActiveRaspHandles;idx++)
  {
    if (xconn == g_rasps[idx].m_xconnection)
      return XNULL;

    if (INVALID_XCONNECTION == g_rasps[idx].m_xconnection)
    {
      ResetRaspHandle (& g_rasps[idx]);
      g_rasps[idx].m_xconnection = xconn;
      g_rasps[idx].m_xconn_offset = idx;

      for (i = 0;i<MAX_SCIDS_PER_XCONN;i++)
        g_rasps[idx].m_scids[i].m_scid = INVALID_SCID;

      /*hack meanwhile since ResetRaspHandle decreases the counter */
      g_module.m_numActiveRaspHandles+= 2;

      return & g_rasps[idx];
    }
  }
  return XNULL;
}

/************************************************************/
ScidHandle * CreateScidHandle(RaspHandle * prh, XUSHORT scid)
{

  int idx;
  for (idx =0; idx <= MAX_SCIDS_PER_XCONN;idx++)


  {
    if (INVALID_SCID == prh->m_scids[idx].m_scid)
    {
      prh->m_scids[idx].m_scid = scid;
      prh->m_numActiveScids++;
      prh->m_scids[idx].m_scrambling = 0;
      return & prh->m_scids[idx];
    }
  }
  return XNULL;
}

/************************************************************/
void ResetRaspHandle(RaspHandle * prh)
{
  int i;
  if (XNULL == prh) return;


  prh->m_raspEvents = 0;
  prh->m_pfEventNotify = XNULL;
  prh->m_pfOverflowNotify = XNULL;
  prh->m_xconnection = INVALID_XCONNECTION;
  prh->m_eventThreshold =0;
  prh->m_notifyFirstPacket = 0;
  prh->m_generateTicks = 0;
  prh->m_numReplacmentBytes = 0;
  memset (prh->m_scids,0,sizeof(ScidHandle)*MAX_SCIDS_PER_XCONN);


  for (i =0;i<MAX_SCIDS_PER_XCONN;i++)
    prh->m_scids[i].m_scid = INVALID_SCID;

  prh->m_numActiveScids =0;
  prh->m_packetCounter = 0;
  prh->m_started = 0;
  g_module.m_numActiveRaspHandles --;

}




/********************************/



/*

    1. get time stamp from the system clock
    2. get the scid.
    3. identify the xconnection
    3. increment the packet counter
    5. check the bits
    6. build the event and post it to the event log...

    *. the assumtion that this whole thing is done in the ISR context.
      basically that usually means no semaphoring is allowed
  */

#if SIMULATE_TIME_CODE == 1
void FeedPacketsToRaspLow(void * pBuf, unsigned long numPackets, XCONNECTION xconn)
{

  unsigned long i;
  RaspHandle* prh;
  ScidHandle* phScid;
  XUCHAR packet_scrambling;
  XUCHAR * pPacket;
  RaspMessage msg;
  RASP_EVENT *pEvent;
  RASP_EVENT event;
  unsigned short iLastBBBits;

  pPacket = (unsigned char*)pBuf;

  for (i =0;i<numPackets;i++)
  {
    // if there's no RASP handle for the given XConnection or
    // if there's no Scid handle for the given located RASP handle - continue
    if ( !(prh =XconnToRaspHandle(xconn))  ||
         !(phScid = RaspHandleToScidHandle(prh, DSS_SCID(pPacket))))
    {
      pPacket+= RASP_PACKET_SIZE;
      if (prh && prh->m_notifyFirstPacket)
      {
        prh->m_notifyFirstPacket = 0;
        prh->m_packetCounter = 0;
        event.event_descriptor = 0;
        event.timer = X_NDS_OS_Get_Time_In_Ticks();
        event.scid = DSS_SCID(pPacket);
        event.packet_number = 0;
        event.event_descriptor |= FIRST_RECORDED_PACKET;
        msg.m_iXConnectionOffset = prh->m_xconn_offset;
        if (0 != rfifo_write(& prh->m_fifo, &event))
        {
          msg.m_iMessageType = RASP_MSG_XCONN_BUFFEROVERFLOW;
          X_NDS_OS_Send_MessageEx (g_module.rasp_task_handle,&msg, sizeof(RaspMessage));
        }
        else
        {
          msg.m_iMessageType = RASP_MSG_XCONN_EVENT;
          if (X_NDS_OS_STATUS_OK != X_NDS_OS_Send_MessageEx (g_module.rasp_task_handle, &msg, sizeof(RaspMessage)))
            continue;
        }
      }
      if (prh)
        prh->m_packetCounter++;
      continue;
    }

    if (! prh->m_started)
      return;

    if (phScid->m_numberOfEvents == 4)
    {
      if (phScid->m_lastEvents[(phScid->m_firstEvent+1)%4].
         event_descriptor & BUNDLE_BOUNDARY)
      {
        iLastBBBits = 0;
        for (i=1 ; i<4 ; ++i)
          if (phScid->m_lastEvents[(phScid->m_firstEvent+i)%4].
                event_descriptor & BUNDLE_BOUNDARY)
            iLastBBBits++;
        if (iLastBBBits>1)
        {
          phScid->m_lastEvents[phScid->m_firstEvent].event_descriptor |= TIME_CODE_FLAG;
//          printf("simulated time code event at %i\n",
//            phScid->m_lastEvents[phScid->m_firstEvent].packet_number);
        }
      }
      // if we found an event for the given scid event mask, report it.
      if (phScid->m_lastEvents[phScid->m_firstEvent].event_descriptor)
      {
        msg.m_iXConnectionOffset = prh->m_xconn_offset;
        if (0 != rfifo_write(& prh->m_fifo, & phScid->m_lastEvents[phScid->m_firstEvent]))
        {
          msg.m_iMessageType = RASP_MSG_XCONN_BUFFEROVERFLOW;
          X_NDS_OS_Send_MessageEx (g_module.rasp_task_handle,&msg, sizeof(RaspMessage));
        }
        else
        {
          msg.m_iMessageType = RASP_MSG_XCONN_EVENT;
          if (X_NDS_OS_STATUS_OK != X_NDS_OS_Send_MessageEx (g_module.rasp_task_handle, &msg, sizeof(RaspMessage)))
            continue;
        }
      }

      phScid->m_firstEvent = (phScid->m_firstEvent + 1) % 4;
      phScid->m_numberOfEvents -= 1;
    }

    pEvent = &phScid->m_lastEvents[(phScid->m_firstEvent+phScid->m_numberOfEvents)%4];
    pEvent->timer = X_NDS_OS_Get_Time_In_Ticks();
    pEvent->scid = DSS_SCID(pPacket);
    pEvent->event_descriptor = 0;



    if (prh->m_notifyFirstPacket) {
      prh->m_notifyFirstPacket = 0;
      prh->m_packetCounter = 0;
      pEvent->event_descriptor |= FIRST_RECORDED_PACKET;
    }

    // look for the BB bit if needed
    if (phScid->m_eventMask & BUNDLE_BOUNDARY)
      if (DSS_BB_BIT(pPacket))
      {
        pEvent->event_descriptor |= BUNDLE_BOUNDARY;
//        printf("BB Bit event at: %i\n", prh->m_packetCounter);
      }

    // look for scrabmling changes if needed
    if (phScid->m_eventMask & (CHANGES_ES_TO_NOT_SCRAMBLED |
                              CHANGES_ES_TO_EVEN_SCRAMBLED |
                              CHANGES_ES_TO_ODD_SCRAMBLED) )
    {
      /* check if *any* change has occured */
      packet_scrambling = DSS_SCRAMBLING_VALUE(pPacket);

      if ((phScid->m_scrambling != packet_scrambling))
      {
      /*  we know that a change has occured, now we need only to identify
        it and translate it to corrosponding RASP bit */
        phScid->m_scrambling = packet_scrambling;
        if (packet_scrambling == DSS_EVEN_SCRAMBLED)
          pEvent->event_descriptor |= CHANGES_ES_TO_EVEN_SCRAMBLED;
        else if (packet_scrambling == DSS_ODD_SCRAMBLED)
          pEvent->event_descriptor |= CHANGES_ES_TO_ODD_SCRAMBLED;
        else
          pEvent->event_descriptor |= CHANGES_ES_TO_NOT_SCRAMBLED;
      }
    }

    // check for event that can be found in the auxiliary packets
    if (phScid->m_eventMask & (RTS_FLAG | AUX_PACKET | TIME_CODE_FLAG))
    {
      if (DSS_IS_AUXILIARY_PACKET(pPacket))
      {
        if ((phScid->m_eventMask & AUX_PACKET))
          pEvent->event_descriptor |= AUX_PACKET;
        if ((phScid->m_eventMask & RTS_FLAG) && DSS_HAS_RTS(pPacket))
        {
          pEvent->RTS = DSS_RTS(pPacket);
          pEvent->event_descriptor |= RTS_FLAG;
        }
        if ((phScid->m_eventMask & TIME_CODE_FLAG) && DSS_HAS_TIME_CODE(pPacket))
        {
          pEvent->event_descriptor |= TIME_CODE_FLAG;
          printf("time code event at %ld\n", prh->m_packetCounter);
        }
      }
    }

    pEvent->packet_number = prh->m_packetCounter;

    // copy the payload to the oldest buffer if needed.
    if (phScid->m_keepMask & pEvent->event_descriptor)
    {
      // recycle if reached the end.
      if (++g_iLastBufferIndex == NUM_PAYLOAD_BUFFERS)
        g_iLastBufferIndex = 0;

      g_pPayloadBuffers[g_iLastBufferIndex].connectionHandle = xconn;
      g_pPayloadBuffers[g_iLastBufferIndex].packetNumber = pEvent->packet_number;
      memcpy(g_pPayloadBuffers[g_iLastBufferIndex].data, pBuf, RASP_PACKET_SIZE);
    }

    phScid->m_numberOfEvents++;
    prh->m_packetCounter++;

    pPacket+= RASP_PACKET_SIZE;
  }
}

#else
void FeedPacketsToRaspLow(void * pBuf, unsigned long numPackets, XCONNECTION xconn)
{

  unsigned long i;
  RaspHandle* prh;
  ScidHandle* phScid;
  XUCHAR packet_scrambling;
  XUCHAR * pPacket;
  RaspMessage msg;
  RASP_EVENT event;

  event.timer = X_NDS_OS_Get_Time_In_Ticks();


  pPacket = (unsigned char*)pBuf;

   for (i =0;i<numPackets;i++)
  {
    event.scid = DSS_SCID(pPacket);
    event.event_descriptor = 0;

    // if there's no RASP handle for the given XConnection or
    // if there's no Scid handle for the given located RASP handle - continue
    if ( !(prh =XconnToRaspHandle(xconn))  ||
         !(phScid = RaspHandleToScidHandle(prh, event.scid)))
    {
      pPacket+= RASP_PACKET_SIZE;
      if (prh)
        prh->m_packetCounter++;
      continue;
    }

    if (! prh->m_started)
      return;

    if (prh->m_notifyFirstPacket) {
      prh->m_notifyFirstPacket = 0;
      prh->m_packetCounter = 0;
      event.event_descriptor |= FIRST_RECORDED_PACKET;
    }

    // look for the BB bit if needed
    if (phScid->m_eventMask & BUNDLE_BOUNDARY)
      if (DSS_BB_BIT(pPacket))

      {
        event.event_descriptor |= BUNDLE_BOUNDARY;
      }

    // look for scrabmling changes if needed
    if (phScid->m_eventMask & (CHANGES_ES_TO_NOT_SCRAMBLED |
                              CHANGES_ES_TO_EVEN_SCRAMBLED |
                              CHANGES_ES_TO_ODD_SCRAMBLED) )
    {
      /* check if *any* change has occured */
      packet_scrambling = DSS_SCRAMBLING_VALUE(pPacket);

      if ((phScid->m_scrambling != packet_scrambling))
      {
      /*  we know that a change has occured, now we need only to identify
        it and translate it to corrosponding RASP bit */
        phScid->m_scrambling = packet_scrambling;
        if (packet_scrambling == DSS_EVEN_SCRAMBLED)
          event.event_descriptor |= CHANGES_ES_TO_EVEN_SCRAMBLED;
        else if (packet_scrambling == DSS_ODD_SCRAMBLED)
          event.event_descriptor |= CHANGES_ES_TO_ODD_SCRAMBLED;
        else
          event.event_descriptor |= CHANGES_ES_TO_NOT_SCRAMBLED;        
      }
    }

    // check for event that can be found in the auxiliary packets
    if (phScid->m_eventMask & (RTS_FLAG | AUX_PACKET | TIME_CODE_FLAG))
    {
      if (DSS_IS_AUXILIARY_PACKET(pPacket))
      {
//        printf("Aux at %i\n", prh->m_packetCounter);
        if ((phScid->m_eventMask & AUX_PACKET))
          event.event_descriptor |= AUX_PACKET;

        if ((phScid->m_eventMask & RTS_FLAG) && DSS_HAS_RTS(pPacket))
          event.event_descriptor |= RTS_FLAG;
        if ((phScid->m_eventMask & TIME_CODE_FLAG) && DSS_HAS_TIME_CODE(pPacket))
          event.event_descriptor |= TIME_CODE_FLAG;
      }
    }

    // if we found an event for the given scid event mask, report it.
    if (event.event_descriptor)
    {
      event.packet_number = prh->m_packetCounter;

      // copy the payload to the oldest buffer if needed.
      if (phScid->m_keepMask & event.event_descriptor)
      {
        // recycle if reached the end.
        if (++g_iLastBufferIndex == NUM_PAYLOAD_BUFFERS)
          g_iLastBufferIndex = 0;

        g_pPayloadBuffers[g_iLastBufferIndex].connectionHandle = xconn;
        g_pPayloadBuffers[g_iLastBufferIndex].packetNumber = event.packet_number;
        memcpy(g_pPayloadBuffers[g_iLastBufferIndex].data, pBuf, RASP_PACKET_SIZE);
      }

      msg.m_iXConnectionOffset = prh->m_xconn_offset;
      if (0 != rfifo_write(& prh->m_fifo, & event))
      {
        msg.m_iMessageType = RASP_MSG_XCONN_BUFFEROVERFLOW;
        X_NDS_OS_Send_MessageEx (g_module.rasp_task_handle,&msg, sizeof(RaspMessage));
      }
      else
      {
        msg.m_iMessageType = RASP_MSG_XCONN_EVENT;
        if (X_NDS_OS_STATUS_OK != X_NDS_OS_Send_MessageEx (g_module.rasp_task_handle, &msg, sizeof(RaspMessage)))
          continue;
      }
    }

    prh->m_packetCounter++;
    
    pPacket+= RASP_PACKET_SIZE;
  }
}
#endif
/************************************************************/
/*            INTERFACE              */
/************************************************************/


/**************************************************************************************************
5.2.  RASPLDI_SetEventNotifyFunction
Description:  Informs the RASP Driver which function to call to report events to the RASP
        high-level component.
Called by:    RASP High-Level Component

This function informs the RASP Driver which function to call when the RASP event FIFO
reaches the high watermark specified by RASPLDI_Configure (Page 10),
or immediately (in the case of packet replacement).

12 june 2003 skroner: the function prototype in raspldi.h is diffrent than the one in xtt-067F
**************************************************************************************************/
XSTATUS RASPLDI_SetEventNotifyFunction(XCONNECTION connectionHandle,
                    RASP_EVENT_NOTIFY_FUNCTION RaspEventNotifyFunction)
{
  RaspHandle * prh = XNULL;

  prh = XconnToRaspHandle (connectionHandle);
  if (XNULL == prh) return X_ERROR;
  prh->m_pfEventNotify = RaspEventNotifyFunction;
  return X_OK;

}

/**************************************************************************************************

5.3.  RASPLDI_SetOverflowNotifyFunction
Description:  Informs the RASP Driver which function to call when the RASP event FIFO overflows.
Called by: RASP High-Level Component

12 june 2003 skroner: the function prototype in raspldi.h is diffrent than the one in xtt-067F


**************************************************************************************************/

XSTATUS RASPLDI_SetOverflowNotifyFunction(  XCONNECTION connectionHandle,
                      RASP_OVERFLOW_NOTIFY_FUNCTION RaspOverflowNotifyFunction)

{
  RaspHandle * prh = XNULL;
  prh = XconnToRaspHandle (connectionHandle);
  if (XNULL == prh) return X_ERROR;
  prh->m_pfOverflowNotify  = RaspOverflowNotifyFunction;
  return X_OK;

}



/**************************************************************************************************
5.4.  RASPLDI_Configure
Description:  Configures the RASP Driver, including setting the high watermark for the RASP event FIFO.
Called by: RASP High-Level Component
**************************************************************************************************/

XSTATUS RASPLDI_Configure (XCONNECTION connectionHandle,
               TRIGGER_EXECUTOR TriggerExecutor,
               XUSHORT eventHighWatermark,
               XUSHORT timeHighWatermark,
               F_RASP_EV_MASK scidIndependentEvents)

{
  RaspHandle * prh = XNULL;
  /* see previous remarks :
    for now : we'll support only TriggerExecutor == F_TRIGGER_BY_EVENT
  */

  if (F_TRIGGER_BY_TIME == TriggerExecutor)
    return X_ERROR;

  prh = XconnToRaspHandle(connectionHandle);

  if (XNULL == prh)
    return X_ERROR;



  if (FIRST_RECORDED_PACKET & scidIndependentEvents)
    prh->m_notifyFirstPacket = 1;
  if (INTERNAL_RASP_TICK & scidIndependentEvents)
    prh->m_generateTicks = 1;
  prh->m_eventThreshold = eventHighWatermark;


  return X_OK;

}


XSTATUS RASPLDI_GetCapabilities(RASP_CAPS *RaspCaps)
{
  raspCapabilities.event_timer_rate = X_NDS_OS_Time_Tick_Per_Sec();
  raspCapabilities.local_clock_stamp = X_NDS_OS_Get_Time_In_Ticks();
  *RaspCaps = raspCapabilities;
  return(X_OK);
}


/***************************************************************************/
XSTATUS RASPLDI_SetEventMask(XCONNECTION connectionHandle,
          XUCHAR FilterNum,
          XUSHORT scid,
          F_RASP_EV_MASK EventMask,
          F_RASP_EV_MASK PayloadMask)
/***************************************************************************/
{
  RaspHandle * prh = XNULL;
  ScidHandle * pScid = XNULL;

  if ((prh = XconnToRaspHandle (connectionHandle)) == XNULL)
    return X_ERROR;
  if ( ((pScid = RaspHandleToScidHandle(prh, scid)) == XNULL) &&
       ((pScid = CreateScidHandle(prh, scid)) == XNULL) )
      return X_ERROR;

  pScid->m_eventMask = EventMask;
  pScid->m_keepMask = PayloadMask;
  #if SIMULATE_TIME_CODE == 1
  pScid->m_firstEvent = 0;
  pScid->m_numberOfEvents = 0;
  #endif
  return X_OK;
}

/***************************************************************************/
XSTATUS RASPLDI_Start(XCONNECTION connectionHandle)
/***************************************************************************/
{
  RaspHandle * prh;
        RaspMessage msg;

  /*
  here we should
  1. actually increment the active rasps counter
  2. in the first start() create our task

  */
  prh = XconnToRaspHandle(connectionHandle);


  if (XNULL == prh)
    return X_ERROR;

        msg.m_iMessageType = RASP_MSG_XCONN_START;
        msg.m_iXConnectionOffset = prh->m_xconn_offset;
  if (X_NDS_OS_STATUS_OK != X_NDS_OS_Send_MessageEx (g_module.rasp_task_handle, &msg, sizeof(RaspMessage)))
    return X_ERROR;

  return X_OK;

}

/**************************************************************************************************
5.1.  RASPLDI_Reset
Description:  Clears the RASP hardware and prepares it for receiving new configuration settings.

Called by:    RASP High-Level Component

This function should be called prior to performing a new recording on the XTV disk to
clear the current configuration (active software filters, interrupts, and counters)
for purposes of RASP event reporting.  This also terminates the notification
of any events from a previous RASP configuration.

**************************************************************************************************/
/*
  this is effectivly the stop command
  its being called prior to any other other xconnection
  related command

*/
XSTATUS RASPLDI_Reset (XCONNECTION  connectionHandle)
{

  RaspHandle * prh;
        RaspMessage msg;
  prh = XconnToRaspHandle (connectionHandle);
  if (XNULL != prh)
  {
          msg.m_iMessageType = RASP_MSG_XCONN_STOP;
          msg.m_iXConnectionOffset = prh->m_xconn_offset;
    X_NDS_OS_Send_MessageEx (g_module.rasp_task_handle, &msg, sizeof(RaspMessage));
          X_NDS_OS_RequestSemaphore(g_raspsSemaphores[prh->m_xconn_offset]);
          X_NDS_OS_ReleaseSemaphore(g_raspsSemaphores[prh->m_xconn_offset]);
    ResetRaspHandle (prh);
  }
  CreateRaspHandle (connectionHandle);
  return X_OK;
}

/* allocate all static resources i.e.
  resources that is alive as long as the entire process is alive */
XSTATUS Rasp_Init()
{
  int rasp_idx;

#if SIMULATE_TIME_CODE == 1
  printf("RASP Simulator expects packets of 130 bytes with bb bits.\n");
#else
  printf("RASP Simulator expects packets of 130 bytes with bb bits and "
          "time codes before each GOP.\n");
#endif

  if (g_module.m_isActive)
    return X_ERROR;

        for (rasp_idx = 0;rasp_idx < RASP_MAX_XCONNS;rasp_idx++)
  {
          X_NDS_OS_CreateSemaphore(&g_raspsSemaphores[rasp_idx], 0);
    ResetRaspHandle (& g_rasps[rasp_idx]);
    rfifo_init(& g_rasps[rasp_idx].m_fifo);
  }

  g_module.m_numActiveRaspHandles = 0;
  g_module.quit = 0;

  // initialize the payload buffers.
  g_iLastBufferIndex = -1;
  memset(g_pPayloadBuffers, 0, sizeof(EVENT_PAYLOAD_BUFFER)*NUM_PAYLOAD_BUFFERS);

  X_NDS_OS_CreateSemaphore(&g_raspTaskCreationSemaphore, 0);
  if (X_NDS_OS_CreateProcess("rasp_task",
               (X_NDS_OS_MAIN_FUNCTION *)& rasp_task,
               RASP_TASK_PRIOR,
               RASP_TASK_STACK_SIZE,
               RASP_TASK_QUEUE_MSG_SIZE,
               sizeof(RaspMessage),
               & g_module.rasp_task_handle ) != X_NDS_OS_STATUS_OK)
               return X_ERROR;


  X_NDS_OS_RequestSemaphore(g_raspTaskCreationSemaphore);
  X_NDS_OS_ReleaseSemaphore(g_raspTaskCreationSemaphore);
  return X_OK;
}

/* shouldn't really be called since we're always running */
XSTATUS Rasp_Shut()
{
  RaspMessage msg;
  if (!g_module.m_isActive)
    return X_ERROR;


  msg.m_iMessageType = RASP_MSG_QUIT;
  g_module.quit = 1;
  X_NDS_OS_Send_MessageEx (g_module.rasp_task_handle, &msg, sizeof(RaspMessage));
  g_module.m_isActive = 0;

  return X_OK;
}



XSTATUS RASPLDI_GetTimerAndPacketNumber(XCONNECTION connectionHandle,
                                        XULONG *time,
                                        XULONG *packetNumber) {

  int currentIndex;


  if (g_iLastBufferIndex == -1)
    return X_ERROR;

  currentIndex = g_iLastBufferIndex;
  do
  {
    if (g_pPayloadBuffers[currentIndex].connectionHandle == connectionHandle)
    {
      *packetNumber = g_pPayloadBuffers[currentIndex].packetNumber+1; // FIXME: not sure why
      *time = X_NDS_OS_Get_Time_In_Ticks();
      return X_OK;
    }
    if (--currentIndex < 0)
      currentIndex = NUM_PAYLOAD_BUFFERS-1;
  } while (currentIndex != g_iLastBufferIndex);
  return X_ERROR;



}

XSTATUS RASPLDI_GetTSPayload(XCONNECTION connectionHandle,
          XULONG packetNumber,
                XUCHAR buffer[188])
{
  int currentIndex;

  if (g_iLastBufferIndex == -1)
    return X_ERROR;

  currentIndex = g_iLastBufferIndex;
  do
  {
    if (g_pPayloadBuffers[currentIndex].connectionHandle == connectionHandle)
    {
      if (packetNumber == g_pPayloadBuffers[currentIndex].packetNumber)
        memcpy(buffer, g_pPayloadBuffers[currentIndex].data, 188);
        return X_OK;
    }
    if (--currentIndex < 0)
      currentIndex = NUM_PAYLOAD_BUFFERS-1;
  } while (currentIndex != g_iLastBufferIndex);
  return X_ERROR;
}

XSTATUS RASPLDI_ReplacePackets(XCONNECTION connectionHandle,
                 XUSHORT scid,
                 XUCHAR FromByte,
                 XUCHAR NumBytes,
                 XUCHAR *ReplaceData)
{
  return X_OK;
}



