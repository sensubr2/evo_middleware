/***************************************************************************** \
  Copyright (C) 2003  : NDS Ltd. 

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

extern "C"{
#include "ms_xdebug.h"
#include "ms_utils.hpp"     /*!< @brief for MIN macro */
}

#include "user_content_decoder_starter.hpp"
#include "decoder_writer.hpp"

using namespace MSCPP;

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_USER_CONTENT_DECODER_STARTER_FILE_ID, "UCDECSTART");

MSCPP::USER_CONTENT_DECODER_STARTER::USER_CONTENT_DECODER_STARTER()
{
    XDEBUG_DEFINE_FUNC_INFO("CTOR");
    XDEBUG_TRACE1_0("IN");
    m_num_decoder_writers = 0;
    m_state = E_UCDS_STATE_IDLE;
}

/* Dtor */
MSCPP::USER_CONTENT_DECODER_STARTER::~USER_CONTENT_DECODER_STARTER()
{
    XDEBUG_DEFINE_FUNC_INFO("DTOR");
    XDEBUG_TRACE1_0("IN");
}

void MSCPP::USER_CONTENT_DECODER_STARTER::Start(DW_START_PARAMS decoder_writers_params[], int num_decoder_writers)
{
    XDEBUG_DEFINE_FUNC_INFO("Start");

    MS_ASSERT(m_state == E_UCDS_STATE_IDLE);
    MS_ASSERT(num_decoder_writers <= MAX_DECODER_WRITERS);

    m_num_decoder_writers = MIN(num_decoder_writers, MAX_DECODER_WRITERS);

    for(int i=0; i<m_num_decoder_writers; i++)
    {
        m_decoder_writers[i].input_params=decoder_writers_params[i];
        m_decoder_writers[i].p_this = this;
        m_decoder_writers[i].is_registered=XFALSE;
        m_decoder_writers[i].was_write_done=XFALSE;

        if (m_decoder_writers[i].input_params.should_wait_for_write == XTRUE)
        {
            m_decoder_writers[i].input_params.p_decoder_writer->RegisterRateBufferStateCallback(DataWrittenCallback, &m_decoder_writers[i]);
            m_decoder_writers[i].is_registered=XTRUE;
        }
    }

    if (PendingWritesCompleted())
    {
        StartDecoders();
        m_state=E_UCDS_STATE_IDLE;
    }
    else
    {
        m_state = E_UCDS_STATE_WAITING;
    }
}

bool MSCPP::USER_CONTENT_DECODER_STARTER::IsWaiting()
{
    bool status;
    XDEBUG_DEFINE_FUNC_INFO("IsWaiting");

    if(m_state == E_UCDS_STATE_WAITING)
    {
        status=true;
    }
    else
    {
        status=false;
    }
    return status;
}

void MSCPP::USER_CONTENT_DECODER_STARTER::Stop()
{
    for (int i=0; i<m_num_decoder_writers; i++)
    {
        if (m_decoder_writers[i].is_registered == XTRUE)
        {
            m_decoder_writers[i].input_params.p_decoder_writer->UnregisterDataWrittenCallback();

        }
    }
    m_num_decoder_writers=0;
    m_state = E_UCDS_STATE_IDLE;
}

XBOOL MSCPP::USER_CONTENT_DECODER_STARTER::PendingWritesCompleted()
{
    XBOOL ret=XTRUE; /* by default all completed unless we find someone who is not*/
    for (int i=0; i<m_num_decoder_writers; i++)
    {
        if (m_decoder_writers[i].input_params.should_wait_for_write == XTRUE &&
            m_decoder_writers[i].was_write_done == XFALSE)
        {
            ret=XFALSE;
            break;
        }
    }
    return ret;
}


void MSCPP::USER_CONTENT_DECODER_STARTER::StartDecoders()
{
    for (int i=0; i<m_num_decoder_writers; i++)
    {
        /* Send a SET_SPEED command to the decoder writers only for Video, rather than calling SetSpeed on them
        directly as it gives us the option to set I-frame trick modes. */
        DEST_CMD dest_command;

        dest_command.tag = E_DEST_CMD_SET_SPEED_TAG;
        dest_command.data.set_speed_data.p_item             = m_decoder_writers[i].input_params.p_item;
        dest_command.data.set_speed_data.speed              = m_decoder_writers[i].input_params.decoder_speed;
        dest_command.data.set_speed_data.is_reverse_blocks  = XFALSE;
        dest_command.data.set_speed_data.is_key_frame = m_decoder_writers[i].input_params.is_I_frame_mode;

        m_decoder_writers[i].input_params.p_decoder_writer->Command(
                    (MSCPP::MS_SRC_PUSH*)m_decoder_writers[i].input_params.p_item->GetFirstFilter(),
                    &dest_command);

        /* If the decoder speed and requested speed are not equal we need to call the SetSpeed API
        in order to ensure the two speeds are correctly set (since you can only pass one in the
        DEST_CMD structure,*/
        if (m_decoder_writers[i].input_params.decoder_speed !=
                m_decoder_writers[i].input_params.requested_speed)
        {
            m_decoder_writers[i].input_params.p_decoder_writer->SetSpeed(
                    m_decoder_writers[i].input_params.decoder_speed,
                    m_decoder_writers[i].input_params.requested_speed);
        }
    }
}

