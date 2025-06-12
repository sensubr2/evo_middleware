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
#ifndef PMT_H
#define PMT_H

#include <string.h>
#include "Endianness.h"
#include "AbrCommon.h"
#include "TSPacket.h"

#ifndef __GNUC__
#pragma warning(disable:4200)
#pragma warning(disable:4786)
#endif

namespace legacy_iso13818_1 {

    /**
    * Class for manipulating transport packets
    */
    class PMT: public TSPacket {
    public:

        PMT(unsigned char* const data);
        ~PMT();

        /**
         * Parse the PMT
         * @param[out] streamCollection     All A/V TSs in the PMT.
         */
        void parsePmt(legacy_abr::porting::vector<DEPRECATED_ABR_STREAM_DETAIL> & streamCollection) const;

    private:
        /**
         * @brief Parse ES descriptors.
         *        Currently this is only used to extract AV information.
         *
         * @param[in] current_pos                   - position of current descriptor in PMT
         * @param[in] descriptor_length_to_read     - length of descriptor to read.
         * @param[in] p_private_stream              - true if the stream is a private stream, otherwise false.
         * @param[out] stream               - stream detail for this stream, to be updated according to the given type
         & @param[out] addStram             - set if this stream type amended 'stream' parameter.
         *
         */
        void parseEsDescriptors(unsigned char*     current_pos,
                                int                descriptor_length_to_read,
                                bool               private_stream,
                                DEPRECATED_ABR_STREAM_DETAIL* stream,
                                bool &addStream)  const;

        /**
         * @brief Extract A/V parameters for this stream from mpeg stream type.
         *
         * @param[in] mpeg_stream_type      - Stream type as defined by MPEG.
         * @param[out] p_private_stream     - true if the stream is a private stream, otherwise false.
         * @param[out] stream               - stream detail for this stream, updated according to the given type
         & @param[out] addStram             - set if this stream type amended 'stream' parameter.
         *
         */
        void findStreamType(const unsigned char  mpeg_stream_type,
                            bool*                p_private_stream,
                            DEPRECATED_ABR_STREAM_DETAIL*   stream,
                            bool &addStream) const;

    };

}

#endif
