#include "abr_wrapper_circular_buffer.hpp"

#include "avcu_common.h"
#include "safe_lib.h"
#include "safec_str_lib.h"

#define HLS_TS_AES_128_ENCRYPTION_ALIGNMENT 752 //(LCM of 188,16)[TS packet(188 bytes) and AES-128 block size 16Bytes]
namespace AbrWrapper {

CircularBuffer::CircularBuffer(size_t buffer_size) :
    m_buffer(new unsigned char[buffer_size]),
    m_size(buffer_size),
    m_local_buffer(true),
    m_write_point(m_buffer),
    m_occupancy(0),
    m_object_quantum_size(1), /* default no padding required */
    m_required_capacity(0u),
    m_availability_condition(NULL),
    m_availability_mutex(NULL),
    m_availability_notifier(NULL)
{
    DIAG_DECLARE_FUNCTION("CircularBuffer::CircularBuffer");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (EOK != memset_s(m_buffer, buffer_size, 0, m_size))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to set %d bytes in buffer of size %d", m_size, buffer_size));
    }
    else
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("buffer=%p size: %lu", m_buffer, m_size));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

CircularBuffer::CircularBuffer(unsigned char *p_buffer, size_t buffer_size) :
    m_buffer(p_buffer),
    m_size(buffer_size),
    m_local_buffer(false),
    m_write_point(m_buffer),
    m_occupancy(0),
    m_object_quantum_size(1), /* default no padding required */
    m_required_capacity(0u),
    m_availability_condition(NULL),
    m_availability_mutex(NULL),
    m_availability_notifier(NULL)
{
    DIAG_DECLARE_FUNCTION("CircularBuffer::CircularBuffer");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (EOK != memset_s(m_buffer, buffer_size, 0, m_size))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to set %d bytes in buffer of size %d", m_size, buffer_size));
    }
    else
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("buffer=%p size: %lu", m_buffer, m_size));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

CircularBuffer::~CircularBuffer() {
    DIAG_DECLARE_FUNCTION("CircularBuffer::~CircularBuffer");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (m_local_buffer == true)
    {
        delete[] m_buffer;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

size_t CircularBuffer::available_capacity() {
    size_t tmp_capacity;
    Utils::Lock::ScopedLock lock(m_capacity_mutex);
    tmp_capacity = total_capacity() - m_occupancy;
    return tmp_capacity;
}

void CircularBuffer::notify_capacity() {
    DIAG_DECLARE_FUNCTION("notify_capacity");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if ((m_required_capacity != 0) &&
            (m_required_capacity <= (total_capacity() - m_occupancy)))
    {
        Utils::Lock::ScopedLock lock(*m_availability_mutex);
        m_required_capacity = 0;
        m_availability_condition->signal();
    }

    if (m_availability_notifier) {
        m_availability_notifier->circular_buffer_space_notification();
        // Only do the notification once
        m_availability_notifier = NULL;
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}


bool CircularBuffer::store_content(const unsigned char *const  data,
                                               size_t                 data_size,
                                               Allocation             *allocations,
                                               bool                   start_of_content) {
    DIAG_DECLARE_FUNCTION("store_content");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (data_size > total_capacity())
        return false;

    Utils::Lock::ScopedLock lock(m_capacity_mutex);

    /* If it is start of content, align write point to required quantum if required */
    /* Note that this should be called just before storing first bytes of a content */
    /* after locking access to buffer hence it is called here */
    /* If we were to call align_write_point_to_quantum before store_content, we may */
    /* have a free which again adjusts the write point before calling store content */
    if(true == start_of_content)
    {
        align_write_point_to_quantum();
    }
    DIAG_LOG_INFO(gAvcuSegmentId, ("(before: m_buffer - %p, m_write_point - %p, m_size - %u, m_occupancy - %u)",m_buffer, m_write_point, m_size, m_occupancy));
    // ensure this is initialized in all cases
    allocations[1].m_data      = 0;
    allocations[1].m_data_size = 0;

    // We may need two operations to populate the buffer with additional data
    size_t space_to_end = (m_buffer + m_size) - m_write_point;
    size_t first_write_size = 0;
    /* Enough space not available */
    if(space_to_end < data_size)
    {
        /* Following size adjustment required for HLS TS encrypted content during circular buffer wrap around case
        *  in wraparound case allocations[0].m_data in circular buffer should be aligned to 752(LCM of 188,16)[TS packet(188 bytes) and AES-128 block size 16Bytes].
        *  Otherwise buffer will end with partial TS packet so abr cant deliver the respective segment
        *  or  decrption will fail if length is not alinged to AES-128 data block size(16).
        */
        first_write_size = space_to_end - (space_to_end % HLS_TS_AES_128_ENCRYPTION_ALIGNMENT);
    }
    /* Enough space is there for entire data */
    else
    {
        first_write_size = data_size;
    }
    DIAG_LOG_INFO(gAvcuSegmentId, ("(space_to_end - %u, first_write_size - %u)",space_to_end, first_write_size));
    // Avoid a 0 size first buffer
    if (!first_write_size) {
        m_write_point = m_buffer;
        first_write_size = data_size;
        space_to_end = m_size;
    }

    if (EOK != memcpy_s(m_write_point, space_to_end, data, first_write_size))
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Fail to copy %d bytes to 0x%x as would overflow buffer (remaining %d bytes to end)",
                    first_write_size, m_write_point, space_to_end));
    }
    else
    {
        allocations[0].m_data = m_write_point;
        allocations[0].m_data_size = first_write_size;

        m_allocations.push_back(allocations[0]);

        m_write_point += first_write_size;
        m_occupancy += first_write_size;
        data_size -= first_write_size;
        if (data_size > 0)
        {
            // Wrap around the buffer
            if (EOK != memcpy_s(m_buffer, m_size, data + first_write_size, data_size))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Fail to copy %d bytes to 0x%x as would overflow buffer (remaining %d bytes to end)",
                            data_size, m_buffer, m_size));
            }
            else
            {
                allocations[1].m_data = m_buffer;
                allocations[1].m_data_size = data_size;

                m_allocations.push_back(allocations[1]);

                m_occupancy += data_size;
                m_write_point = m_buffer + data_size;
            }
        }
    }
    DIAG_LOG_INFO(gAvcuSegmentId, ("(After: m_buffer - %p, m_write_point - %p, m_size - %u, m_occupancy - %u)",m_buffer, m_write_point, m_size, m_occupancy));

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
    return true;
}


