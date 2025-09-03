/*
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#include <errno.h>
#include <math.h>
/* Pulse Audio Headers*/
#include <pulse/simple.h>
#include <pulse/error.h>

#include <pulse/pulseaudio.h>
#include <pulse/thread-mainloop.h>
#include <pulsecore/macro.h>


#include "shim_output.h"
#include "shim_debug.h"
#include "shim_pulseaudio.h"


#define SHIM_PULSE_SAMPLE_FORMAT_48K    48000
#define SHIM_PULSE_SAMPLE_FORMAT_44_1K    44100
#define SHIM_PULSE_AUDIO_CHANNELS   2
#define SHIM_PULSE_SERVER "NDS_PULSE_SERVER"
#define MAX_ATTENUATION_LEVEL 26
#define PULSE_CIRULAR_BUF_SIZE (6 * 1024 * 1024) 
#define PULSE_ATTR_TLENGTH_SIZE_IN_MS (20)
#define PULSE_ATTR_PRE_BUFF_SIZE_IN_MS (0)
#define PULSE_ATTR_DEFAULT_VAL (-1)

typedef struct _pulseServerObj
{
    pa_threaded_mainloop *mainloop;
    pa_context *context;
    pa_stream *stream;
    volatile int operation_success;
}pulseServerObj;
typedef struct _pulseAudioAttn
{
    int hdiAttnVal;
    int pulseAttnVal;
}pulseAudioAttn;
static unsigned char pulse_cir_buf [PULSE_CIRULAR_BUF_SIZE] = {0};
volatile uint32_t f_cir_buf_write_ptr = 0;
volatile uint32_t f_cir_buf_read_ptr = 0;
static pulseServerObj paObj;
static SHIM_DEVICE_STATE       f_pulse_audio_state = SHIM_DEVICE_CLOSED;      /*state of audio capture*/
AudioCapturePCMStreamFormat *f_stream_audio_format = NULL;
static pulseAudioAttn hdi_to_pa_attn[MAX_ATTENUATION_LEVEL] =
                                    {
                                        {0,0},
                                        {4,43911},//.3 /*.3 is approximate value returned by pa_sw_volume_to_linear*/
                                        {7,48297},//.4
                                        {11,52020},//.5
                                        {14,55284},//.6
                                        {18,56814},//.65
                                        {22,58191},//.7
                                        {25,59772},//.75
                                        {29,60843},//.8
                                        {32,62118},//.85
                                        {36,63291},//.9
                                        {40,64566},//.95
                                        {43,65586},//1.0
                                        {47,66198},//1.03125
                                        {50,66912},//1.0625
                                        {54,67524},//1.09375
                                        {58,68187},//1.125
                                        {61,68799},//1.15625
                                        {65,69411},//1.1875
                                        {68,70023},//1.21875
                                        {72,70635},//1.25
                                        {76,71553},//1.3
                                        {79,72573},//1.35
                                        {83,73338},//1.4
                                        {86,74307},//1.45
                                        {90,75021}//1.5
                                    };

static void pulseContextStateCb(pa_context *c, void *userdata) ;
static void pulseStreamStateCb(pa_stream *s, void * userdata) ;
static void pulseWriteRequestCb(pa_stream* s, size_t len, void* p_this);
static void pulseContextResult(pa_context *ctx, int success, void *userdata);
static void pulseBufferFlushCb(pa_stream *s, int success, void *userdata);
static void pulseDestroyPulseObj(void);
static void pulse_underflow(pa_stream *stream, void *userdata);
static void pulseFulfillWriteRequest(size_t requested_bytes);

static void pulse_underflow(pa_stream *stream, void *userdata)
{
    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"Underflow Repored from PulseAudio Server");
}

