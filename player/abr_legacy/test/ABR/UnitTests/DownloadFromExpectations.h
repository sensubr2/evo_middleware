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
 * $Id: DownloadFromExpectations.h 9745 2014-06-27 08:47:05Z casadoma $
 */

#ifndef __DOWNLOAD_FROM_EXPECTATIONS_H__
#define __DOWNLOAD_FROM_EXPECTATIONS_H__

#include "AbrCommon.h"
#include "BandwidthPolicy.h"
#include "BufferReceiver.h"
#include "ContentDownloaderStub.h"
#include "DeliveryClock.h"
#include "DownloadableSegment.h"
#include "SubChannel.h"
#include "SystemCounter.h"
#include "HttpContentDownload.h"

namespace abr {
namespace mocks {

/**
 * Type of expectation.
 */
enum ExpectationType { 
    Playlist, ///<A playlist download
    TextSegment,//< A text segment for download (e.g WebVTT subtitles file)
    Segment,  ///<A segment download
    DelivererStart, ///<Deliverer start point
    SetUrl, ///Change source URL
    SeekToUtc, ///Ask for seeking in a UtcInstant
    SeekTo,//Ask for seeking
    ChangeDeliveryMode, ///Ask for setting the delivery mode
    CheckerFunctor,///A fucntor to be called to make a check at an especific point.
    PreExpectationCheckerFunctor,///A fucntor to be called to make a check at an especific point.
    Accept,     ///<A trigger for the chunk preprocessor to kick the time onwards during acceptChunk()
                ///<Also used following manifest reads to indicate the time must be updated.
    DownloadError, ///<Fail download for some reason
    DownloadInitialiser ///<singnal for initialising the Download of an asset
};



/**
* @brief The Checker struct
* Interface to be implemented in the test for doing
* specific checks in a specific point
*/
struct Checker {
    /**
     * @brief check
     * The specific check to be done.
     */
    virtual void check() =0;
    /**
     * @brief clone
     * the checeker needs to know how to copy itself
     * @return a copy of itself
     */
    virtual Checker* clone() const = 0;
};

/**
 * @brief The PreExpectationChecker struct
 * Checker that has to be done in the next iteration of the loop of the BufferReceiver (due to conditions wait)
 * so, we move this check to next segment expectation and it will be executed before dealing
 * with the current expectation,
 */
struct PreExpectationChecker: Checker{

};


/**
 * @brief The GetAttainedPositionChecker struct
 * Checker functor to be called as an expectation.
 * Note: This checker has to be called after a seek or seekToDate or SeekTo request
 *      if not it will block the test.
 */
struct GetAttainedPositionChecker: PreExpectationChecker {
    GetAttainedPositionChecker(abr::BufferReceiver &bufferReceiver,int pos, ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping):
        m_bufferReceiver(bufferReceiver),m_pos(pos),m_boundaryClipping(boundaryClipping){
    }

    void check() {
        ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping;
        int seekResponse = m_bufferReceiver.getAttainedSeekPosition(boundaryClipping);
        EXPECT_EQ(m_pos,seekResponse);
        EXPECT_EQ(m_boundaryClipping,boundaryClipping);
    }
    Checker* clone() const {
        return new GetAttainedPositionChecker(m_bufferReceiver,m_pos,m_boundaryClipping);
    }

    abr::BufferReceiver &m_bufferReceiver;
    int m_pos;
    ABR_SEEK_BOUNDARY_CLIPPING m_boundaryClipping;
};





/**
 * What to expect
 */
struct ExpectationDetail {
    ///The type
    ExpectationType m_type;
    ///The url
    abr::porting::string m_url;
    ///The X-Bitrate header
    abr::porting::string m_xBitRateHeader;

    ///the UTC time Instant
    abr::UtcTimeInstant m_timeInstant;

    ///the delivery mode to be set.
    ABR_DELIVERY_MODE m_deliveryMode;

    ///Checker to be executed before dealing with this expectation.
    abr::porting::shared_ptr<Checker> m_preExpectationChecker;

