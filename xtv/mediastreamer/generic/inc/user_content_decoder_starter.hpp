/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:
    The transition controller is responsible of managing the transition
    between speed and positions. It is also responsible of setting the
    initial speed and position.
    Durint a transition - the controller performs a sequence of actions
    which are required for that transition. Some of the actions are
    asynchronous and therefore the controller will change state and wait
    for the action to complete. The controller does not have a state
    machine but has a states for the position in the current sequence.

    When the transition needs to perform some action it can:
    (a) Send a command to the first/last filter in the chain.
    (b) Ask the item to perform some action and wait for the callback.
          Callbacks are implemented by exposing a function that the item
          calls when the action is done.

  ===========================================================================

\*****************************************************************************/

#ifndef USER_CONTENT_DECODER_STARTER_H
#define USER_CONTENT_DECODER_STARTER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#ifdef __cplusplus 
extern "C"
{
#endif
#include "ms.h"
#include "ms_types.h"
#include "xtvtypes.h"
#ifdef __cplusplus
}
#endif 

#ifdef __cplusplus
namespace MSCPP
{
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

    typedef struct _DW_START_PARAMS {
	DECODER_WRITER_FILTER *p_decoder_writer;
	XBOOL should_wait_for_write;
	MS_COMPONENT_TYPE type;
	int32_t  decoder_speed;
	int32_t  requested_speed;
        ITEM * p_item;
        XBOOL is_I_frame_mode;
    } DW_START_PARAMS;
        

#define MAX_DECODER_WRITERS (3)

/* item object */
#ifdef __cplusplus

class USER_CONTENT_DECODER_STARTER
{
public:

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

    
/* Constructor */
    USER_CONTENT_DECODER_STARTER();
    
    
/* Dtor */
    ~USER_CONTENT_DECODER_STARTER();
    
    void Start(DW_START_PARAMS *decoder_writers_params, int num_decoder_writers);

    void Stop();
    bool IsWaiting();
    void StartDecoders();
    
    void StartListenDecoderBufferFullEvent(DW_START_PARAMS decoder_writers_params[], int num_decoder_writers);
    
    void StopListenDecoderBufferFullEvent();

private:

    typedef struct _UCDS_DECODER_WRITER_INFO
    {
	DW_START_PARAMS              input_params;
	XBOOL                        is_registered;
	XBOOL                        was_write_done;
	USER_CONTENT_DECODER_STARTER *p_this; /* used for retrieving "this" from the user data passed to decoder writer callback */
    } UCDS_DECODER_WRITER_INFO;

    typedef enum _UCDS_STATE {
	E_UCDS_STATE_IDLE,
	E_UCDS_STATE_WAITING
    } UCDS_STATE;

    static void DataWrittenCallback(void *p_user_data, XBOOL is_rate_buffer_full);
    static void DecoderBufferFullCallback(void *p_user_data);
    

    XBOOL PendingWritesCompleted();

    UCDS_DECODER_WRITER_INFO m_decoder_writers[MAX_DECODER_WRITERS];
    int                      m_num_decoder_writers;
    UCDS_STATE               m_state;
    
};
};
#endif /* #ifdef __cplusplus */

#endif /* USER_CONTENT_DECODER_STARTER_H */
