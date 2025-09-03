/*****************************************************************************
*  Copyright (c) 2007  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  DVB-CI implementation
*  File Name           :  xdvbci_transport.h
*  Author              :  Babu Shanmugam
*  Originated          :  26, Nov, 2007
*
*  Description         :  Definitions macros used in the transport layer
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

     /* Tag name        value   host <-> module */

#define TSB             0x80    /*  <----   */

#define TRCV            0x81    /*  ---->   */

#define Tcreate_t_c     0x82    /*  ---->   */

#define Tc_t_c_reply    0x83    /*  <----   */

#define Tdelete_t_c     0x84    /*  <---->  */

#define Td_t_c_reply    0x85    /*  <---->  */

#define Trequest_t_c    0x86    /*  <----   */

#define Tnew_t_c        0x87    /*  ---->   */

#define Tt_c_error      0x88    /*  ---->   */

#define Tdata_last      0xA0    /*  <---->  */

#define Tdata_more      0xA1    /*  <---->  */


#define STATUS_BYTE_DATA_AVAILABLE      (0x40)
#define STATUS_BYTE_DATA_NOT_AVAILABLE  (0x0)

#define ERROR_CODE_NO_TRANSPORT_CONNECTIONS (0x1)

#define MAXIMUM_CREATION_TIMEOUT (2000) /*2 secs, need to confirm*/

typedef struct __trspt_data_node {
    char                *pData;
    size_t              dataSize;
    struct __trspt_data_node    *next;
}TRSPT_DATA_NODE;


typedef struct __trspt_data_info {
    struct __trspt_data_node *firstNode;
    int               numNodes;
}TRSPT_DATA_INFO;

typedef struct __xdvbci_transport_inst {
    uint32_t                creationTimestamp;
    uint8_t                 transport_id;       /*can be from 1 to 255, 0 - reserved*/
    uint8_t                 slot_no;
    uint8_t                 receive_flag;
    uint8_t                 awaitingDataLast;
    int                     sizeDataGathered;   /*size of data gathered during 'datamore'*/
    TRSPT_DATA_INFO         dataInfo;           /*This keeps track of the pointers*/
    int32_t                 session_handle;     /*associated session handle*/
    struct __xdvbci_transport_inst *next;               /* next member in this list */
    struct __xdvbci_transport_inst *prev;               /* previous member in this list */
}XDVBCI_TRSPT_INST;

typedef struct __xdvbci_transport_inst* XDVBCI_TRSPT_HANDLE;

typedef enum {
    DVBCI_CLOSED,
    DVBCI_OPENED,
    DVBCI_WORKING,
    DVBCI_REMOVED,
    DVBCI_INSERTED,
    DVBCI_NOT_READY,
    DVBCI_ATTACHED,
    DVBCI_READY
}DVBCI_STATE;

typedef struct __xdvbci_device_inst {
    int         deviceFD;
    DVBCI_STATE deviceState;
    DeviceName  sourceName;
    size_t      bufferSize;
    uint8_t     slotNum;
}XDVBCI_DEVICE_INST;


typedef struct __trspt_layer_inst {
    XDVBCI_DEVICE_INST  dvbciDevice[MAX_NUMBER_SLOTS];
    OS_EVENT            *gpDVBCItrsptSem;
    uint8_t             gtransportIDIndex[256];
    XDVBCI_TRSPT_HANDLE gTrsptListHead;
    uint8_t             numTransportConnections; /*Lets maintain the numTransportConnections
                                          *here in a static structure rather than 
                                          *having a global int variable
                                          */    
}TRSPT_LAYER_INST;


CI_STATUS xdvbci_trsptInit(void);



