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

namespace abr {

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
     * @param[in] labelledBitrate The label to use for this subchannel.
     * @param[in] needSeperateMetadata Flag to indicate whether we need to download metadata first before we can retieve any data from this subchannel
     * @param[in] firstInPlaylist Flag to indicate that this is the bitrate we should start playing from (first in the playlist).
     */
    SubChannel(const porting::string &labelledBitrate, bool needsSeperateMetadata, bool firstInPlaylist = false);

    /**
     * Constructor
     * @param[in] labelledBitrate The label to use for this subchannel.
     * @param[in] horizontalRes horizontal resolution for this subchannel.
     * @param[in] verticalRes vertical resolution for this subchannel.
     * @param[in] needSeperateMetadata Flag to indicate whether we need to download metadata first before we can retieve any data from this subchannel
     * @param[in] firstInPlaylist Flag to indicate that this is the bitrate we should start playing from (first in the playlist).
     */
    SubChannel(const porting::string &labelledBitrate, int &horizontalRes,int &verticalRes,bool needsSeperateMetadata, bool firstInPlaylist = false);

    /**
     * returns the labelled bitrate.
     * @return The labelled bitrate.
     */
    const porting::string &getLabelledBitrate() const;
    int getHorizontalResolution() const ;
    int getVerticalResolution() const ;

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
     * Query whether this subchannel still needs metadata before it can be retrieved
     */
    bool stillNeedsMetadata() const;

    /**
     * Set the flag that we no already have the metadata for this subchannel.
     * Note: this is an assumption made based on the fact that we have chosen to download from this Subchannel before
     */
    void setHasMetadata();

    /**
     * Return the flag to indicate that this bitrate is the one we should start from (first in the playlist).
     */
    bool startFromThis();

private:

    /** 
     * The labelled bitrate for this subchannel.
     */
    porting::string m_labelledBitrate;
    /**
     * The horizontal resolution for this subchannel.
     */
    Primitive<int> m_horizontalResolution;
    /**
     * The vertical resolution for this subchannel.
     */
    Primitive<int> m_verticalResolution;
    /**
     * The labelled bitrate in bits per second.
     */
    BitsPerSecond m_labelledBitrateAsbps;

    /**
     * A history of the observed bitrates.
     */
    ValueHistory<BitsPerSecond, 5> m_observedTransferRates;

    /**
     * Indicates whether this representation still requires metadata (such as init or index segments) to be downloaded before it is usable
     */
    Primitive<bool> m_stillNeedsMetadata;

    /**
     * Indicates that this bitrate is the one we should start from (first in the playlist).
     */
    Primitive<bool, false> m_startFromThis;
};

} //abr
#endif
