

#include "ComponentTestProxies.h"
#include <cstdio>
#include <cmath>
#include "UtcTimeInstant.h"

#if _MSC_VER
# define snprintf _snprintf
#endif

namespace abr {

networkLossStorage* networkLossStorage::nls = 0;

int PointerFileReloadProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus) {
    if (!pointerFileDataSet) {
        porting::string ptr(*objectData, *objectData + *objectDataLength);
        LOG_MESSAGE( " ----------- processing ptr: " + ptr.c_str() );
        if(objectData != NULL && *objectDataLength != 0) {
            std::sscanf(*objectData, "%*f %*s %*s %x - %x %d", &startSegment, &endSegment, &segmentDuration);

            startText.assign(*objectData, 40);

            endSegment = startSegment + (m_numberOfSegments-1);

            char *afterSegment = strstr (*objectData, " 5000");
            endText.assign(afterSegment, *objectData + *objectDataLength);

            pointerFileDataSet = true;
        }
    }

    if(pointerFileDataSet ) {
        if (previousStatus == ABR_DOWNLOAD_COMPLETE) {
            if ((time(0) - lastPointerReloadTime) >= (segmentDuration/1000)) {
                char temp[350];
                startSegment++;
                endSegment++;
                LOG_MESSAGE( " ----------- updating ptr: " + porting::lexical_cast<porting::string>(startSegment) + "-" + porting::lexical_cast<porting::string>(endSegment) );
                int newLen = snprintf(temp, 350, "%s%x-%x%s", startText.c_str(), startSegment, endSegment, endText.c_str());

                strncpy(*objectData, temp, porting::min<size_t>(newLen, *objectDataLength));

                // Adjust the length of data stored.
                *objectDataLength = porting::min<size_t>(newLen, *objectDataLength);
                lastPointerReloadTime = time(0);
            }
        } else {
            // just increment segment counters
            if ((time(0) - lastPointerReloadTime) >= (segmentDuration/1000)) {
                startSegment++;
                endSegment++;
            }
        }
    }
    return previousStatus;
}

/**
    * find the end point for the current line such that the string (start, end) can be used for parsing
    * last line in buffer is not required to end with a '\n' character
    * call in loop with new start point = old end point + 1 until NULL is returned to find all lines in buffer
    * @param[in] start buffer start point and start of the current line
    * @param[in] maximum end-of-buffer iterator point, no line shall extend beyond this point
    * @returns NULL if there is no line data or the end point of the current line
    */
char* M3U8Parser_findLineEnd(char* start, char* maximum) {
    char *result = maximum;
    char *temp = start;
    if(start >= maximum) {
        result = NULL;
    } else {
        while(temp < maximum) {
            if(*temp == '\n') {
                result = temp;
                break;
            }
            ++temp;
        }
    }
    return result;
}