static void pulseFulfillWriteRequest(size_t requested_bytes) 
{
    int bytes_remaining = requested_bytes;
    uint32_t read_idx = 0;
    uint32_t write_idx = 0;
    void* pa_buffer = NULL;
    size_t pa_buffer_size = requested_bytes;

    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"read_idx = %d, write_idx = %d, requested_bytes from PA=  %d",
                                f_cir_buf_read_ptr,f_cir_buf_write_ptr,requested_bytes);
    while (bytes_remaining > 0) 
    {
        read_idx = f_cir_buf_read_ptr;
        write_idx = f_cir_buf_write_ptr;
        pa_buffer = NULL;
        pa_buffer_size = bytes_remaining;

        if (read_idx == write_idx)
        {
            /* No data in the circular Buffer , Fill 4K data*/
            pa_buffer_size = (pa_buffer_size > (4 * 1024))?(4 * 1024) : pa_buffer_size;
        }

        if(pa_stream_begin_write(paObj.stream, &pa_buffer, &pa_buffer_size) < 0)
        {
            pa_stream_cancel_write(paObj.stream);
            continue;
        }

        if (read_idx == write_idx) 
        {
            /* Empty buffer, so play out silence data */
            memset(pa_buffer, 0, pa_buffer_size); /* Fill 4K silence data */
            pa_stream_write(paObj.stream, pa_buffer, pa_buffer_size, NULL, 0LL, PA_SEEK_RELATIVE);
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"read_idx {%d} and write_idx {%d} are same fill {%d} size NULL data",read_idx,write_idx,pa_buffer_size);
            bytes_remaining -= pa_buffer_size;
            continue;
        }
        /*Get the data from circular buffer*/
        SHIMPulseAudioBufferRead((uint8_t*)pa_buffer,(uint32_t*)&pa_buffer_size);
        if (pa_stream_write(paObj.stream, pa_buffer, pa_buffer_size, NULL, 0LL, PA_SEEK_RELATIVE) < 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"pa_stream_write error!!!!");
            pa_stream_cancel_write(paObj.stream);
            return;
        }
        else
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"pa_stream_write success with buffer size=%d",pa_buffer_size);
        }
        bytes_remaining -= pa_buffer_size;
    }
}

static void pulseWriteRequestCb(pa_stream* s, size_t len, void* p_this)
{
  // Fulfill write request; must always result in a pa_stream_write() call.
  pulseFulfillWriteRequest(len);
}

static void pulseContextStateCb(pa_context *c, void *userdata) 
{
    pulseServerObj *psrv = userdata;

    switch (pa_context_get_state(c)) {
        case PA_CONTEXT_READY:
        case PA_CONTEXT_TERMINATED:
        case PA_CONTEXT_FAILED:
            pa_threaded_mainloop_signal(psrv->mainloop, 0);
            break;

        case PA_CONTEXT_UNCONNECTED:
        case PA_CONTEXT_CONNECTING:
        case PA_CONTEXT_AUTHORIZING:
        case PA_CONTEXT_SETTING_NAME:
            break;
    }
}
static void pulseStreamStateCb(pa_stream *s, void * userdata) 
{
    pulseServerObj *psrv = userdata;

    switch (pa_stream_get_state(s)) {

        case PA_STREAM_READY:
        case PA_STREAM_FAILED:
        case PA_STREAM_TERMINATED:
            pa_threaded_mainloop_signal(psrv->mainloop, 0);
            break;

        case PA_STREAM_UNCONNECTED:
        case PA_STREAM_CREATING:
            break;
    }
}
static void pulseContextResult(pa_context *ctx, int success, void *userdata)
{
    pulseServerObj *psrv = userdata;

    if (psrv->context!= ctx)
        return;

    psrv->operation_success = success ? 0 : -1;

    pa_threaded_mainloop_signal(psrv->mainloop, 0);
}
static void pulseBufferFlushCb(pa_stream *s, int success, void *userdata)
{
    pulseServerObj *psrv = userdata;

    psrv->operation_success = success;
    pa_threaded_mainloop_signal(psrv->mainloop, 0);
}

static void pulseDestroyPulseObj(void)
{

    if (paObj.mainloop)
    {
        pa_threaded_mainloop_stop(paObj.mainloop);
    }

    if (paObj.stream)
    {
        pa_stream_unref(paObj.stream);
    }

    if (paObj.context) 
    {
        pa_context_disconnect(paObj.context);
        pa_context_unref(paObj.context);
    }

    if (paObj.mainloop)
    {
        pa_threaded_mainloop_free(paObj.mainloop);
    }
}