    ///Checker to be executed by calling kickclok()
    abr::porting::shared_ptr<Checker> m_checker;

    ///http byte range to be checked
    abr::ByteRange m_byteRange;

    struct SeekInfo {
        int m_seekPosition;
        ABR_POSITION_TYPE m_positionMode;
        bool m_sendFlush;
        trick_mode::TrickModeConfiguration m_trickModeConfiguration;

        SeekInfo() : m_seekPosition(0), m_positionMode(ABR_POSITION_START_POINT), m_sendFlush(false) {}

        SeekInfo& operator =(const SeekInfo& other) {
            m_seekPosition = other.m_seekPosition;
            m_positionMode = other.m_positionMode;
            m_sendFlush = other.m_sendFlush;
            m_trickModeConfiguration = other.m_trickModeConfiguration;
            return *this;
        }
    };
    SeekInfo m_seekInfo;

    struct Pieces {
        AbsoluteTimeValue m_timeOfArrival;
        DurationMs m_contentDuration;
        typedef abr::porting::vector<char> DataType;
        abr::porting::shared_ptr<DataType> m_data;
        Primitive<bool, false> m_isMissing;

        Pieces(const AbsoluteTimeValue timeOfArrival, const DurationMs contentDuration, const DataType &data) :
            m_timeOfArrival(timeOfArrival), m_contentDuration(contentDuration), m_data(new DataType(data)) {
        }
        Pieces(const AbsoluteTimeValue timeOfArrival, const DurationMs contentDuration, const size_t dataSize) :
            m_timeOfArrival(timeOfArrival), m_contentDuration(contentDuration), m_data(new DataType(dataSize)) {
        }
    };
    //All the data associated with the expectation in pieces + timestamps (i.e. can vary transfer rate midway through)
    abr::porting::list<Pieces> m_dataPieces;
    //All the data associated with the expectation in pieces + timestamps (i.e. can vary transfer rate midway through) - playlists only
    abr::porting::list<Pieces> m_dataPiecesPlaylists;
    ExpectationDetail(const char *const url, ExpectationType type) :m_type(type), m_url(url), m_deliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING) {}
    ExpectationDetail(ExpectationType type) :m_type(type), m_url(""), m_deliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING) {}
};

///Typedef for ordered list of expectations
typedef abr::porting::list<ExpectationDetail> BLOBS;

/**
 * Helper for dropping info into the expectations
 */
template<typename T>
struct ExpectationPlaceholder {
    T m_t;
    ExpectationPlaceholder(T t) : m_t(t) {
    }
    operator T () const {
        return m_t;
    }
};

typedef ExpectationPlaceholder<BitsPerSecond> DownloadRate;
typedef ExpectationPlaceholder<DurationMs> TimeFromNow;
typedef ExpectationPlaceholder<abr::porting::string> ChannelChange;
typedef ExpectationPlaceholder<abr::UtcTimeInstant> SeekToDate;
typedef ExpectationPlaceholder<ABR_DELIVERY_MODE> SetDeliveryMode;

struct Seek : public ExpectationPlaceholder<int> {
    Seek(const int seekPosition, const ABR_POSITION_TYPE positionMode, const bool sendFlush, const trick_mode::TrickModeConfiguration &trickModeConfiguration);
    ABR_POSITION_TYPE m_positionMode;
    bool m_sendFlush;
    const trick_mode::TrickModeConfiguration &m_trickModeConfiguration;
};


struct DelivererBurstPoint : public ExpectationPlaceholder<DurationMs> {
    DelivererBurstPoint(const DurationMs burstSize) : ExpectationPlaceholder<DurationMs>(burstSize) {
    }
};

struct RepresentativeSegmentData : public ExpectationPlaceholder<size_t> {
    const DurationMs m_duration;
    RepresentativeSegmentData(const BitsPerSecond dataRate, const DurationMs duration);
};

struct MissingSegmentData : public ExpectationPlaceholder<size_t> {
    MissingSegmentData ();
};