int M3U8ReloadProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char *const  objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus) {
    if (previousStatus == ABR_DOWNLOAD_COMPLETE) {

        int targetDuration = 0;
        int version = 0;
        float total_duration = 0;
        porting::vector<segment> segments;
        char *lineStart = *objectData;
        char *lineEnd = M3U8Parser_findLineEnd(lineStart, (*objectData) + (*objectDataLength));
        int total_segments = 0;
        bool isUrl = false;
        porting::string firstKey;
        while(lineEnd != NULL) {
            if(strncmp(lineStart, "#EXTINF", strlen("#EXTINF")) == 0) {
                isUrl = true;
                float duration = 0;
                std::sscanf(lineStart, "#EXTINF:%f,", &duration);
                total_duration += duration;
                segments.push_back(segment());
                segments[total_segments].segment_duration = duration;
                segments[total_segments].accumulated_duration = total_duration;
            } else {
                if(isUrl) {
                    isUrl = false;
                    segments[total_segments].segment_uri.assign(lineStart, lineEnd);
                    ++total_segments;
                } else if(strncmp(lineStart, "#EXT-X-TARGETDURATION", strlen("#EXT-X-TARGETDURATION")) == 0) {
                    std::sscanf(lineStart, "#EXT-X-TARGETDURATION:%d", &targetDuration);
                } else if(strncmp(lineStart, "#EXT-X-VERSION", strlen("#EXT-X-VERSION")) == 0) {
                    std::sscanf(lineStart, "#EXT-X-VERSION:%d", &version);
                } else if(strncmp(lineStart, "#EXT-X-KEY", strlen("#EXT-X-KEY")) == 0) {
                    if(firstKey.empty()) {
                        firstKey.assign(lineStart, lineEnd);
                    }
                }
            }
            lineStart = lineEnd+1;
            lineEnd = M3U8Parser_findLineEnd(lineStart, (*objectData) + (*objectDataLength));
        }

        if(total_segments > 0) {
            float currentTime = (float)(difftime(time(0), m_initialTime));
            float restrictedTime = std::fmod(currentTime, total_duration);
            int overall_sequence = (int)(currentTime / total_duration) * total_segments;

            int firstSegment = -1;
            for(int i = 0; i < total_segments; ++i) {
                if(restrictedTime < segments[i].accumulated_duration) {
                    firstSegment = i;
                    break;
                }
            }
            // WARNING, this writes the modified M3U8 into the original buffer, assuming the original is larger than this new document
            char *buffer = *objectData;
            int buffer_len = *objectDataLength;
            int len = snprintf(buffer, buffer_len, "#EXTM3U\n");
            len += snprintf(buffer + len, buffer_len - len, "#EXT-X-TARGETDURATION:%d\n", targetDuration);
            if(version > 0) {
                len += snprintf(buffer + len, buffer_len - len, "#EXT-X-VERSION:%d\n", version);
            }
            len += snprintf(buffer + len, buffer_len - len, "#EXT-X-MEDIA-SEQUENCE:%d\n", overall_sequence + firstSegment);

            abr::UtcTimeInstant referenceTimestamp;
            if(generateProgramDateTag(referenceTimestamp)) {
                if(!referenceTimestamp.isValid()) {
                    //Derived didn't specify so initialise to value provided in the constructor.
                    referenceTimestamp = m_initialTime;
                }
                abr::UtcTimeInstant timestamp = time(0) - m_initialTime;
                timestamp += referenceTimestamp;
                len += snprintf(buffer + len, buffer_len - len, "#EXT-X-PROGRAM-DATE-TIME:%s\n", timestamp.toString().c_str());
            }

            if(!firstKey.empty()) {
                len += snprintf(buffer + len, buffer_len - len, "%s\n", firstKey.c_str());
            }

            int segmentsRemaining = m_numberOfSegments;
            int segId = m_startSegmentId = firstSegment;
            LOG_MESSAGE( "M3u8 media sequence " + porting::lexical_cast<porting::string>(overall_sequence + firstSegment) + " to " + porting::lexical_cast<porting::string>(overall_sequence + firstSegment + segmentsRemaining-1) );
            LOG_MESSAGE( "M3u8 segments " + porting::lexical_cast<porting::string>(firstSegment) + " to " + porting::lexical_cast<porting::string>((firstSegment + segmentsRemaining-1) % total_segments) );
            while(segmentsRemaining > 0) {
                if(version > 2) {
                    len += snprintf(buffer + len, buffer_len - len, "#EXTINF:%.2f,seq %d\n", segments[segId].segment_duration, overall_sequence + segId);
                } else {
                    len += snprintf(buffer + len, buffer_len - len, "#EXTINF:%d,seq %d\n", (int)segments[segId].segment_duration, overall_sequence + segId);
                }
                len += snprintf(buffer + len, buffer_len - len, "%s\n", segments[segId].segment_uri.c_str());
                if(++segId >= total_segments ) {
                    len += snprintf(buffer + len, buffer_len - len, "#EXT-X-DISCONTINUITY\n");
                    segId = 0;
                    overall_sequence += total_segments;
                }
                --segmentsRemaining;
            }

            // trailing key tag - eg ABRE
            if(!firstKey.empty()) {
                len += snprintf(buffer + len, buffer_len - len, "%s\n", firstKey.c_str());
            }

            buffer[len] = 0;
            *objectDataLength = len;
            LOG_MESSAGE( " ----------- Generated M3U8:\n" + buffer );
        } else {
        }
    }
    return previousStatus;
}

