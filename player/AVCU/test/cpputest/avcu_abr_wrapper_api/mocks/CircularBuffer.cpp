#include "CppUTestExt/MockSupport.h"

#include "instanceTracking.hpp"

#include "abr_wrapper_circular_buffer.hpp"

using namespace AbrWrapper;

CircularBuffer::CircularBuffer(unsigned char *p_buffer, size_t buffer_size)
{
    mock("cb").actualCall("CircularBuffer with buffer")
        .withParameter("p_buffer", p_buffer)
        .withParameter("buffer_size", buffer_size);

    for (porting::vector<MOCK_INSTANCE_TRACKER>::iterator it = g_mockInstanceTrackers->begin();
            it != g_mockInstanceTrackers->end();
            it++)
    {
        if ((unsigned char *)it->buffer == p_buffer) {
            it->pCircularBuffer = this;
            break;
        }
    }
}

CircularBuffer::CircularBuffer(size_t buffer_size)
{
    mock("cb").actualCall("CircularBuffer with size")
        .withParameter("buffer_size", buffer_size);

    for (porting::vector<MOCK_INSTANCE_TRACKER>::iterator it = g_mockInstanceTrackers->begin();
            it != g_mockInstanceTrackers->end();
            it++)
    {
        if (it->buffer_size == buffer_size) {
            it->pCircularBuffer = this;
            break;
        }
    }
}

CircularBuffer::~CircularBuffer()
{
    mock("cb").actualCall("~CircularBuffer");
}

void CircularBuffer:: set_object_quantum_size(size_t object_quantum_size)
{
    mock("cb").actualCall("set_object_quantum_size")
        .withParameter("object_quantum_size", object_quantum_size);
}

