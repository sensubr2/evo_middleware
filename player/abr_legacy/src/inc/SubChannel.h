/*
 * Copyright (c) 2012: NDS Limited 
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
#ifndef SUBCHANNEL_H
#define SUBCHANNEL_H

#include "AbrCommon.h"
#include "Primitive.h"
#include "ValueHistory.h"

namespace legacy_abr {

/**
 * A class representing a subchannel.
 */
class SubChannel : private NotAllocatable {
public:
 
    /**
     * Default null subchannel instance.
     */
    SubChannel();

    /**
     * Constructor
     * @param [in] name The numberical value this subchannel is labelled with.
     * @param [in] bitrateMultiplier The multiplier to convert the labelled bitrate into bps
     * @param [in] canBeSelected Flag to say if this subchannel should be used or ignored or only used if local
     */
    SubChannel(const porting::string &name, const BitsPerSecond bitrateMultiplier, const int canBeSelected);

    /**
     * Constructor
     * @param [in] labelledBitrate The label to use for this subchannel.
     * @param [in] canBeSelected Flag to say if this subchannel should be used or ignored or only used if local
     */
    SubChannel(const porting::string &labelledBitrate, const int canBeSelected);

    /**
     * Constructor
     * @param [in] subChannelDetail The subchannel details
     * @param [in] bitrateMultiplier The multiplier to convert the specified channel bitrate into bps
     */
    SubChannel(const DEPRECATED_ABR_SUBCHANNEL_DETAIL &subChannelDetail, const BitsPerSecond bitrateMultiplier);

    /**
     * returns the labelled bitrate.
     * @return The labelled bitrate.
     */
    const porting::string &getLabelledBitrate() const;

    /**
     * Returns the average overserved bitrate of the subchannel.
     * If not observed bitrates are available, then it returns the labelled Bitrate in bits per second.
     * @return the observed bitrate.
     */
    BitsPerSecond getObservedBitrate() const;

    /**
     * adds an observed bitrate to the list of observed bitrates.
     * @param [in] observedBitrate The bitrate to add to the list.
     */
    void addObservedBitrate(const BitsPerSecond observedBitrate);

    /**
     * Returns the labelled bitrate as a numerical bits per second value.
     * @return the labelled bitrate as a numerical bits per second value.
     */
    BitsPerSecond getLabelledBitrateAsbps() const;

    /** 
     * Returns true if this subchannel should only be considdered if it is stored locally.
     */
    bool shouldOnlyUseIfLocal() const;

private:
    
    /** 
     * The labelled bitrate for this subchannel.
     */
    porting::string m_labelledBitrate;

    /**
     * The labelled bitrate in bits per second.
     */
    BitsPerSecond m_labelledBitrateAsbps;

    /**
     * A history of the observed bitrates.
     */
    ValueHistory<BitsPerSecond, 5> m_observedTransferRates;

    /**
     * Used to determine when this subchannel can be selected.
     * Defaults to 1, which is 'can always be selected'.
     */
    Primitive<int, 1> m_canBeSelected;
};

} //abr
#endif