/******************************************************************************
 * Function:      SHIMPulseConvertMStoBytes()
 * Inputs:         time_ms
 * Ouputs:        bytes
 * Returns:       None
 * Description:  This API is to get byte size of PCM data for the provided 
 *                  time in ms .
 ******************************************************************************/

void SHIMPulseConvertMStoBytes(uint32_t time_ms, uint32_t*bytes)
{
    pa_sample_spec pulse_audio_format;
    *bytes = 0;
    if(f_stream_audio_format != NULL)
    {
        switch(f_stream_audio_format->pcmSampleRate)
        {
            case PCM_SAMPLE_RATE_48:
                pulse_audio_format.rate = SHIM_PULSE_SAMPLE_FORMAT_48K;
                break;
            case PCM_SAMPLE_RATE_44_1:
                pulse_audio_format.rate = SHIM_PULSE_SAMPLE_FORMAT_44_1K;
                break;
            default:
                pulse_audio_format.rate = SHIM_PULSE_SAMPLE_FORMAT_48K;
        }
        switch(f_stream_audio_format->pcmSampleSize)
        {
            case PCM_SAMPLE_SIZE_16_16:
                if(f_stream_audio_format->pcmSampleFormat == PCM_FORMAT_LE)
                {
                    pulse_audio_format.format = PA_SAMPLE_S16LE;
                }
                else
                {
                    pulse_audio_format.format = PA_SAMPLE_S16BE;
                }
            default:
                if(f_stream_audio_format->pcmSampleFormat == PCM_FORMAT_LE)
                {
                    pulse_audio_format.format = PA_SAMPLE_S32LE;
                }
                else
                {
                    pulse_audio_format.format = PA_SAMPLE_S32BE;
                }
        }
        pulse_audio_format.channels = f_stream_audio_format->channelMap.numChannelsInMap;
        *bytes = (uint32_t) pa_usec_to_bytes(time_ms * PA_USEC_PER_MSEC, &pulse_audio_format);
    }
    return;
}
/******************************************************************************
 * Function:      SHIMInitializePulseAudio()
 * Inputs:         stream_audio_format
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to open container in pulse audio server .
 ******************************************************************************/

