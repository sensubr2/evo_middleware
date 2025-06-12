#ifndef ABR_WRAPPER_CIRCULAR_BUFFER_H_
#define ABR_WRAPPER_CIRCULAR_BUFFER_H_ 1

#include "abr_wrapper_utils.hpp"
#include "avcu_common_porting_stl.h"
#include "avcu_mem.h"

using namespace avcu;

namespace AbrWrapper {

    class AvailabilityNotifier {
        public:
            virtual void circular_buffer_space_notification() = 0;
    };


    class CircularBuffer : public AVCUAllocation {
        public:
            struct Allocation {
                unsigned char* m_data;
                size_t m_data_size;
            };

            // circular buffer will be created in p_buffer that is passed in.
            CircularBuffer(unsigned char *p_buffer, size_t buffer_size);
            // circular buffer of size buffer_size will be allocated.
            CircularBuffer(size_t buffer_size);
            ~CircularBuffer();

            size_t size() const           { return m_size; }
            bool is_empty() const         { return m_occupancy == 0; }
            bool is_full() const          { return m_occupancy == m_size; }
            size_t total_capacity() const { return m_size; }
            size_t used_capacity() const  { return m_occupancy; }
            size_t available_capacity();

            bool contains(const unsigned char *const addr) { return ((addr >= m_buffer) && (addr < m_buffer + m_size)); }

            bool store_content(const unsigned char *const  data,
                               size_t                      data_size,
                               Allocation                 *allocations,
                               bool                       start_of_content=false);

            void set_object_quantum_size(size_t object_quantum_size);

            bool release_content(const unsigned char * data, size_t range);
            bool del_reference(const unsigned char * data, size_t range);
            bool add_reference(const unsigned char * data, size_t range);

            // returns true is the desired capacity is available, otherwise
            // returns false and will signal the supplied condition when the
            // desired capacity is available.
            bool signal_availability(size_t desired_capacity,
                                               Utils::Condition * condition, Utils::Lock * mutex,
                                               bool start_of_content=false);

            // Register a one-shot callback of an AvailabilityNotifier instance
            // when there is some space available in the circular buffer.
            void set_availability_notifier(AvailabilityNotifier * notifier);

        private:
            void notify_capacity();
            void release_allocations();
            void align_write_point_to_quantum();
            size_t calculate_padding_required_to_align_write_point();


            struct CountedAllocation : Allocation {
                int reference_count;
                CountedAllocation(Allocation &allocation) :
                    reference_count(1)
                {
                    m_data = allocation.m_data;
                    m_data_size = allocation.m_data_size;
                }
                bool contains(const unsigned char * addr) {
                    return ((addr >= m_data) && (addr < m_data + m_data_size));
                }
                bool is_contained_by(const unsigned char * addr, size_t range)
                {
                    return (m_data >= addr && m_data < addr + range);
                }
                inline bool operator==(const CountedAllocation& other) {
                    return (m_data == other.m_data);
                }
            };

            unsigned char *m_buffer;
            size_t m_size;
            bool m_local_buffer;
            unsigned char *m_write_point;
            size_t m_occupancy;
            porting::vector<CountedAllocation> m_allocations;
            size_t m_object_quantum_size;

            // Used to managed overflow condition
            size_t                          m_required_capacity;
            Utils::Condition               *m_availability_condition;
            Utils::Lock                    *m_availability_mutex;
            Utils::Lock                     m_capacity_mutex;
            AvailabilityNotifier           *m_availability_notifier;
    };
};

#endif