int M3U8ReloadProxyStopAdvancingManifest::execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus) {
    if (!m_saw2000Bitrate) {
        if (strstr(objectURI, "/2000/") != NULL) {
            m_saw2000Bitrate = true;
        }
    }
    if (m_saw2000Bitrate && !m_saw128After2000) {
        if (strstr(objectURI, "/128/") != NULL) {
            m_saw128After2000 = true;
        }
    }
    int result;
    if (m_reloadsToDo > 0 || strcmp(objectURI, m_masterManifestUri) == 0) { // Use M3U8ReloadProxy to reload the master manifest and for the first number of reloads
        result = M3U8ReloadProxy::execute(downloadHandle, objectURI, objectData, objectDataLength, previousStatus);

        if (strcmp(objectURI, m_masterManifestUri) != 0) {
            m_previousData = (*objectData);
        }
    } else { // The manifest will be "reloaded" without updating
        sprintf((*objectData), "%s", m_previousData.c_str());
        *objectDataLength = m_previousData.length();
        LOG_MESSAGE( " ----------- Did NOT advance M3U8:\n" + (*objectData));
        result = previousStatus;
    }
    m_reloadsToDo--;
    return result;
}


int M3U8DuplicateKeyProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus) {
    // WARNING, this writes the modified M3U8 into the original buffer, assuming the original buffer is larger than this new document
    if (previousStatus == ABR_DOWNLOAD_COMPLETE) {
        char *lineStart = *objectData;
        char *lineEnd = M3U8Parser_findLineEnd(lineStart, (*objectData) + (*objectDataLength));
        porting::string newObject;
        int doDup = duplicateEveryX - 1; // force first tag to be duplicated
        while(lineEnd != NULL) {
            porting::string s(lineStart, lineEnd);
            newObject += s;
            newObject += '\n';
            if(strncmp(lineStart, "#EXT-X-KEY", strlen("#EXT-X-KEY")) == 0) {
                // don't double the tag every time, maintain some variation to simulate HE
                if(((++doDup) % duplicateEveryX) == 0) {
                    newObject += s;
                    newObject += '\n';
                }
            }
            lineStart = lineEnd+1;
            lineEnd = M3U8Parser_findLineEnd(lineStart, (*objectData) + (*objectDataLength));
        }
        strcpy(*objectData, newObject.c_str());
        *objectDataLength = newObject.size();
        //LOG_MESSAGE( " ----------- Generated M3U8: " + newObject.c_str() );
    }
    return previousStatus;
}

int M3U8AddPlaylistTypeProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus) {
    // WARNING, this writes the modified M3U8 into the original buffer, assuming the original buffer is larger than this new document
    if (previousStatus == ABR_DOWNLOAD_COMPLETE) {
        char *lineStart = *objectData;
        char *lineEnd = M3U8Parser_findLineEnd(lineStart, (*objectData) + (*objectDataLength));
        porting::string newObject;

        while(lineEnd != NULL) {
            porting::string s(lineStart, lineEnd);
            newObject += s;
            newObject += '\n';

            // Add playlist type tag after media sequence tag
            if(strncmp(lineStart, "#EXT-X-MEDIA-SEQUENCE", strlen("EXT-X-MEDIA-SEQUENCE")) == 0) {
                newObject += "#EXT-X-PLAYLIST-TYPE:";
                if (m_typeIsEvent) {
                    newObject += "EVENT";
                } else {
                    newObject += "VOD";
                }
                newObject += '\n';
            }

            lineStart = lineEnd+1;
            lineEnd = M3U8Parser_findLineEnd(lineStart, (*objectData) + (*objectDataLength));
        }
        strcpy(*objectData, newObject.c_str());
        *objectDataLength = newObject.size();
    }
    return previousStatus;
}