HDI_STATUS SHIMInitializePulseAudio(AudioCapturePCMStreamFormat *stream_audio_format)
{
    int error;
    HDI_STATUS retval = OK;
    pa_sample_spec pulse_audio_format;
    pa_context_state_t ctx_state;
    pa_stream_state_t strm_state;
    pa_buffer_attr attr;
    do
    {
        if(f_pulse_audio_state != SHIM_DEVICE_CLOSED)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Pulse Audio device is not in closed state: current state is %d",f_pulse_audio_state);
            retval = NOT_OK;
            break;
        }
        switch(stream_audio_format->pcmSampleRate)
        {
            case PCM_SAMPLE_RATE_48:
                pulse_audio_format.rate = SHIM_PULSE_SAMPLE_FORMAT_48K;
                break;
            case PCM_SAMPLE_RATE_44_1:
                pulse_audio_format.rate = SHIM_PULSE_SAMPLE_FORMAT_44_1K;
                break;
            default:
                pulse_audio_format.rate = SHIM_PULSE_SAMPLE_FORMAT_48K;
        }
        switch(stream_audio_format->pcmSampleSize)
        {
            case PCM_SAMPLE_SIZE_16_16:
                if(stream_audio_format->pcmSampleFormat == PCM_FORMAT_LE)
                {
                    pulse_audio_format.format = PA_SAMPLE_S16LE;
                }
                else
                {
                    pulse_audio_format.format = PA_SAMPLE_S16BE;
                }
            default:
                if(stream_audio_format->pcmSampleFormat == PCM_FORMAT_LE)
                {
                    pulse_audio_format.format = PA_SAMPLE_S32LE;
                }
                else
                {
                    pulse_audio_format.format = PA_SAMPLE_S32BE;
                }
        }
        pulse_audio_format.channels = stream_audio_format->channelMap.numChannelsInMap;
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"rate=%d, format =0x%x,channels=%d",pulse_audio_format.rate,pulse_audio_format.format,pulse_audio_format.channels);
        paObj.context = NULL;
        paObj.mainloop = NULL;
        paObj.stream = NULL;
        if (!(paObj.mainloop = pa_threaded_mainloop_new()))
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMInitializeAsyncPulseAudio::pa_threaded_mainloop_new failed");
            retval = NOT_OK;
            break;
        }
        if (!(paObj.context = pa_context_new(pa_threaded_mainloop_get_api(paObj.mainloop), SHIM_PULSE_SERVER)))
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMInitializeAsyncPulseAudio::pa_context_new failed");
            pulseDestroyPulseObj();
            retval = NOT_OK;
            break;
        }
        pa_context_set_state_callback(paObj.context, pulseContextStateCb, &paObj);

        if (pa_context_connect(paObj.context, NULL, 0, NULL) < 0) 
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMInitializeAsyncPulseAudio::pa_context_connect failed");
            pulseDestroyPulseObj();
            retval = NOT_OK;
            break;
        }
        pa_threaded_mainloop_lock(paObj.mainloop);
        if (pa_threaded_mainloop_start(paObj.mainloop) < 0)
        {
            pa_threaded_mainloop_unlock(paObj.mainloop);
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMInitializeAsyncPulseAudio::pa_context_connect failed");
            pulseDestroyPulseObj();
            retval = NOT_OK;
            break;
        }

        for (;;)
        {
            ctx_state = pa_context_get_state(paObj.context);
            if (ctx_state == PA_CONTEXT_READY)
            {
                /*context is ready */
                break;
            }
            else if( ctx_state == PA_CONTEXT_CONNECTING || ctx_state == PA_CONTEXT_AUTHORIZING
                    || ctx_state == PA_CONTEXT_SETTING_NAME)
            {
                        /* Wait until the context is ready */
                pa_threaded_mainloop_wait(paObj.mainloop);
            }
            else
            {
                /*context is in wrong state*/
                break;
            }
            
        }
        if(ctx_state != PA_CONTEXT_READY)
        {
            pa_threaded_mainloop_unlock(paObj.mainloop);
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMInitializeAsyncPulseAudio::pa_context is in bad state state=%d",ctx_state);
            pulseDestroyPulseObj();
            retval = NOT_OK;
            break;
        }
        if (!(paObj.stream = pa_stream_new(paObj.context, "playback", &pulse_audio_format, NULL))) 
        {
            pa_threaded_mainloop_unlock(paObj.mainloop);
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMInitializeAsyncPulseAudio::pa_stream_new failed");
            pulseDestroyPulseObj();
            retval = NOT_OK;
            break;
        }
        pa_stream_set_state_callback(paObj.stream, pulseStreamStateCb, &paObj);
        pa_stream_set_write_callback(paObj.stream, pulseWriteRequestCb, &paObj);
        pa_stream_set_underflow_callback(paObj.stream, pulse_underflow, &paObj);

        attr.maxlength = PULSE_ATTR_DEFAULT_VAL;
        attr.tlength = (uint32_t) pa_usec_to_bytes(PULSE_ATTR_TLENGTH_SIZE_IN_MS * PA_USEC_PER_MSEC, &pulse_audio_format);
        attr.prebuf = PULSE_ATTR_PRE_BUFF_SIZE_IN_MS;
        attr.minreq = PULSE_ATTR_DEFAULT_VAL;
        attr.fragsize = PULSE_ATTR_DEFAULT_VAL;
        error = pa_stream_connect_playback(paObj.stream, NULL, &attr,
                                       PA_STREAM_INTERPOLATE_TIMING
                                       |PA_STREAM_ADJUST_LATENCY
                                       |PA_STREAM_AUTO_TIMING_UPDATE, NULL, NULL);
        if (error < 0) {
            pa_threaded_mainloop_unlock(paObj.mainloop);
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMInitializeAsyncPulseAudio::pa_stream_connect_playback failed");
            pulseDestroyPulseObj();
            retval = NOT_OK;
            break;
        }
        for (;;) 
        {
            strm_state = pa_stream_get_state(paObj.stream);
            if (strm_state == PA_STREAM_READY)
            {
                break;
            }
            else if( strm_state == PA_STREAM_CREATING)
            {
                /* Wait until the stream is ready */
                pa_threaded_mainloop_wait(paObj.mainloop);
            }
            else
            {
                break;
            }
        }
        if(strm_state != PA_STREAM_READY)
        {
            pa_threaded_mainloop_unlock(paObj.mainloop);
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMInitializeAsyncPulseAudio::pa_stream_connect is in bad state, state=%d",strm_state);
            pulseDestroyPulseObj();
            retval = NOT_OK;
            break;
        }
        pa_threaded_mainloop_unlock(paObj.mainloop);
        f_cir_buf_read_ptr = 0;
        f_cir_buf_write_ptr = 0;
        f_pulse_audio_state = SHIM_DEVICE_CONFIGURED;
    }while(0);
    return retval;
}