struct ErrorCode : public ExpectationPlaceholder<ABR_DOWNLOAD_STATUS> {
    ErrorCode(const ABR_DOWNLOAD_STATUS errorCode) : ExpectationPlaceholder<ABR_DOWNLOAD_STATUS>(errorCode) {}
};

struct Repeat : public ExpectationPlaceholder<size_t> 
{
    Repeat(size_t count) : ExpectationPlaceholder<size_t>(count) {}
};

struct XBitRateHeader : public ExpectationPlaceholder<abr::porting::string> {
    XBitRateHeader(const char * value) : ExpectationPlaceholder<abr::porting::string>(value) {}
};

struct HttpByteRange : public ExpectationPlaceholder<abr_uint64_t> {
    HttpByteRange(abr_uint64_t len,abr_uint64_t offset);

    abr_uint64_t m_offset;
};

struct RepeatEnd {};

class DownloadFromExpectations;

// variant object holder, based on boost::any
struct anyExpectation
{
    // Template that controls which types are supported in this variant "any" object, defaults to an unsupported value
    template<typename T>
    struct Type { static const int Id = -1; };

public: // structors

    anyExpectation() : content(0)
    {}

    template<typename ValueType>
    anyExpectation(const ValueType & value) : content(new holder<ValueType>(value))
    {}

    anyExpectation(const anyExpectation & other) : content(other.content ? other.content->clone() : 0)
    {}

    ~anyExpectation() {
        delete content;
    }

    anyExpectation & swap(anyExpectation & rhs)
    {
        std::swap(content, rhs.content);
        return *this;
    }

    template<typename ValueType>
    anyExpectation & operator=(const ValueType & rhs)
    {
        anyExpectation(rhs).swap(*this);
        return *this;
    }

    anyExpectation & operator=(anyExpectation rhs)
    {
        rhs.swap(*this);
        return *this;
    }

    bool empty() const {
        return !content;
    }

    const int type() const {
        return content ? content->type() : Type<void>::Id;
    }

public: // internals, public for any_cast to work
    struct placeholder
    {
        virtual ~placeholder() {}
        virtual const int type() const = 0;
        virtual placeholder * clone() const = 0;
    };
    template<typename ValueType>
    struct holder : public placeholder
    {
        holder(const ValueType & value) : held(value) {
        }

        virtual const int type() const {
            return Type<ValueType>::Id;
        }

        virtual placeholder * clone() const {
            return new holder(held);
        }

        const ValueType& held;

    private:
        holder & operator=(const holder &);
        // prevent compilation with unsupported type
        // if you get an error about this array size the type is unsupported
        static const char dummy_[Type<ValueType>::Id > 0 ? 1 : -1];
    };

    placeholder * content;
};



// set up supported Expectation types in anyExpectation objects, each ID must be unique and greater than 0
template<> struct anyExpectation::Type<ExpectationDetail>  {            static const int Id = 1;  };
template<> struct anyExpectation::Type<abr::porting::string>  {         static const int Id = 2;  };
template<> struct anyExpectation::Type<RepresentativeSegmentData>  {    static const int Id = 3;  };
template<> struct anyExpectation::Type<DownloadRate>  {                 static const int Id = 4;  };
template<> struct anyExpectation::Type<TimeFromNow>  {                  static const int Id = 5;  };
template<> struct anyExpectation::Type<DelivererBurstPoint>  {          static const int Id = 6;  };
template<> struct anyExpectation::Type<ChannelChange>  {                static const int Id = 7;  };
template<> struct anyExpectation::Type<SeekToDate>  {                   static const int Id = 8;  };
template<> struct anyExpectation::Type<Seek>       {                    static const int Id = 9;  };
template<> struct anyExpectation::Type<PreExpectationChecker>  {        static const int Id = 10; };
template<> struct anyExpectation::Type<Checker>  {                      static const int Id = 11; };
template<> struct anyExpectation::Type<SetDeliveryMode> {               static const int Id = 12; };
template<> struct anyExpectation::Type<MissingSegmentData>  {           static const int Id = 13; };
template<> struct anyExpectation::Type<HttpByteRange>  {                static const int Id = 14; };
template<> struct anyExpectation::Type<ErrorCode>  {                    static const int Id = 15; };


