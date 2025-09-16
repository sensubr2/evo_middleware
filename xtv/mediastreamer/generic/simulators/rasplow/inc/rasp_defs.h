#ifndef __RASP_DEFS_H
#define __RASP_DEFS_H

#include "porting.h"
#include "xtvtypes.h"
#include "raspldi.h"
#include "raspfifo.h"
#include "xporting.h"

#define RASP_PACKET_SIZE       130
#define MAX_SCIDS_PER_XCONN    3
#define EVENT_FIFO_SIZE        50
#define RASP_MAX_XCONNS        500

#define INVALID_XCONNECTION 0xFFFFFFFF
#define INVALID_SCID      0x1FFF

#define RASP_TASK_PRIOR        X_NDS_OS_PRIORITY_04
#define RASP_TASK_STACK_SIZE    1024
#define RASP_TASK_QUEUE_MSG_SIZE  10

typedef struct
{
  XUSHORT     m_scid;
  XULONG      m_eventMask;
  XULONG      m_keepMask;
  XUCHAR      m_scrambling;
  RASP_EVENT  m_lastEvents[4];
  XUSHORT     m_firstEvent;
  XUSHORT     m_numberOfEvents;
} ScidHandle;


typedef struct
{
  F_RASP_EV_MASK                 m_raspEvents;
  RASP_EVENT_NOTIFY_FUNCTION     m_pfEventNotify;
  RASP_OVERFLOW_NOTIFY_FUNCTION  m_pfOverflowNotify;
  XCONNECTION                    m_xconnection;
  XUSHORT                        m_xconn_offset;
  XULONG                         m_eventThreshold;
  XUSHORT                        m_numActiveScids;
  ScidHandle                     m_scids[MAX_SCIDS_PER_XCONN];
  XUCHAR                         m_notifyFirstPacket;
  XUCHAR                         m_generateTicks;
  XUCHAR                         m_numReplacmentBytes;
  XULONG                         m_packetCounter;
  rasp_fifo                      m_fifo;
  XUCHAR                         m_started;
} RaspHandle;



typedef struct _RaspModule
{
  unsigned char    m_numActiveRaspHandles;
  unsigned long    rasp_task_handle;
  unsigned char    m_isActive;
  unsigned char    quit;
}RaspModule;

typedef enum _RaspMessageTypes
{
  RASP_MSG_XCONN_EVENT = 1,
  RASP_MSG_XCONN_BUFFEROVERFLOW,
  RASP_MSG_XCONN_START,
  RASP_MSG_XCONN_STOP,
  RASP_MSG_QUIT,
}RaspMessageTypes;


typedef struct _RaspMessage
{
  char m_iMessageType;
  unsigned int m_iXConnectionOffset;
} RaspMessage;


void rasp_task();


#endif //#ifndef __RASP_DEFS_H