/******************************************************************************
 * Function:      SHIMTerminatePulseAudio()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to close the pulse audio server connection.
 ******************************************************************************/

HDI_STATUS SHIMTerminatePulseAudio()
{
    HDI_STATUS retval = OK;
    do
    {
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Terminating pulseaudio { State = %d }",f_pulse_audio_state);

        if(f_pulse_audio_state != SHIM_DEVICE_CONFIGURED && f_pulse_audio_state != SHIM_DEVICE_RUNNING)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Pulse Audio device is not in configured/running state: current state is %d",f_pulse_audio_state);
            retval = NOT_OK;
            break;
        }
        /*Close all the connection to the server*/
        pulseDestroyPulseObj();
        paObj.mainloop = NULL;
        paObj.context = NULL;
        paObj.stream = NULL;
        f_pulse_audio_state = SHIM_DEVICE_CLOSED;
        f_stream_audio_format = NULL;
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMTerminatePulseAudio Success");
     }while(0);
    return retval;
}

/******************************************************************************
 * Function:      SHIMPulseAudioStreamFormatChange()
 * Inputs:         stream_audio_format
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to close and reconnect the pulse audio server 
 *				on changing of stream format .
 ******************************************************************************/
HDI_STATUS SHIMPulseAudioStreamFormatChange(AudioCapturePCMStreamFormat *stream_audio_format)
{
    HDI_STATUS retval = OK;

    do{
        if(f_pulse_audio_state != SHIM_DEVICE_CONFIGURED && f_pulse_audio_state != SHIM_DEVICE_RUNNING)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Pulse Audio device is not in configured/running state: current state is %d",f_pulse_audio_state);
            retval = NOT_OK;
            break;
        }
        if(OK != SHIMTerminatePulseAudio())
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMTerminatePulseAudio() failed:");
            retval = NOT_OK;
            break;
        }
        /* store new stream-format for the re-connection*/
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"SHIMPulseAudioStreamFormatChange success after stream format change");
    }while(0);
    f_stream_audio_format = stream_audio_format;
    return retval;
}

/******************************************************************************
 * Function:      SHIMPulseFlushAudioBuffer()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to flush the PA buffer .
 ******************************************************************************/
HDI_STATUS SHIMPulseFlushAudioBuffer()
{
    HDI_STATUS retval = OK;
    pa_operation *op;

    do
    {
        if(f_pulse_audio_state != SHIM_DEVICE_CONFIGURED && f_pulse_audio_state != SHIM_DEVICE_RUNNING)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Pulse Audio device is not in configured/running state: current state is %d",f_pulse_audio_state);
            retval = NOT_OK;
            break;
        }
        pa_threaded_mainloop_lock(paObj.mainloop);
        paObj.operation_success = 0;
        op = pa_stream_flush(paObj.stream, pulseBufferFlushCb, &paObj);
        while(pa_operation_get_state(op) == PA_OPERATION_RUNNING)
        {
            pa_threaded_mainloop_wait(paObj.mainloop);
        }
        if(!paObj.operation_success)
        {
            pa_operation_cancel(op);
            retval = NOT_OK;
        }
        pa_operation_unref(op);
        pa_threaded_mainloop_unlock(paObj.mainloop);
    }while(0);
    return retval;
}
/******************************************************************************
 * Function:      SHIMPulseMuteUnMute()
 * Inputs:         mute_status
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to mute and un-mute Audio for the PA server .
 ******************************************************************************/