template<typename ValueType>
const ValueType * any_cast(const anyExpectation * operand)
{
    return operand && operand->type() == anyExpectation::Type<ValueType>::Id
        ? &static_cast<const anyExpectation::holder<ValueType> *>(operand->content)->held
        : 0;
}

template<typename ValueType>
const ValueType & any_cast(const anyExpectation & operand)
{
    const ValueType* vt = any_cast<ValueType>(&operand);
    assert(vt != NULL); // attempted to cast to a different type than the anyExpectation contains, should never happen
    return *vt;
}

template<typename T, typename U>
void replay(const anyExpectation &a, U &output) {
    output << any_cast<T>(a);
}

struct RepeatedExpectations 
{
    size_t m_count;
    DownloadFromExpectations& m_target;
    porting::vector<anyExpectation> m_expectations;

    porting::vector<abr::porting::string> m_blobs;

    RepeatedExpectations(DownloadFromExpectations& target, size_t count) : m_count(count), m_target(target) {
    }

    template<typename T>
    RepeatedExpectations &operator <<(const T &type) {
        m_expectations.push_back(anyExpectation(type));
        return *this;
    }
    RepeatedExpectations &operator <<(const char * blob) {
        // convert char* into porting::string to handle memory allocations
        m_blobs.push_back(blob);
        m_expectations.push_back(anyExpectation(m_blobs.back()));
        return *this;
    }

    DownloadFromExpectations &operator <<(const RepeatEnd &end) {
        for(size_t i = 0; i < m_count; ++i) {
            replayExpectations();
            if(::testing::Test::HasFatalFailure()) {
                break;
            }
        }
        return m_target;
    }

    void replayExpectations() {
        for(size_t i = 0; i < m_expectations.size(); ++i) {
            switch(m_expectations[i].type())
            {
            case anyExpectation::Type<void>::Id:
                // unsupported type, fall through
                // this case is first so that unsupported types get flagged as duplicates of this case
            default:
                FAIL() << "broken Expectation code if we get here!";
                break;
            case anyExpectation::Type<ExpectationDetail>::Id:
                replay<ExpectationDetail>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<abr::porting::string>::Id:
                replay<abr::porting::string>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<RepresentativeSegmentData>::Id:
                replay<RepresentativeSegmentData>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<DownloadRate>::Id:
                replay<DownloadRate>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<TimeFromNow>::Id:
                replay<TimeFromNow>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<DelivererBurstPoint>::Id:
                replay<DelivererBurstPoint>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<ChannelChange>::Id:
                replay<ChannelChange>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<SeekToDate>::Id:
                replay<SeekToDate>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<Seek>::Id:
                replay<Seek>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<PreExpectationChecker>::Id:
                replay<PreExpectationChecker>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<Checker>::Id:
                replay<Checker>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<SetDeliveryMode>::Id:
                replay<SetDeliveryMode>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<ErrorCode>::Id:
                replay<ErrorCode>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<MissingSegmentData>::Id:
                replay<MissingSegmentData>(m_expectations[i], m_target);
                break;
            case anyExpectation::Type<HttpByteRange>::Id:
                replay<HttpByteRange>(m_expectations[i], m_target);
                break;
            }
        }
    }
};
/**
 * Implements interfaces to control downloads and time using expectations.
 */