int M3U8AddEndTagProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus) {
    // WARNING, this writes the modified M3U8 into the original buffer, assuming the original buffer is larger than this new document
    if (previousStatus == ABR_DOWNLOAD_COMPLETE && m_counter == 2) { //This will be done only once as after the tag is added manifest reloads will stop
        char *lineStart = *objectData;
        char *lineEnd = M3U8Parser_findLineEnd(lineStart, (*objectData) + (*objectDataLength));
        porting::string newObject;

        while(lineEnd != NULL) {
            porting::string s(lineStart, lineEnd);
            if (strncmp(lineStart, "#EXT-X-PLAYLIST-TYPE:", strlen("#EXT-X-PLAYLIST-TYPE:")) == 0) {
                newObject += "#EXT-X-PLAYLIST-TYPE:VOD\n";
            } else {
                newObject += s;
                newObject += '\n';
            }
            lineStart = lineEnd+1;
            lineEnd = M3U8Parser_findLineEnd(lineStart, (*objectData) + (*objectDataLength));
        }

        newObject += "#EXT-X-ENDLIST\n";
        strcpy(*objectData, newObject.c_str());
        *objectDataLength = newObject.size();
        LOG_MESSAGE( " ----------- Generated M3U8 with END TAG: " + newObject.c_str() );
    }
    m_counter++;
    return previousStatus;
}

int M3U8VODToEventProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus) {
    // WARNING, this writes the modified M3U8 into the original buffer, assuming the original buffer is larger than this new document
    if (previousStatus == ABR_DOWNLOAD_COMPLETE && strstr(objectURI, ".m3u8") != NULL) {
        if(!m_started) {
            m_startTime = porting::getMillisecondCounter();
            m_started = true;
        }

        const DurationMs timeSinceStart = porting::getMillisecondCounter() - m_startTime;
        const DurationMs timeInPlaylist = m_startingDuration + timeSinceStart;

        char *lineStart = *objectData;
        char *lineEnd = M3U8Parser_findLineEnd(lineStart, (*objectData) + (*objectDataLength));
        
        porting::string newObject;
        DurationMs playlistDuration = 0;
        bool limited = true;
        bool stopAfterNextUri = false;
        bool seenPlaylistType = false;
        while(lineEnd != NULL) {
            bool copyLine = true;
            porting::string s(lineStart, lineEnd);

            if(s.find("#EXT-X-PLAYLIST-TYPE:") == 0) {
                copyLine = false;
                newObject += "#EXT-X-PLAYLIST-TYPE:EVENT\n";
                seenPlaylistType = true;
            } else if(s.find("#EXT-X-ENDLIST") == 0) {
                // skipped
                copyLine = false;
            } else if(s.find("#EXTINF:") == 0) {
                limited = false;
                if(!seenPlaylistType) {
                    newObject += "#EXT-X-PLAYLIST-TYPE:EVENT\n";
                    seenPlaylistType = true;
                }

                float duration = 0;
                std::sscanf(lineStart, "#EXTINF:%f,", &duration);
                playlistDuration += static_cast<DurationMs>(1000 * duration);

                if(playlistDuration >= timeInPlaylist) {
                    stopAfterNextUri = true;
                    limited = true;
                }
            } else if(s.find("#") == 0) {
                // copied
            } else {
                newObject += s;
                newObject += '\n';
                copyLine = false;
                if(stopAfterNextUri) {
                    break;
                }
            }

            if(copyLine) {
                newObject += s;
                newObject += '\n';
            }

            lineStart = lineEnd+1;
            lineEnd = M3U8Parser_findLineEnd(lineStart, (*objectData) + (*objectDataLength));
        }
        if(!limited) {
            newObject += "#EXT-X-ENDLIST\n";
        }

        strcpy(*objectData, newObject.c_str());
        *objectDataLength = newObject.size();
        LOG_MESSAGE( " ----------- Generated Event M3U8: " + newObject.c_str() );
    }
    return previousStatus;
}

void DownloadRecorderCommon::recordSuccess(const porting::string& url) {
    porting::mutex::scoped_lock lock(m_mutex);
    m_recordedDownloads.push_back(porting::make_pair(url, DOWNLOADED));
}

void DownloadRecorderCommon::recordFailure(const porting::string& url) {
    porting::mutex::scoped_lock lock(m_mutex);
    m_recordedDownloads.push_back(porting::make_pair(url, NOT_DOWNLOADED));
}
    
