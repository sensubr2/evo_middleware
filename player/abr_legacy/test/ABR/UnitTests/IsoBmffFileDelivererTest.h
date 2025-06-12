/*
 * Copyright (c) 2013: NDS Limited 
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

/**
*******************************************************************************
 * Unit tests and control for the DASH ISO-BMFF box parser.
 *
 * @file IsoBmffBoxParserTest.h
 * @date February 7, 2013
 * @author Bruce Osler (brosler@cisco.com)
 *
 * $Id: $
 *
*******************************************************************************
 */

#ifndef ISOBMFF_FILE_DELIVERER_TEST_H
#define ISOBMFF_FILE_DELIVERER_TEST_H

#include "UsefulAssert.h"
#include "AbrCommon.h"
#include "PortableObjects.h"
#include "IsoBmffFragment.h"
#include "SystemCounter.h"
#include "DeliveryClock.h"
#include "DeliveryQueue.h"
#include "StreamStatistics.h"
#include "DeliveryMode.h"
#include "IsoBmffFileDeliverer.h"
#include "SegmentDelivererTestFramework.h"

#include <fstream>

#include "gtest/gtest.h"


// setup in the make to turn DASH_ISOBMFF capability on or off during build.
#ifdef DASH_ISOBMFF_CLASSES


namespace abr {

namespace deliverer {

namespace paced {

struct IsoBmffFileDelivererCallbackStub : DelivererCallbackStub {
    enum eTerminalStatus {
        PENDING,
        FAILED,
        SUCCESS
    };

    IsoBmffFileDelivererCallbackStub(porting::vector<char> initSeg,
                                     porting::vector<char> mediaSeg)
        : m_persistFileURL()
        , m_checkFile()
        , m_checkFilePos(0)
    {
        m_checkFile.resize(initSeg.size() + mediaSeg.size());
        uint32_t i=0, pos=0;
        for (; i<initSeg.size(); ++i) {
            m_checkFile[pos] = initSeg[i];
            ++pos;
        }
        for (i=0; i<mediaSeg.size(); ++i) {
            m_checkFile[pos] = mediaSeg[i];
            ++pos;
        }
    }

    IsoBmffFileDelivererCallbackStub()
        : m_persistFileURL()
        , m_checkFile()
        , m_checkFilePos() {};

    virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data,
                                                                const unsigned long dataLength,
                                                                const ABR_CHUNK_INFO *chunkInfo,
                                                                ABR_SEGMENT_INFO *segmentInfo,
                                                                ABR_DOWNLOAD_PROGRESS *downloadProgress)
    {
        ABR_PERSIST_FULL_SEGMENT_RETURNS result = ABR_PERSIST_FULL_SEGMENT_SUCCESS;
        const uint8_t *endData = (data + dataLength);
        
        if (m_checkFile.size() > 0) {
            if (m_persistFileURL.empty()) {
                m_persistFileURL = segmentInfo->_segmentURL;
            }

            if (m_persistFileURL != segmentInfo->_segmentURL) {
                result = ABR_PERSIST_FULL_SEGMENT_FAILED;
            } else {
                while ((m_checkFilePos<m_checkFile.size()) && (data < endData)) {
                    if (*data != m_checkFile[m_checkFilePos]) {
                        result = ABR_PERSIST_FULL_SEGMENT_FAILED;
                        break;
                    }
                    ++m_checkFilePos;
                    ++data;
                }
            }
        }

        if (result == ABR_PERSIST_FULL_SEGMENT_SUCCESS) {
            result = DelivererCallbackStub::persistFullSegment(data,
                                                               dataLength,
                                                               chunkInfo,
                                                               segmentInfo,
                                                               downloadProgress);
        }

        return result;
    }

private:
    porting::string          m_persistFileURL;
    porting::vector<uint8_t> m_checkFile;
    unsigned long            m_checkFilePos;
};


struct AbrSessionConfig {
    ABR_SESSION_CONFIG m_config;

    AbrSessionConfig() {
        memset(&m_config, 0, sizeof(m_config));
        m_config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    }
};


/**
 */
class IsoBmffFileDelivererTest : public ::testing::Test {
public:
    /**
     * Constructor -
     */
    IsoBmffFileDelivererTest();

    /**
     * Class destructor -
     */
    ~IsoBmffFileDelivererTest();

    /**
     * Simple method used to simplify sucking an external file into the local
     * m_data buffer.
     *
     * @param *fileName - path+fileName string of a file to be loaded
     * @return true if the fragment was loaded successfully, false otherwise.
     */
    bool importFragment(const char *fileName);

protected:
    // needs to be this way - an artifact of gtest
    porting::vector<char> m_data;
    DeliveryQueue      m_deliveryQueue;
    SystemCounter      m_systemCounter;
    AbrSessionConfig   m_abrSessionConfig;
    BandwidthPolicy    m_bandwidthPolicy;
    DeliveryClock      m_deliveryClock;
    StreamStatistics   m_streamStatistics;
    DeliveryMode       m_deliveryMode;
    trick_mode::TrickModeConfiguration m_trickModeConfig;

private:
};

} //namespace deliverer

} //namespace paced

} //namespace abr

#endif // DASH_ISOBMFF_CLASSES

#endif // ISOBMFF_FILE_DELIVERER_TEST_H
