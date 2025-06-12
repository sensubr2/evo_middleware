/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef TSPACKET_SC_H
#define TSPACKET_SC_H

#include "AbrCommon.h"
#include "Endianness.h"
#include "MpegNumbers.h"
#include "PCR.h"
#include "PesHeaderTypes.h"
#include "PortableObjects.h"
#include "TsPacketHeaderTypes.h"
#include "TSPacket.h"
#include "BitScatterCursor.h"

namespace iso13818_1 {

    /**
    * Class for manipulating transport packets
    */
    class TSPacketSC : private abr::NotAllocatable {
    public:
        //MPEG defines
        enum AF { AF_Undefined, AF_PayloadOnly, AF_AdaptationOnly, AF_Both };
        enum TSC { TSC_Clear, TSC_Reserved, TSC_EvenPolarity, TSC_OddPolarity };

        explicit TSPacketSC(const abr::ScatterCursor& cursor);
        ~TSPacketSC();

        /**
         * Is the sync byte valid?
         */
        bool checkSyncByte() const;
        /**
         * Is the transport error indicator set or not?
         */
        bool isTEISet() const;
        /**
         * Is the payload unit start indicator set or not?
         */
        bool isPUSISet() const;
        /**
         * Is the priority bit set or not?
         */
        bool isPrioritySet() const;
        /**
         * Get the packet's identifier.
         */
        unsigned short getPID() const;
        /**
         * Get the packet's scrambling control bits.
         */
        TSC getTransportScramblingControl() const;
        /**
         * Get the value of the packet's adaptation field control.
         */
        AF getAdaptationFieldControl() const;
        unsigned char getContinuityCounter() const;
        const PCR& getPcr(bool* isDiscontinuous = NULL) const;
        
        abr::ScatterCursor getPacketPayload() const;
        /**
        * Access the payload as though it is the start of a section.
        * This function will allow for the pointer field for you.
        * NB. The ScatterCursor length is not the size of the section but rather the number of bytes in the payload.
        * The caller is responsible for acquiring the number of bytes in the section itself.
        */
        abr::ScatterCursor getSectionData() const;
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
    private:
        const abr::ScatterCursor m_cursor;

        struct TSHeader {
            abr::porting::uint8_t syncByte;
            bool transportErrorIndicator;
            bool payloadUnitStartIndicator;
            bool transportPriority;
            abr::porting::uint16_t pid;
            abr::porting::uint8_t transportScramblingControl;
            abr::porting::uint8_t adaptationFieldControl;
            abr::porting::uint8_t continuityCounter;

            explicit TSHeader(const abr::ScatterCursor& cursor);
            size_t SizeBits() const { return TS_HEADER_SIZE * BITS_IN_BYTE; }
        };
        TSHeader m_header;

        struct TSAdaptationField {
            abr::porting::uint8_t adaptationFieldLength;
            bool discontinuityIndicator;
            bool randomAccessIndicator;
            bool elementaryStreamPriorityIndicator;
            bool pcrFlag;
            bool opcrFlag;
            bool splicingPointFlag;
            bool transportPrivateDataFlag;
            bool adaptationFieldExtensionFlag;

            PCR pcr;

            explicit TSAdaptationField(const abr::ScatterCursor& cursor, const TSHeader& header);
            size_t SizeBits() const;
        private:
            size_t byteSize;
        };
        TSAdaptationField m_adaptationField;

        struct TSPes {
            Primitive<abr::porting::uint32_t> packetStartCodePrefix;
            Primitive<abr::porting::uint8_t> streamId;
            Primitive<abr::porting::uint16_t> pesPacketLength;
            Primitive<abr::porting::uint8_t> pesScramblingControl;
            Primitive<bool> pesPriority;
            Primitive<bool> dataAlignmentIndicator;
            Primitive<bool> copyright;
            Primitive<bool> originalOrCopy;
            Primitive<abr::porting::uint8_t> ptsDtsFlags;
            Primitive<bool> escrFlag;
            Primitive<bool> esRateFlag;
            Primitive<bool> dsmTrickModeFlag;
            Primitive<bool> additionalCopyInfoFlag;
            Primitive<bool> pesCrcFlag;
            Primitive<bool> pesExtensionFlag;
            Primitive<abr::porting::uint8_t> pesHeaderDataLength;
            
            PCR pts;
            PCR dts;

            explicit TSPes(const abr::ScatterCursor& cursor);

            bool isAudioStream() const;
            bool isVideoStream() const;
            
            abr::porting::uint8_t getStreamType() const;
            abr::porting::uint8_t getStreamNumber() const;

            unsigned int getHeaderLength() const;
        };
    };
} // namespace iso13818_1

#endif // TSPACKET_SC_H