int DownloadRecorderCommon::getDownloadCount(const porting::string& url) const {
    int count = 0;
    porting::mutex::scoped_lock lock(m_mutex);
    DetailsVector::const_iterator detail;
    for (detail = m_recordedDownloads.begin(); detail != m_recordedDownloads.end(); ++detail) {
        if (detail->first == url) {
            count++;
        }
    }
    return count;
}
int DownloadRecorderCommon::getSuccessCount(const porting::string& url) const {
    int count = 0;
    porting::mutex::scoped_lock lock(m_mutex);
    DetailsVector::const_iterator detail;
    for (detail = m_recordedDownloads.begin(); detail != m_recordedDownloads.end(); ++detail) {
        if (detail->first == url && detail->second == DOWNLOADED) {
            count++;
        }
    }
    return count;
}
int DownloadRecorderCommon::getFailureCount(const porting::string& url) const {
    int count = 0;
    porting::mutex::scoped_lock lock(m_mutex);
    DetailsVector::const_iterator detail;
    for (detail = m_recordedDownloads.begin(); detail != m_recordedDownloads.end(); ++detail) {
        if (detail->first == url && detail->second == NOT_DOWNLOADED) {
            count++;
        }
    }
    return count;
}

const DetailsVector& DownloadRecorderCommon::getDetailsVector() const {
    return m_recordedDownloads;
}

DownloadObjectProxy *getVodToLiveManifestDownloadObjectProxy(const time_t startTime, const int numberOfSegments, const porting::string& uri) {
    DownloadObjectProxy *result;
    if(uri.find(".ptr") != porting::string::npos) {
        result = static_cast<DownloadObjectProxy *>(new PointerFileReloadProxy(startTime, numberOfSegments));
    } else if(uri.find(".m3u8") != porting::string::npos) {
        result = static_cast<DownloadObjectProxy *>(new M3U8ReloadProxy(startTime, numberOfSegments));
    } else {
        LOG_MESSAGE( " ----------- unable to proxy " + uri.c_str() );
        GTEST_MESSAGE_("No vod2live proxy", ::testing::TestPartResult::kFatalFailure);
    }
    return result;
}

porting::shared_ptr<CallbackProxy> getVodToLiveManifestProxy(const time_t startTime, const int numberOfSegments, const porting::string& uri) {
    porting::shared_ptr<CallbackProxy> result;
    result.reset(static_cast<CallbackProxy *>(getVodToLiveManifestDownloadObjectProxy(startTime, numberOfSegments, uri)));
    return result;
}

////////////////////////////////////////////////////////////////
// <HTTP download callbacks
//
extern "C" {

#ifdef ABR_BYTE_RANGE_SUPPORTED
    ABR_DOWNLOAD_STATUS DoAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData, const abr_uint64_t* byteRangeOffset, const abr_uint64_t* byteRangeLength);
#else
    ABR_DOWNLOAD_STATUS DoAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData);
#endif
ABR_DOWNLOAD_STATUS DoAbrLoadFileCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* entry);
int DoAbrDownloadObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength);
ABR_DOWNLOAD_STATUS DoAbrLoadFileObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength);

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
ABR_HEADER_PARSE_STATUS DoAbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue);
#endif

ABR_DOWNLOAD_STATUS DoAbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize);
void DoAbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData);

} // extern "C"

extern "C" {

// -----------------------------ComponentTestsDownloadCyclicObject-----------------------------

enum ABR_DOWNLOAD_STATUS ComponentTestsDownloadCyclicObject::execute(ABR_HTTP_HANDLE downloadHandle,
                                                                     const char* const objectURI,
                                                                     ABR_CIRCULAR_BUFFER_ENTRY* objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                                     const abr_uint64_t* byteRangeOffset,
                                                                     const abr_uint64_t* byteRangeLength,
#endif
                                                                     enum ABR_DOWNLOAD_STATUS previousStatus) {

    ABR_DOWNLOAD_STATUS result = previousStatus;

    if (memcmp(objectURI, "http", 4) == 0) {
        // Use proxy to resolve download request.
#ifdef ABR_BYTE_RANGE_SUPPORTED
        result = DoAbrDownloadCyclicObject(downloadHandle, objectURI, objectData, byteRangeOffset, byteRangeLength);
#else
        result = DoAbrDownloadCyclicObject(downloadHandle, objectURI, objectData);
#endif
    } else if (memcmp(objectURI, "file://", 7) == 0) {
        result = DoAbrLoadFileCyclicObject(downloadHandle, objectURI + 7, objectData);
    } else {
        result = DoAbrLoadFileCyclicObject(downloadHandle, objectURI, objectData);
    }

    return ABR_DOWNLOAD_STATUS(result);
}

ComponentTestsDownloadCyclicObject::~ComponentTestsDownloadCyclicObject() { 
    LOG_MESSAGE(__FUNCTION__);
}

}