HDI_STATUS SHIMPulseMuteUnMute(int mute_status)
{
    HDI_STATUS retval = OK;
    pa_operation *op;

    do
    {
        if(f_pulse_audio_state != SHIM_DEVICE_CONFIGURED && f_pulse_audio_state != SHIM_DEVICE_RUNNING)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Pulse Audio device is not in configured/running state: current state is %d",f_pulse_audio_state);
            retval = NOT_OK;
            break;
        }
        pa_threaded_mainloop_lock(paObj.mainloop);
        op = pa_context_set_sink_input_mute(paObj.context, pa_stream_get_index(paObj.stream),
                                            mute_status, pulseContextResult, &paObj);
        paObj.operation_success = 2;
        if(!op)
        {
            pa_threaded_mainloop_unlock(paObj.mainloop);
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"pa_context_set_sink_input_mute failed");
            retval = NOT_OK;
            break;
        }
        while(paObj.operation_success == 2)
        {
            pa_threaded_mainloop_wait(paObj.mainloop);
        }
        pa_operation_unref(op);
        pa_threaded_mainloop_unlock(paObj.mainloop);
        if(paObj.operation_success != 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"pa_context_set_sink_input_mute failed");
            retval = NOT_OK;
            break;
        }
    }while(0);
    return retval;
}
/******************************************************************************
 * Function:      SHIMPulseSetVolume()
 * Inputs:         vol_level
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to set the volume level for the PA server .
 ******************************************************************************/
HDI_STATUS SHIMPulseSetVolume(int vol_level)
{
    HDI_STATUS retval = OK;
    
    pa_operation *op;
    pa_cvolume cvol;
    pa_volume_t vol;
    int loop;
    do
    {
        if(f_pulse_audio_state != SHIM_DEVICE_CONFIGURED && f_pulse_audio_state != SHIM_DEVICE_RUNNING)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Pulse Audio device is not in configured/running state: current state is %d",f_pulse_audio_state);
            retval = NOT_OK;
            break;
        }
        for(loop=0;loop < MAX_ATTENUATION_LEVEL; loop++)
        {
            if(hdi_to_pa_attn[loop].hdiAttnVal == vol_level)
            {
                break;
            }
        }
        const pa_sample_spec *ss = pa_stream_get_sample_spec(paObj.stream);
        double l = pa_sw_volume_to_linear(hdi_to_pa_attn[loop].pulseAttnVal);
        vol = pa_sw_volume_multiply(lrint(l * PA_VOLUME_NORM),PA_VOLUME_NORM);
        pa_cvolume_set(&cvol, ss->channels, PA_VOLUME_NORM);
        pa_sw_cvolume_multiply_scalar(&cvol, &cvol, vol);
        pa_threaded_mainloop_lock(paObj.mainloop);
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"SHIMPulseAsyncSetVolume::Hdmi_vol=%d,pulse_vol=%d,pulse_sw_vol=%lf,pa_sw_volume_multiply=%d",hdi_to_pa_attn[loop].hdiAttnVal,hdi_to_pa_attn[loop].pulseAttnVal,l,vol);
        op = pa_context_set_sink_input_volume(paObj.context, pa_stream_get_index(paObj.stream),
                                              &cvol, pulseContextResult, &paObj);
        paObj.operation_success = 2;
        if(!op)
        {
            pa_threaded_mainloop_unlock(paObj.mainloop);
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"pa_context_set_sink_input_volume failed");
            retval = NOT_OK;
            break;
        }
        while(paObj.operation_success == 2)
        {
            pa_threaded_mainloop_wait(paObj.mainloop);
        }
        pa_operation_unref(op);
        pa_threaded_mainloop_unlock(paObj.mainloop);
        if(paObj.operation_success != 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"pa_context_set_sink_input_volume failed");
            retval = NOT_OK;
            break;
        }
    }while(0);
    return retval;
}

/******************************************************************************
 * Function:      SHIMGetPulseAudioState()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       int
 *                    pulseAudio device state
 * Description:  This API return pulse audio device internal state .
 ******************************************************************************/
int SHIMGetPulseAudioState()
{
    return f_pulse_audio_state;
}

/******************************************************************************
 * Function:      SHIMPulseAudioBufferWrite()
 * Inputs:         buffer,buffer_size
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to write PCM Audio data to Circular buffer.
 ******************************************************************************/
