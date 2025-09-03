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
*  File Name           :  xdvbci_session.h
*  Author              :  Babu Shanmugam
*  Originated          :  26, Nov, 2007
*
*  Description         :  Definitions macros used in the session layer
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

     /* Tag name                    value   host <-> module */

#define Topen_session_request       0x91    /*  <---    */

#define Topen_session_response      0x92    /*  --->    */

#define Tcreate_session             0x93    /*  --->    */

#define Tcreate_session_response    0x94    /*  <---    */

#define Tclose_session_request      0x95    /*  <--->   */

#define Tclose_session_response     0x96    /*  <--->   */

#define Tsession_number             0x90    /*  <--->   */


/*  Open Session Status MACROS  */
#define SESSION_OPENED          0x00
#define RESOURCE_NON_EXISTENT   0xF0    /**/
#define RESOURCE_UNAVAIL        0xF1    /*  SESSION_NOT_OPENED STATUS */
#define RESOURCE_VERSION_LOWER  0xF2    /**/
#define RESOURCE_BUSY           0xF3    /**/


/*  Close session Status MACROS */
#define SESSION_CLOSE_OK            0x00
#define SESSION_NB_NOT_ALLOCATED    0xF0


#define SESSION_HANDLE_SIZE (65536/16) /*Can support upto 4096 sessions*/

typedef struct __xdvbci_session_inst {
    int32_t                         trsptHndle; /*The handle returned by the transport layer*/
    uint32_t                        resourceIdentifier; /* defined in xdvci_resource.h */
    struct __xdvbci_session_inst    *next;
    struct __xdvbci_session_inst    *prev;
}XDVBCI_SESSION_INST;


typedef struct __xdvbci_session_inst* XDVBCI_SESSION_HANDLE;


typedef struct __session_layer_inst {
    XDVBCI_SESSION_HANDLE   sessionHndleHead;
    OS_EVENT                *gpDVBCISessionSem;
    uint8_t                 *sessionChunk;
    uint16_t                chunkMidSize;
    uint16_t                numSessions;
    uint8_t                 *dataReceived;
    uint8_t                 sizeDataReceived;
}SESSION_LAYER_INST;