void MSCPP::USER_CONTENT_DECODER_STARTER::DataWrittenCallback(void *p_user_data, XBOOL is_rate_buffer_full)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DataWrittenCallback");

    MSCPP::USER_CONTENT_DECODER_STARTER::UCDS_DECODER_WRITER_INFO *p_info = (MSCPP::USER_CONTENT_DECODER_STARTER::UCDS_DECODER_WRITER_INFO*) p_user_data;
    MSCPP::USER_CONTENT_DECODER_STARTER *p_this = p_info->p_this;

    MS_ASSERT(p_this->m_state == E_UCDS_STATE_WAITING);

    if(is_rate_buffer_full)
    {
        for(int i=0;i<p_this->m_num_decoder_writers;i++)
        {
            if( p_this->m_decoder_writers[i].is_registered)
            {
                p_this->m_decoder_writers[i].is_registered=XFALSE;
                p_this->m_decoder_writers[i].was_write_done=XTRUE;
            }
        }
    }
    else
    {
        p_info->is_registered=XFALSE;
        p_info->was_write_done=XTRUE;
    }

    if (p_this->PendingWritesCompleted())
    {
        for (int i=0; i<p_this->m_num_decoder_writers; i++)
        {
            p_this->m_decoder_writers[i].input_params.p_decoder_writer->UnregisterDataWrittenCallback();
        }
        p_this->StartDecoders();
        p_this->m_state=E_UCDS_STATE_IDLE;
    }
}

void MSCPP::USER_CONTENT_DECODER_STARTER::StartListenDecoderBufferFullEvent(DW_START_PARAMS decoder_writers_params[], int num_decoder_writers)
{
    XDEBUG_DEFINE_FUNC_INFO("StartListenDecoderBufferFullEvent");

    MS_ASSERT(num_decoder_writers <= MAX_DECODER_WRITERS);

    m_num_decoder_writers = MIN(num_decoder_writers, MAX_DECODER_WRITERS);

    for(int i=0; i<m_num_decoder_writers; i++)
    {
        m_decoder_writers[i].input_params = decoder_writers_params[i];
        XDEBUG_TRACE1_2("registering 'free space event'. decoder type = %d, p_decoder_writer=%x",
                m_decoder_writers[i].input_params.type,
                m_decoder_writers[i].input_params.p_decoder_writer);
        m_decoder_writers[i].p_this = this;
        m_decoder_writers[i].input_params.p_decoder_writer->RegisterRateBufferFullEvent(DecoderBufferFullCallback, &m_decoder_writers[i]);
    }
}

void MSCPP::USER_CONTENT_DECODER_STARTER::StopListenDecoderBufferFullEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("StopListenDecoderBufferFullEvent");
    for (int i=0; i<m_num_decoder_writers; i++)
    {
        XDEBUG_TRACE1_1("unregistering 'free space event'. decoder type = %d",m_decoder_writers[i].input_params.type);
        m_decoder_writers[i].input_params.p_decoder_writer->UnregisterBufferFullCallback();
    }
    m_num_decoder_writers=0;
}

void MSCPP::USER_CONTENT_DECODER_STARTER::DecoderBufferFullCallback(void *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DecoderBufferFullCallback");

    MSCPP::USER_CONTENT_DECODER_STARTER::UCDS_DECODER_WRITER_INFO *p_info = (MSCPP::USER_CONTENT_DECODER_STARTER::UCDS_DECODER_WRITER_INFO*) p_user_data;
    MSCPP::USER_CONTENT_DECODER_STARTER *p_this = p_info->p_this;

    /* if in one of the decoders buffer there is no space we're starting all of the decoders */
    XDEBUG_TRACE1_0("calling set speed to decoder_writers");
    p_this->StartDecoders();
    p_this->StopListenDecoderBufferFullEvent();

    return;
}