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
#ifndef TSPACKET_H
#define TSPACKET_H

#include "AbrCommon.h"
#include "BitstreamBuffer.h"
#include "BitstreamLocalStorage.h"
#include "BitstreamParser.h"
#include "BitstreamRandomAccessor.h"
#include "BitstreamStructures.h"
#include "BitstreamTypes.h"
#include "EmptyDecodingProfile.h"
#include "Endianness.h"
#include "MpegNumbers.h"
#include "PCR.h"
#include "PesHeaderTypes.h"
#include "PortableObjects.h"
#include "TsPacketHeaderTypes.h"

#include <string.h>

#ifndef __GNUC__
#pragma warning(disable: 4200)
#pragma warning(disable:4786)
#endif

namespace legacy_iso13818_1 {

    const unsigned short TS_PACKET_SIZE = 188;
    const unsigned short TS_HEADER_SIZE = 4;
    const unsigned short TS_PAYLOAD_SIZE = 184;
    const unsigned char SYNC_BYTE = 0x47;
    const unsigned char STUFFING_BYTE = 0xFF;
    const unsigned short INVALID_PID = 0x2000; // valid pids in range 0-0x1FFF

    /**
    * Round the specified value down to a multiple of the standard packet size.
    * @param[in] val        The value to round down.
    * @return The rounded-down value.
    */
    template<typename T>
    T roundDownToPacketSize(const T& val) {
        return (T)val - (val % (T)TS_PACKET_SIZE);
    }

    const unsigned char STREAM_TYPE_VIDEO = 0xe0;
    const unsigned char STREAM_TYPE_AUDIO = 0xc0;

    const unsigned long PES_HEADER_VIDEO_MASK = 0xe0010000;
    const unsigned long PES_HEADER_AUDIO_MASK = 0xc0010000;

    const unsigned char DESCRIPTOR_TYPE_VIDEO    = 0x02;
    const unsigned char DESCRIPTOR_TYPE_AUDIO    = 0x03;
    const unsigned char DESCRIPTOR_TYPE_ISO_LANG = 0x0A;

    /**
    * Class for manipulating transport packets
    */
    class TSPacket : private legacy_abr::NotAllocatable {
    public:
        //MPEG defines
        enum AF { AF_Undefined, AF_PayloadOnly, AF_AdaptationOnly, AF_Both };
        enum TSC { TSC_Clear, TSC_Reserved, TSC_EvenPolarity, TSC_OddPolarity };

        explicit TSPacket(unsigned char* const data);
        ~TSPacket();
#ifdef PACKET_HAS_TIMESTAMP
        /**
         * Associate a timestamp with this packet (the timestamp defaults to uninitialised).
         */
        void setTimestamp(const PCR& time);
        /**
         * Get the timestamp associated with this packet.
         */
        const PCR& getTimestamp() const;
#endif
        /**
         * Is the sync byte valid?
         */
        bool checkSyncByte() const;
        /**
         * Is the transport error indicator set or not?
         */
        bool isTEISet() const;
        /**
         * Change the value of the transport error indicator.
         */
        void updateTEI(const bool isSet);
        /**
         * Is the payload unit start indicator set or not?
         */
        bool isPUSISet() const;
        /**
         * Change the value of the payload unit start indicator
         */
        void updatePUSI(const bool isSet);
        /**
         * Is the priority bit set or not?
         */
        bool isPrioritySet() const;
        /**
         * Change the value of the priority bit
         */
        void updatePriority(const bool isSet);
        /**
         * Get the packet's identifier.
         */
        unsigned short getPID(void) const;
        /**
         * Set the packet's identifier.
         */
        void setPID(const unsigned short usPID);
        /**
         * Get the packet's scrambling control bits.
         */
        TSC getTransportScramblingControl() const;
        /**
         * Set the packet's scrambling control bits.
         */
        void setTransportScramblingControl(const TSC tscBits);
        /**
         * Get the value of the packet's adaptation field control.
         */
        AF getAdaptationFieldControl() const;
        /**
         * Set the packet's adaptation field.
         */
        void setAdaptationFieldControl(AF af);
        unsigned char getContinuityCounter() const;
        void setContinuityCounter(const unsigned char ucContinuityCounter);
        PCR getPcr(bool* isDiscontinuous = NULL) const;
        void setPcr(const PCR& pcrNewPCR);
        void setPcrDiscontinuity(const bool isSet);

        unsigned char* getPacketPayload(unsigned short* pSize) const;
        /**
        * Access the payload as though it is the start of a section.
        * This function will allow for the pointer field for you.
        * NB. The out parameter is not the size of the section but rather the number of bytes in the payload. THe
        * caller is responsible for acquiring the number of bytes in the section itself.
        * @param[out] size		The number of bytes from the position indicated by the pointer field to the end of the packet.
        */
        unsigned char* getSectionData(unsigned short& size) const;
        /**
         * Access the PES header if present.
         * The size returned is dependent on the value populated in the PES header. Video ES may have a size of zero.
         * The field in the stream is relative to the size field itself whereas the value returned here is relative to the
         * end of the PES header.
         * @param[out] pSize The number of bytes in the PES (not the PES header size but the number of bytes immediately following).
         * @param[out] streamType  Populated with the retrieved stream type.
         * @param[out] pPtsTime The retrieved PTS time.
         * @param[out] pDTStime The retrieved DTS time.
         * @param[out] pesHeaderDataLength The retrieved length of the PES header data.
         * @return True if the pes header was successfully parsed and retrieved.
         */
        bool parsePesHeader(unsigned short* pSize, unsigned char* streamType = NULL, PCR* pPTStime = NULL, PCR* pDTStime = NULL, unsigned int *pesHeaderDataLength = NULL) const;
        
        /**
         * Get the underlying packet data as a pointer (use with care).
         */
        unsigned char *getData() const;
    private:
#ifdef PACKET_HAS_TIMESTAMP
        PCR                     m_timeStamp;
#endif
        mutable bitstream::BitstreamRandomAccessor<bitstream::BitstreamBuffer<unsigned char*>, legacy_iso13818_1::ts_packet::Type, bitstream::EmptyDecodingProfile> m_data;
    };

}

#endif