/********************************/
/* Notes on need to do padding: */
/********************************/
/* HLS-AES encrypted asset sizes are multiple of DRM quantum size (usually 16) but they are not */
/* multiple of TS packet size (188). So when we download encrypted assets to a circular buffer */
/* whose size is multiple of TS packet size, we still might split a TS packet at wrap point */
/* So we have ensure the below two conditions when a segment gets split on wrap point */
/* - TS packet is not split at circular buffer wrap around point */
/* - number of bytes stored from the segment before wrap point is a multiple of DRM quantum size */

/* To achieve this, circular buffer is set with required object quantum size (LCM of required quantums) */
/* Whenever store_content is called for start of content, we move the write point to object_quantum_size */
/* bytes from start/end of circular buffer. This will ensure that circular buffer wrap always happens */
/* on a quantum byte boundary from start of segment */
/* Note that the address itself is not required to be aligned it is only the space from start/end of */
/* buffer which needs to be made multiple of required quantum */

/* Set the object quantum size boundary to which write point should be adjusted at start of content */
void CircularBuffer::set_object_quantum_size(size_t object_quantum_size)
{
    DIAG_DECLARE_FUNCTION("set_object_quantum_size");

    if(object_quantum_size > m_size)
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Not updating object_quantum_size as it (%u) is greater than buffer (%p, %u)",
                                        object_quantum_size, m_buffer, m_size));
    }
    else
    {
        /* Should be seen only once per session so MIL as it could be useful */
        DIAG_LOG_MIL(gAvcuSegmentId, ("changing object quantum size from %u to %u",
                                       m_object_quantum_size, object_quantum_size));
        m_object_quantum_size = object_quantum_size;

        if(m_object_quantum_size != 0)
        {
            if(m_size % m_object_quantum_size != 0)
            {
                /* circular buffer size is expected to be set as multiple of quantum size so logging a warning */
                DIAG_LOG_WARN(gAvcuSegmentId, ("circular buffer size %u not multiple of quantum size %u so resizing...",
                                                m_size, m_object_quantum_size));

                m_size = m_size - (m_size % m_object_quantum_size);
            }
        }
    }
}

/* Calculate amount of padding which would be required to adjust the write point */
/* to be multiple of object quantum size from start/end */
/* Note: This should be called from a function which has acquired m_capacity_mutex */
size_t CircularBuffer::calculate_padding_required_to_align_write_point()
{
    DIAG_DECLARE_FUNCTION("calculate_padding_required_to_align_write_point");

    size_t padding_bytes_required = 0;

    /* Check if the current write point is quantum bytes from the buffer start */
    /* If not, calculate the padding required to make write point quantum bytes */
    /* from the buffer start and add it to the last allocation */
    if(0 != ((m_write_point - m_buffer) % m_object_quantum_size))
    {
        padding_bytes_required = (m_object_quantum_size - ((m_write_point - m_buffer) % m_object_quantum_size));
    }

    return padding_bytes_required;
}