HDI_STATUS SHIMPulseAudioBufferWrite(uint8_t* buffer, uint32_t buffer_size)
{
    HDI_STATUS retval = OK;
    uint32_t mem_available = 0;
    uint32_t mem_aux_available = 0;
    uint32_t writeable_size = 0;
    uint32_t remaining_bytes = 0;
    uint32_t read_idx = f_cir_buf_read_ptr;
    uint32_t write_idx = f_cir_buf_write_ptr;

    do
    {
        /* Calculate the total memoryavailable from the Circular buffer */

        if(write_idx >= read_idx)
        {
            mem_available = (PULSE_CIRULAR_BUF_SIZE-1) - write_idx;
            mem_aux_available = read_idx;
        }
        else
        {
            mem_available = read_idx - write_idx;
            mem_aux_available = 0;
        }

        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"mem_available %d, mem_aux_available %d buffer_size %d",
                                mem_available, mem_aux_available, buffer_size);

        if(buffer_size > (mem_available + mem_aux_available))
        {
            /* No space to write the data Critical error */
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"No space to write the data Critical error");
            retval = NOT_OK;
            break;
        }

        writeable_size = (buffer_size <= mem_available)?buffer_size:mem_available;
        memcpy(pulse_cir_buf + write_idx, buffer, writeable_size);

        if((buffer_size > mem_available) && (mem_aux_available))
        {
            remaining_bytes = buffer_size - writeable_size;
            memcpy(pulse_cir_buf , buffer + writeable_size, remaining_bytes);
            f_cir_buf_write_ptr = remaining_bytes;
        }
        else
        {
            f_cir_buf_write_ptr += writeable_size;
        }
        if(f_pulse_audio_state == SHIM_DEVICE_CLOSED && f_stream_audio_format != NULL)
        {
            if(OK != SHIMInitializePulseAudio(f_stream_audio_format))
            {
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMInitializePulseAudio() failed:");
				retval = NOT_OK;
            }
        }
    }while(0);
    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"f_cir_buf_write_ptr %d, f_cir_buf_read_ptr %d ",
                                    f_cir_buf_write_ptr, f_cir_buf_read_ptr);
    return retval;

}

/******************************************************************************
 * Function:      SHIMPulseAudioBufferRead()
 * Inputs:         buffer,buffer_size
 * Ouputs:        None
 * Returns:       None
 * Description:  This API is used to read PCM Audio data from Circular buffer.
 ******************************************************************************/

void SHIMPulseAudioBufferRead(uint8_t* buffer, uint32_t* bytes_read)
{
    uint32_t readable_size = *bytes_read;
    uint32_t remaining_bytes = 0;
    uint32_t read_idx = f_cir_buf_read_ptr;
    uint32_t write_idx = f_cir_buf_write_ptr;

    do
    {

        if(write_idx == read_idx)
        {
            /* No data in the Circular buffer */
            *bytes_read  = 0;
            break;
        }

        if(write_idx > read_idx)
        {
            readable_size = ((write_idx - read_idx) <= *bytes_read)?(write_idx - read_idx):*bytes_read;
            memcpy(buffer, pulse_cir_buf + read_idx, readable_size);
            *bytes_read = readable_size;
            f_cir_buf_read_ptr += readable_size;
        }
        else
        {
            /* read till end of buffer */
            readable_size = (((PULSE_CIRULAR_BUF_SIZE-1) - read_idx) <= *bytes_read)?((PULSE_CIRULAR_BUF_SIZE-1) - read_idx):*bytes_read;
            memcpy(buffer, pulse_cir_buf + read_idx, readable_size);

            if(*bytes_read == readable_size)
            {
                f_cir_buf_read_ptr += readable_size;
                break;
            }

            remaining_bytes = (*bytes_read - readable_size)  < write_idx ? (*bytes_read - readable_size) : write_idx;
            memcpy(buffer + readable_size, pulse_cir_buf, remaining_bytes);

            *bytes_read = readable_size + remaining_bytes;
            f_cir_buf_read_ptr = remaining_bytes;
        }
        f_pulse_audio_state = SHIM_DEVICE_RUNNING;
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"f_cir_buf_write_ptr %d, f_cir_buf_read_ptr %d ",
                                            f_cir_buf_write_ptr, f_cir_buf_read_ptr);
    }while(0);
}
