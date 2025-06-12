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
#ifndef SEEKRESOLVER_H
#define SEEKRESOLVER_H

#include "ABR_legacy.h"
#include "UtcTimeInstant.h"
#include "PositionResolutionData.h"

namespace legacy_abr {

/**
 * Stores all the details requires to resolve seek requests to a chunk.
 * Provides seek resolution for seek requests based on estimated chunk boundaries.
 */
class SeekRequest : public PositionResolutionData {
public:

    /**
     *  Hierarchy of types of SeekPosition to be used
     *  for the TileLineMs seek or UTC time based seek
     */
    struct SeekPosition;
    struct TimeLineMsSeekPosition;
    struct UtcInstantSeekPosition;

    /**
     * @brief The SeekPositionVisitor struct
     * Interface for defining specific operation based on the type
     * of the SeekPosition
     */
    struct SeekPositionVisitor{
        virtual void visit(TimeLineMsSeekPosition& position) = 0;
        virtual void visit(UtcInstantSeekPosition& position) = 0;
    };

    /**
     * @brief The SeekPosition struct
     * Base type for SeekPosition, allow the use of vistiors to impolement operations.
     */

    struct SeekPosition{
        virtual SeekPosition* clone()=0;
        virtual void accept(SeekPositionVisitor& v) = 0;
    };
    /**
     * @brief The TimeLineMsSeekPosition struct
     * Represent a positon relative to te the time line in milliseconds
     */

    struct TimeLineMsSeekPosition:SeekPosition{
        TimeLineMsSeekPosition(int pos = 0):m_seekPosition(pos){}
        TimeLineMsSeekPosition(const TimeLineMsSeekPosition& other){
            m_seekPosition= other.m_seekPosition;
        }
        virtual void accept(SeekPositionVisitor& v){
            v.visit(*this);
        }
        SeekPosition* clone(){
            return new TimeLineMsSeekPosition(*this);
        }

        int m_seekPosition;
    };
    /**
     * @brief The UtcInstantSeekPosition struct
     * Represent an
     * UTC time expresed as milisseconds since epoch
     */

    struct UtcInstantSeekPosition:SeekPosition{
        UtcInstantSeekPosition(UtcTimeInstant pos,UtcTimeInstant startBound=UtcTimeInstant(),UtcTimeInstant endBound=UtcTimeInstant()):
            m_seekPosition(pos),m_startBound(startBound),m_endBound(endBound){}
        UtcInstantSeekPosition(const UtcInstantSeekPosition& other){
            m_seekPosition= other.m_seekPosition;
            m_startBound = other.m_startBound;
            m_endBound = other.m_endBound;
        }
        virtual void accept(SeekPositionVisitor& v) {
            v.visit(*this);
        }
        SeekPosition* clone(){
            return new UtcInstantSeekPosition(*this);
        }
        UtcTimeInstant m_seekPosition;
        UtcTimeInstant m_startBound;
        UtcTimeInstant m_endBound;
    };


	/**
	 * Construct a seek request with all the information required to resolve 
	 * the seek request.
	 * @param seekPosition The requested seek position.
	 * @param positionMode The mode to interpret the seek position.
	 * @param changeRange The estimated chunk range currently available on the CDN.
	 * @param firstTunedChunkNumber The number of the first tuned chunk.
	 * @param streamReferencePoint The reference point in the stream to use for resolution.
	 * @param deliveryClock The clock being used for pacing delivery.
	 * @param chunkIdBeingDelivered The ID of the current chunk being delivered.
     * @param firstPcrInSegment The first PCR value in the current chunk.
	 * @param currentTime The current system time in milliseconds.
     * @param sessionType The type of session.
	 */

	SeekRequest(
        SeekPosition& seekPosition,
		const DEPRECATED_ABR_POSITION_TYPE positionMode,
		const SegmentRange &segmentRange,
		const unsigned long firstTunedChunkNumber,
        const StreamReferencePoint &streamReferencePoint,
        const deliverer::DeliveryClock &deliveryClock,
        const unsigned long chunkIdBeingDelivered,
        const legacy_iso13818_1::PCR firstPcrInSegment,
		const AbsoluteTimeValue currentTime,
        const DEPRECATED_ABR_SESSION_TYPE sessionType);

    ~SeekRequest();

    /**
     * Return the seek position for this request.
     * @return The requested seek position.
     */
    SeekPosition& getSeekPosition() const;

    /**
     * Return the session type (download or playback).
     * @return The session type.
     */
    DEPRECATED_ABR_SESSION_TYPE getSessionType() const;




private:
	/** The requested seek position. */
    SeekPosition* m_seekPosition;

    /** The session type. */
    const DEPRECATED_ABR_SESSION_TYPE m_sessionType;

};

} // namespace abr

#endif
