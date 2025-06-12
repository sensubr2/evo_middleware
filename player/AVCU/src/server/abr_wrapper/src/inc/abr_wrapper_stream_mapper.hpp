#ifndef ABR_WRAPPER_STREAM_MAPPER_H__
#define ABR_WRAPPER_STREAM_MAPPER_H__ 1
#include "avcu_api.h"
#include "abr_wrapper_common_types.hpp"
#include "avcu_common_porting_stl.h"
#include "avcu_mem.h"

using namespace avcu;

namespace AbrWrapper {
    class StreamMapper : public AVCUAllocation {
        public:
            virtual ~StreamMapper() {}
            virtual SYSTEM_STATUS find_subchannel_resolution(uint32_t bitrate,
                                                             uint32_t *p_vertical_res,
                                                             uint32_t *p_horizontal_res) const = 0;
            // Get the codec type for the supplied stream id
            virtual SYSTEM_STATUS find_stream_type(uint32_t  stream_id,
                                                   uint32_t *p_stream_type) const = 0;
            // Get the atream type (audio / video etc.) for the supplied stream id
            virtual SYSTEM_STATUS find_stream_type(uint32_t  stream_id,
                                                   ABR_STREAM_TYPE *p_stream_type) const = 0;
            // Set the URI of the asset on the ABR library and get ready to begin
            // delivery
            virtual void begin_streaming(void) = 0;
            virtual void abr_asset_info_received(void) = 0;
            virtual bool is_streaming(void) = 0;


            // To trigger new period stream refresh.
            virtual SYSTEM_STATUS trigger_stream_refresh_new_period(void) = 0;

            // Get list of subchannels
            virtual porting::vector<Subchannel> get_subchannels(void) const = 0;

            virtual void new_period_received(void) = 0;
            // Get stream change status
            virtual bool get_stream_change_status(void) = 0;

            //Populate the stream infor from the PMT for HLs TS to the stream info structure
            virtual void populate_stream_info_from_pmt(AVCU_PMT_DATA pmt_stream_info) = 0;

            // Store new period ID when period change happens
            virtual void store_period_id(uint8_t *period_id, uint32_t period_id_len) = 0;
    };

};
#endif