/* This function actually performs adjusting the write point to the required quantum boundary */
/* It either adds some garbage to the last allocations if the buffer contains some content */
/* or just adjusts the write point if there are no allocations (buffer empty) */
/* Note: This should be called from a function which has acquired m_capacity_mutex */
void CircularBuffer::align_write_point_to_quantum()
{
    DIAG_DECLARE_FUNCTION("align_write_point_to_quantum");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    size_t padding_bytes_required = 0;

    padding_bytes_required = calculate_padding_required_to_align_write_point();

    if(0 != padding_bytes_required)
    {
        size_t space_to_end = (m_buffer + m_size) - m_write_point;
        if(space_to_end < padding_bytes_required)
        {
            /* This should not happen as the buffer size m_size itself is a multiple of quantum size */
            DIAG_LOG_WARN(gAvcuSegmentId, ("space_to_end %u less than padding_bytes_required %u (%p, %p, %u, %u)",
                                        space_to_end, padding_bytes_required,
                                        m_buffer, m_write_point, m_size, m_occupancy));
            /* Just pad upto end of buffer */
            padding_bytes_required = space_to_end;
        }

        /* No need to add padding if there are no allocations in the buffer */
        if(false == m_allocations.empty())
        {
            /* If there is padding required, add it to the last allocation */
            /* padding will get freed when reference_count for this allocations becomes zero */
            m_allocations.back().m_data_size += padding_bytes_required;
            m_write_point += padding_bytes_required;
            m_occupancy += padding_bytes_required;
        }
        else
        {
            /* Write point is not at quantum_bytes from start of buffer */
            /* Since there are no allocations, we can freely move the write pointer to required point */
            m_write_point += padding_bytes_required;
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}


void CircularBuffer::release_allocations()
{
    size_t released_data = 0;

    DIAG_DECLARE_FUNCTION("release_allocations");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    if (m_allocations.back().reference_count <= 0)
    {
        porting::vector<CountedAllocation>::reverse_iterator rit;

        for (rit = m_allocations.rbegin(); rit != m_allocations.rend(); ++rit)
        {
            if (rit->reference_count > 0)
            {
                break;
            }
            else
            {
                released_data += rit->m_data_size;
            }
        }

        if (m_write_point - released_data < m_buffer)
        {
            m_write_point = (m_buffer + m_size) - (released_data - (m_write_point - m_buffer));
        }
        else
        {
            m_write_point -= released_data;
        }

        m_allocations.erase(rit.base(), m_allocations.end());
    }
    else if (m_allocations.front().reference_count <= 0)
    {
        porting::vector<CountedAllocation>::iterator it;
        for (it = m_allocations.begin(); it != m_allocations.end(); ++it)
        {
            if (it->reference_count > 0)
            {
                break;
            }
            else
            {
                released_data += it->m_data_size;
            }
        }

        m_allocations.erase(m_allocations.begin(), it);
    }

    m_occupancy -= released_data;

    if (m_allocations.empty())
    {
        m_write_point = m_buffer;
    }

    // Release the lock on write to allow for client to store data again
    if (released_data > 0) {

        notify_capacity();
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, released_data);
}

bool CircularBuffer::release_content(const unsigned char * data, size_t range) {
    bool released = false;

    Utils::Lock::ScopedLock lock(m_capacity_mutex);

    porting::vector<CountedAllocation>::iterator it = m_allocations.begin();
    for ( ;
            it != m_allocations.end();
            it++) {
        if (it->contains(data) || it->is_contained_by(data, range)) {
            it->reference_count--;
            released = true;
        }
    }

    if (released) {
        release_allocations();
    }

    return released;
}


bool CircularBuffer::add_reference(const unsigned char * data, size_t range) {
    bool added = false;

    Utils::Lock::ScopedLock lock(m_capacity_mutex);

    for (porting::vector<CountedAllocation>::iterator it = m_allocations.begin();
            it != m_allocations.end();
            it++) {
        if (it->contains(data) || it->is_contained_by(data, range)) {
            it->reference_count++;
            added = true;
        }
    }

    return added;
}

bool CircularBuffer::del_reference(const unsigned char *data, size_t range) {
    return release_content(data, range);
}

bool CircularBuffer::signal_availability(size_t desired_capacity,
        Utils::Condition * condition,
        Utils::Lock * mutex,
        bool start_of_content)
{
    Utils::Lock::ScopedLock lock(m_capacity_mutex);
    size_t padding_bytes_required;

    /* If we are at start of content, we also need to ensure there is enough space */
    /* to align write point to a quantum boundary from the start/end of buffer */
    /* store_content calls align_write_point_to_quantum which may some padding */
    /* Note: It is possible that some more free space is made in circular buffer between */
    /* signal_availability and store_content but that is ok as free space will not be reduced */
    if(true == start_of_content)
    {
        padding_bytes_required = calculate_padding_required_to_align_write_point();
        desired_capacity += padding_bytes_required;
    }

    bool capacity_available = (desired_capacity <= (total_capacity() - m_occupancy));

    if (!capacity_available) {
        m_required_capacity = desired_capacity;
        m_availability_condition = condition;
        m_availability_mutex = mutex;
    }

    return capacity_available;
}

void CircularBuffer::set_availability_notifier(AvailabilityNotifier * notifier)
{
    Utils::Lock::ScopedLock lock(m_capacity_mutex);

    // Register a callback that will be executed once some space has been
    // freed in the buffer.
    // If the buffer is not currently full this callback will be called
    // immediately.
    if (!is_full()) {
        notifier->circular_buffer_space_notification();
    } else {
        m_availability_notifier = notifier;
    }
}

} // namespace AbrWrapper