class DownloadFromExpectations : 
    public abr::BaseSystemCounter,  
    public HttpDownloadCallback {
public:
    /**
     * Trivial type to denote the end of expectations.
     */
    struct End {};

    DownloadFromExpectations();
    /**
     * Start the definition of an expectation
     */
    DownloadFromExpectations &operator <<(const ExpectationDetail &type);
    /**
     * Add a blob of data to the current expectation.
     * For an expectation of type 'Segment', the size of data is rounded up to the LCM of 1880 and the len of string specified.
     * Playlists will be returned as specified.
     * Accept should not have associated data (it will be ignored).
     * @param[in] blob A string of data to return in the download.
     */
    DownloadFromExpectations &operator <<(const char * blob);
    /**
     *
     */
    DownloadFromExpectations &operator <<(const abr::porting::string &blob) {
        return *this << blob.c_str();
    }
    /**
     * Specify an amount of data to associate with the current expectation (doesn't matter what it is)
     */
    DownloadFromExpectations &operator <<(const RepresentativeSegmentData &segmentData);

    /**
     * Specify ByteRange associated to an Url.
     */
    DownloadFromExpectations &operator <<(const HttpByteRange &httpByteRange);

    /**
     * Specify an amount of data to associate with a missing segment for the current expectation.
     */
    DownloadFromExpectations &operator <<(const MissingSegmentData &segmentData);
    /** 
     * Specify an X-Bitrate Header for the current segment (it must be a segment)
     */
    DownloadFromExpectations &operator <<(const XBitRateHeader &xBitRateHeader);
    /**
     * Specify the transfer rate for all future expectations
     */
    DownloadFromExpectations &operator <<(const DownloadRate &bps);
    /**
     * Insert a time increase independently of download.
     */
    DownloadFromExpectations &operator <<(const TimeFromNow &fromNow);
    /**
     * Insert deliverer start (burst) point from which buffer levels will be simulated.
     */
    DownloadFromExpectations &operator <<(const DelivererBurstPoint &burstPoint);
    /** 
     * Insert a channel change event.
     */
    DownloadFromExpectations &operator <<(const ChannelChange &channelChange);

    /**
     * Insert a seek to date event.
     */
    DownloadFromExpectations &operator <<(const SeekToDate &seekTodate);

    /**
     * Insert a seek  event.
     */
    DownloadFromExpectations &operator <<(const Seek &seek);

    /**
     * Insert a delivery mode change
     */
    DownloadFromExpectations &operator <<(const SetDeliveryMode &setDeliveriMode);

    /** 
     * Insert a error code for a DownloadError expectation.
     */
    DownloadFromExpectations &operator <<(const ErrorCode &errorCode);

    RepeatedExpectations operator <<(const Repeat &repeat) {
        return RepeatedExpectations(*this, static_cast<size_t>(repeat));
    }

    /**
     * Insert a checker at this point.
     */
    DownloadFromExpectations &operator <<(const Checker &checker);

    /**
     * Insert a checker that will be executed in the context of the next expectation
     * and before it.
     */
    DownloadFromExpectations &operator <<(const PreExpectationChecker &preExpectationCheck);


    /**
     * End the expectation capture
     */
    void operator <<(const End &);
    /**
     * Used to check whether to advance the clock independently of a download.
     * @return Number of expectations to remove.
     */
    int kickClock();
    /**
     * Simulation of deliverer to ensure buffer level is maintained at correct level.
     * Interrogate front of expectations for a change in delivery state and execute that expectation if found.
     * Update buffer level from elapsed time and start point.
     */
    void simulateDeliverer(const DurationMs pendingAmountToRemove);
    /**
     * Provide a BandwidthPolicy to simulate deliverer behaviour.
     */
    void setBandwidthPolicy(abr::BaseBandwidthPolicy &bandwidthPolicy);
    /**
     * Provide a DeliveryClock for deliverer simulation.
     */
    void setDeliveryClock(abr::deliverer::DeliveryClock &deliveryClock);
    /** 
     * Provide a BufferReceiver to trigger Url change
     */
    void setBufferReceiver(abr::BufferReceiver &bufferReceiver);
    /**
     * Provide DeliveryMode to change it.
     */
    void setDeliveryMode(abr::DeliveryMode  &deliveryMode);
    /**
     * Clear the buffer.
     */
    void resetBufferDuration();
    /**
     * @return The current time according to expectations
     */
    virtual AbsoluteTimeValue get(const bool requestSystemClock);

    virtual ABR_HTTP_HANDLE createHttpContentDownload(const unsigned long maximumMemoryPoolSize) { 
        return this; 
    }
    virtual void destroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {}
    virtual void setRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {}
    /**
     * Handler for C method to download a cyclic object (e.g. data segment).
    */
#ifdef ABR_BYTE_RANGE_SUPPORTED
    ABR_DOWNLOAD_STATUS downloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, const abr_uint64_t *byteRangeOffset, const abr_uint64_t *byteRangeLength);
