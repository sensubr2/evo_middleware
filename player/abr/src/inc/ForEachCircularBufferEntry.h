/*
 * Copyright (c) 2011: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef __FOR_EACH_PACKET_H__
#define __FOR_EACH_PACKET_H__

#include "ABR.h"
#include "TSPacket.h"

namespace abr {

/**
 * Wrap each packet in the buffer in a TSPacket object and call the action.
 * @param circular_buffer The circular buffer to call the action upon.
 * @param action The action to call for normal processing.
 * @param wrapAction The action to call at the end of a circular buffer.
 */
template<typename F, typename W>
void forEachCircularBufferEntry(const ABR_CIRCULAR_BUFFER_ENTRY *circular_buffer, F &action, W &wrapAction) {
    int num_buffers;
    char *buffers[] = {circular_buffer->p_buff, circular_buffer->p_buff_aux};
    unsigned long buff_lengths[] = {circular_buffer->buff_length, circular_buffer->buff_aux_length};

    if ((circular_buffer->p_buff_aux != 0) && (circular_buffer->buff_aux_length != 0)) {
        num_buffers = 2;
    } else {
        num_buffers = 1;
    }

    for (int buf_index = 0; buf_index<num_buffers; ++buf_index) {
        //now process each entry in turn
        for (unsigned long count = 0; count < buff_lengths[buf_index]; count += iso13818_1::TS_PACKET_SIZE) {
            iso13818_1::TSPacket pkt(reinterpret_cast<unsigned char *>(buffers[buf_index] + count));

            action(pkt);
        }
        //finally announce the end of the buffer
        wrapAction(reinterpret_cast<unsigned char *>(buffers[buf_index] + buff_lengths[buf_index]));
    }
}

/**
 * Used where caller is not interested in wrap point of buffer.
 */
template<typename T>
void noWrapAction(T) {
}
/**
 * Wrap each packet in the buffer in a TSPacket object and call the action.
 */
template<typename F>
void forEachCircularBufferEntry(const ABR_CIRCULAR_BUFFER_ENTRY *circular_buffer, F &action) {
    forEachCircularBufferEntry(circular_buffer, action, noWrapAction<unsigned char *>);
}

} //namespace abr

#endif