// -----------------------------DownloadRewriterProxy-----------------------------

DownloadRewriterProxy::DownloadRewriterProxy(UrlRewriterInterface& rewriter) : m_rewriter(rewriter) {}

enum ABR_DOWNLOAD_STATUS DownloadRewriterProxy::execute(ABR_HTTP_HANDLE downloadHandle,
                                                        const char* const objectURI,
                                                        ABR_CIRCULAR_BUFFER_ENTRY* objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                        const abr_uint64_t* byteRangeOffset,
                                                        const abr_uint64_t* byteRangeLength,
#endif
                                                        enum ABR_DOWNLOAD_STATUS previousStatus) {

    ABR_DOWNLOAD_STATUS result = previousStatus;
    if(result == ABR_DOWNLOAD_COMPLETE) {
        result = ABR_DOWNLOAD_MALFORMED_URI;

        porting::string newUrl = m_rewriter.getRewriteUrl(objectURI);
            
        if (memcmp(newUrl.c_str(), "http", 4) == 0) {
            // Use proxy to resolve download request.
#ifdef ABR_BYTE_RANGE_SUPPORTED
            result = DoAbrDownloadCyclicObject(downloadHandle, newUrl.c_str(), objectData, byteRangeOffset, byteRangeLength);
#else
            result = DoAbrDownloadCyclicObject(downloadHandle, newUrl.c_str(), objectData);
#endif
        } else if (memcmp(newUrl.c_str(), "file://", 7) == 0) {
            result = DoAbrLoadFileCyclicObject(downloadHandle, newUrl.c_str() + 7, objectData);
        } else {
            result = DoAbrLoadFileCyclicObject(downloadHandle, newUrl.c_str(), objectData);
        }
    }

    return ABR_DOWNLOAD_STATUS(result);
}

DownloadRewriterProxy::~DownloadRewriterProxy() { 
    LOG_MESSAGE(__FUNCTION__); 
}

// -----------------------------ComponentTestsDownloadObject-----------------------------


int ComponentTestsDownloadObject::execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {

    int result = ABR_DOWNLOAD_MALFORMED_URI;

    if (memcmp(objectURI, "http", 4) == 0) {
        // Use proxy to resolve download request.
        result = DoAbrDownloadObject(downloadHandle, objectURI, objectData, objectDataLength);
    } else if (memcmp(objectURI, "file://", 7) == 0) {
        result = DoAbrLoadFileObject(downloadHandle, objectURI + 7, objectData, objectDataLength);
    } else {
        result = DoAbrLoadFileObject(downloadHandle, objectURI, objectData, objectDataLength);
    }

    return result;
}

ComponentTestsDownloadObject::~ComponentTestsDownloadObject() { 
    LOG_MESSAGE(__FUNCTION__); 
}


// -----------------------------DownloadObjectRewriterProxy-----------------------------

DownloadObjectRewriterProxy::DownloadObjectRewriterProxy(UrlRewriterInterface &rewriter) : m_rewriter(rewriter) {}

int DownloadObjectRewriterProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char **objectData, unsigned long *objectDataLength, 
    enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE)
{
    int result = previousStatus;
    if(result == ABR_DOWNLOAD_COMPLETE) {
        result = ABR_DOWNLOAD_MALFORMED_URI;

        porting::string newUrl = m_rewriter.getRewriteUrl(objectURI);

        if (memcmp(newUrl.c_str(), "http", 4) == 0) {
            // Use proxy to resolve download request.
            result = DoAbrDownloadObject(downloadHandle, newUrl.c_str(), objectData, objectDataLength);
        } else if (memcmp(newUrl.c_str(), "file://", 7) == 0) {
            result = DoAbrLoadFileObject(downloadHandle, newUrl.c_str() + 7, objectData, objectDataLength);
        } else {
            result = DoAbrLoadFileObject(downloadHandle, newUrl.c_str(), objectData, objectDataLength);
        }
    }

    return result;
}

DownloadObjectRewriterProxy::~DownloadObjectRewriterProxy() { 
    LOG_MESSAGE(__FUNCTION__); 
}

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
// -----------------------------ResponseHeaderProxy-----------------------------

ResponseHeaderProxy::ResponseHeaderProxy(UrlRedirectionHeaderInterface &redirection) : m_redirection(redirection) {}

int ResponseHeaderProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char **responseValue, 
        ABR_HEADER_PARSE_STATUS previousStatus = ABR_HEADER_PARSING_NOT_SUPPORTED)
{
    if(strcmp("Location", responseHeader) == 0) {
        const char* newLocation = m_redirection.getLocationHeader();
        if(newLocation != NULL) {
            if(responseValue != NULL) {
                *responseValue = newLocation;
            }
            return ABR_HEADER_PRESENT;
        } else {
            return ABR_HEADER_MISSING;
        }
    } else {
        return previousStatus;
    }
}

ResponseHeaderProxy::~ResponseHeaderProxy() {}
#endif
// -----------------------------DownloadObjectRedirectorProxy-----------------------------


DownloadObjectRedirectorProxy::DownloadObjectRedirectorProxy(UrlRedirectionHeaderInterface &header) : m_header(header) {}

int DownloadObjectRedirectorProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char **objectData, unsigned long *objectDataLength, 
    enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) 
{
    if(m_header.setLastDownloadLocation(objectURI)) {
        return ABR_DOWNLOAD_REDIRECTED;
    } else {
        return previousStatus;
    }
}

DownloadObjectRedirectorProxy::~DownloadObjectRedirectorProxy() {}


// -----------------------------DownloadRedirectorProxy-----------------------------


DownloadRedirectorProxy::DownloadRedirectorProxy(UrlRedirectionHeaderInterface &header) : m_header(header) {}

enum ABR_DOWNLOAD_STATUS DownloadRedirectorProxy::execute(ABR_HTTP_HANDLE downloadHandle,
                                                          const char* const objectURI,
                                                          ABR_CIRCULAR_BUFFER_ENTRY *objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                                          const abr_uint64_t* byteRangeOffset,
                                                          const abr_uint64_t* byteRangeLength,
#endif
                                                          enum ABR_DOWNLOAD_STATUS previousStatus) {
    if(m_header.setLastDownloadLocation(objectURI)) {
        return ABR_DOWNLOAD_REDIRECTED;
    } else {
        return previousStatus;
    }
}

DownloadRedirectorProxy::~DownloadRedirectorProxy() {}


#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
// -----------------------------ComponentTestsResponseHeader-----------------------------

int ComponentTestsResponseHeader::execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char **responseValue, ABR_HEADER_PARSE_STATUS previousStatus = ABR_HEADER_PARSING_NOT_SUPPORTED) {

    return DoAbrGetResponseHeader(downloadHandle, responseHeader, responseValue);
}

ComponentTestsResponseHeader::~ComponentTestsResponseHeader() { 
    LOG_MESSAGE(__FUNCTION__); 
}
#endif

// -----------------------------ComponentTestsContinueDownloadCyclicObject-----------------------------

enum ABR_DOWNLOAD_STATUS ComponentTestsContinueDownloadCyclicObject::execute (ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize, enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
    return DoAbrContinueDownloadCyclicObject(downloadHandle, timeoutMs, maximumTransferAmount, objectData, objectSize);
}

// -----------------------------ComponentTestsFreeCyclicObjectData-----------------------------

void ComponentTestsFreeCyclicObjectData::execute (ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
    DoAbrFreeCyclicObjectData(session, objectData);
}




}