#else
    ABR_DOWNLOAD_STATUS downloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData);
#endif
    /**
     * Handler for C method to free a cyclic object
    */
    void freeCyclicObjectData(ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry);
    /** 
     * Handler for C method to continue the download of a cyclic object (e.g. data segment).
    */
    ABR_DOWNLOAD_STATUS continueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize);
    /** 
     * Handler for C method to get the size of a cyclic object (e.g. data segment) for download.
    */
    virtual int getPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize);
    /**
     * Handler for C method to download an object (e.g. to download a m3u8 or ptr manifest)
    */
    int downloadObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char** objectData, unsigned long* objectDataLength);
    /**
     * Handler for C method to free a download object
    */
    void freeObjectData(char* objectData);
    /** 
     * Handler for C method to cancel a download
    */
    void cancelDownload(ABR_HTTP_HANDLE downloadHandle);

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
    /// Handler for getting response headers after a download call
    ABR_HEADER_PARSE_STATUS getResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char* const responseHeader, const char** const responseValue);
#endif

    const BLOBS &getSegments() const;
    bool hadError() const;


    /**
     * @brief simulate sleep, called from bufferReceiver.
     * @param timeoutMs, time to be added to the current time.
     */
    void sleep(const unsigned long timeoutMs);

    /**
     * @brief waitForshutdownCalled, called on the BufferReceiver thread
     * at the end of trivial preprocessor to give option to the test thread to complete the
     * execution (call shutDown )of the test just before finishing it.
     */
    void waitForshutdownCalled();

    /**
     * @brief shutdownCalled, resume the execution stopped with waitForshutdownCalled
     */
    void shutdownCalled();


private:
    /**
     * Update time during test execution.
     */
    void setTime(const AbsoluteTimeValue time);

    /**
     * Update time for playlists during test execution.
     */
    void setTimePlaylists(const AbsoluteTimeValue time);

    /**
     * Call after the reading of a manifest. It will determine whether the clock must be progressed before the next action.
     */
    void kickIfRequired();

    BLOBS m_downloads;
    Primitive<AbsoluteTimeValue,0> m_sleptTime; //
    AbsoluteTimeValue m_nextTime; //to be used for all types
    AbsoluteTimeValue m_nextTimePlaylists; //to be used for playlists only
    DownloadRate m_rate;
    abr::porting::auto_ptr<AbsoluteTimeValue> m_lastSimulatedDeliveryTime; // used for all types
    abr::porting::auto_ptr<AbsoluteTimeValue> m_lastSimulatedDeliveryTimePlaylists; // for playlists only
    abr::BaseBandwidthPolicy *m_bandwidthPolicy;
    abr::deliverer::DeliveryClock *m_deliveryClock;
    abr::BufferReceiver *m_bufferReceiver;
    abr::DeliveryMode* m_deliveryMode;
    bool m_hadError;
    DurationMs m_bufferDuration;
    int m_segmentCounter;
    Primitive<bool, false> m_downloadInProgress;
    abr::porting::string m_xBitRateHeader;

    abr::porting::condition m_precesorCondition;
    mutable abr::porting::mutex m_preprocesorMutex;
    Primitive<bool,false>    m_bufferReceiverEnded;
};

} //namespace mocks
} //namespace abr

#endif //__DOWNLOAD_FROM_EXPECTATIONS_H__
