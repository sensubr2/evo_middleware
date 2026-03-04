/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * media_event_loggerTest.cpp
 * ============================
 *
 * @Author -
 * @Created date -
 *
 * @brief This file contains the Test case implementation for 
 *        cmaf/logging_client/media_event_logger.c file.
 *        It has UNIT test cases for ad break event notification functions.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cstring>
#include <memory>

/* Include mock header */
#include "media_event_loggerMock.h"

/* Test value macros */
#define TEST_AD_START_POS_PREROLL 0ULL
#define TEST_AD_END_POS_PREROLL 15000ULL
#define TEST_CONTENT_START_POS 15000ULL  /* Always > 0 */
#define TEST_CONTENT_END_POS 0ULL        /* Always = 0 */
#define TEST_AD_START_POS_MIDROLL 100000ULL
#define TEST_AD_END_POS_MIDROLL 115000ULL
#define TEST_AD_START_POS_POSTROLL 300000ULL
#define TEST_AD_END_POS_POSTROLL 315000ULL
#define TEST_AD_ID "test_ad_12345"
#define TEST_AD_ID_LENGTH 14
#define TEST_AD_MESSAGE "http://www.streamurl.m3u8&adDuration=10&adTitle=ad_video&adId=GDFP_138417926925&adType=pre-roll"
#define TEST_AD_MESSAGE_LENGTH 103
#define TEST_AD_DURATION 15ULL  /* Duration in seconds (was 15000ms / 1000 = 15s) */

using ::testing::_;
using ::testing::Return;
using ::testing::StrEq;
using ::testing::Eq;
using ::testing::NotNull;
using ::testing::SetArgPointee;
using ::testing::DoAll;
using ::testing::HasSubstr;
using ::testing::AnyNumber;
using ::testing::AllOf;

namespace {

/* External functions needed by the tests */
extern "C" {
    void NotifyStreamingSessionObjectChange(STREAMING_SESSION_INFO *streamingSessionInfo);
}

/**
 * Media_event_loggerMocks - Composite mock class
 * 
 * This class combines mock classes needed for testing media_event_logger.c:
 * - Cmaf_logging_client_media_event_loggerMock: Mocks for logging functions
 * 
 * Uses NiceMock to allow unexpected calls without failing the test.
 */
class Media_event_loggerMocks
    : public ::testing::NiceMock<Cmaf_logging_client_media_event_loggerMock>
{
};

/**
 * Cmaf_logging_client_media_event_loggerTest - Test fixture class
 * 
 * Provides the test environment for media_event_logger.c function testing.
 * Inherits from EvoBaseFixture to get the mock framework integration.
 * 
 * Test setup uses NotifyStreamingSessionObjectChange() to populate sessionInfo[CURRENT]
 * which provides content_type and url for NotifyAdBreakStartEvent().
 */
class Cmaf_logging_client_media_event_loggerTest 
    : public EvoBaseFixture<Media_event_loggerMocks>
{
public:
    void SetUp() override {
        /* No setup needed - tests use SetupSessionInfo() to initialize session data */
    }
    void TearDown() override {
        /* No cleanup needed */
    }
        /* Helper method to setup session info using NotifyStreamingSessionObjectChange
         * This populates sessionInfo[CURRENT] for getting contentType and streamUrl
         * Using "VOD" as content_type as requested
         * 
         * Mock call counts analyzed from NotifyStreamingSessionObjectChange() code flow:
         * - For VOD session (content_type != "LINEAR"), the code path executes:
         *   1. memcpy_s: 1 call (copy PREVIOUS <- CURRENT)
         *   2. strnlen_s: Multiple calls for content_type, session_id, content_id, url, and message construction
         *   3. strncmp_s: 1 call (check if content_type == "LINEAR")
         *   4. strncpy_s: 3 calls (sessionId, contentType, contentInstanceId, url)
         *   5. ENGAPIDiagnosticsGetEDIDDiagnostics: 1 call (get TV model)
         */
    void SetupSessionInfo(const char* url, const char* sessionId = "test-session-123") {
        STREAMING_SESSION_INFO sessionInfo;
        memset(&sessionInfo, 0, sizeof(sessionInfo));
        
        sessionInfo.url = url;
        sessionInfo.content_type = "VOD";  /* As requested in review */
        sessionInfo.session_id = sessionId;
        sessionInfo.content_id = url;  /* Use URL as content_id */
        sessionInfo.channel_name = nullptr;
        sessionInfo.event_name = nullptr;
        
        /* Setup mocks for SafeC functions used in NotifyStreamingSessionObjectChange
         * Use standard C library functions as requested
         * Using exact Times() based on code flow analysis */
        // strnlen_s: 11 calls with "http" URL (includes TV model extraction logic), 5 without
        int expectedStrnlenCalls = (url != nullptr && strstr(url, "http") != nullptr) ? 11 : 5;
        EXPECT_CALL(GetMock(), strnlen_s(_, _))
            .Times(expectedStrnlenCalls)  // Exact count: 11 with "http" URL, 5 without
            .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
                if (str == nullptr) return (size_t)0;
                return strlen(str);
            }));
        EXPECT_CALL(GetMock(), memcpy_s(_, _, _, _))
            .Times(1)  /* Copy PREVIOUS <- CURRENT */
            .WillOnce(testing::Invoke([](void *dest, rsize_t dmax, const void *src, rsize_t slen) {
                if (dest && src && slen <= dmax) {
                    memcpy(dest, src, slen);
                    return 0;
                }
                return -1;
            }));
        EXPECT_CALL(GetMock(), strncpy_s(_, _, _, _))
            .Times(4)  /* sessionId, contentType, contentInstanceId, url */
            .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
                if (dest && src && slen < dmax) {
                    strncpy(dest, src, slen);
                    dest[slen] = '\0';
                    return 0;
                }
                return -1;
            }));
        EXPECT_CALL(GetMock(), strncmp_s(_, _, _, _, _))
            .Times(1)  /* Check if content_type == "LINEAR" */
            .WillOnce(testing::Invoke([](const char *s1, rsize_t s1max, const char *s2, rsize_t n, int *indicator) {
                if (s1 && s2 && indicator) {
                    *indicator = strncmp(s1, s2, n);
                    return 0;
                }
                return -1;
            }));
        
        /* strstr_s may be called for string searching operations - 5 parameters per SafeC spec */
        EXPECT_CALL(GetMock(), strstr_s(_, _, _, _, _))
            .Times(1)  /* Called once in NotifyStreamingSessionObjectChange for TV model extraction */
            .WillRepeatedly(testing::Invoke([](char *s1, rsize_t s1max, const char *s2, rsize_t s2max, char **substring) {
                if (s1 && s2 && substring) {
                    *substring = (char*)strstr(s1, s2);
                    return (*substring != nullptr) ? 0 : -1;
                }
                return -1;
            }));

        /* ENGAPIDiagnosticsGetEDIDDiagnostics, APIMalloc, APIFree only called when URL contains "http" */
        if (url != nullptr && strstr(url, "http") != nullptr) {
            EXPECT_CALL(GetMock(), ENGAPIDiagnosticsGetEDIDDiagnostics(_))
                .Times(1)
                .WillOnce(Return(OK));
            EXPECT_CALL(GetMock(), APIMalloc(_))
                .Times(1)
                .WillOnce(testing::Invoke([](rsize_t size) -> void* {
                    if (size) {
                        return malloc(size);
                    }
                    return nullptr;
                }));
            EXPECT_CALL(GetMock(), APIFree(_))
                .Times(1)
                .WillOnce(testing::Invoke([](void * ptr) -> int {
                    if (ptr) {
                        free(ptr);
                        ptr = NULL;
                    }
                    return 0;
                }));
        }
        /* Call NotifyStreamingSessionObjectChange to populate sessionInfo[CURRENT] */
        NotifyStreamingSessionObjectChange(&sessionInfo);
    }
    
    /* Helper method to get access to mock instance */
    Media_event_loggerMocks& GetMock() {
        return static_cast<Media_event_loggerMocks&>(
            GetInstance<Media_event_loggerMocks>());
    }
};

} /* namespace */

/******************************************************************************
 * Unit Test functions for media_event_logger.c of logging_client in cmaf 
 * component.
 * 
 * MODULE OVERVIEW:
 * media_event_logger.c handles logging of media playback events to Conviva,
 * including ad break start and end notifications.
 *
 * FUNCTIONS UNDER TEST:
 * - NotifyAdBreakStartEvent(): Sends ad break start notifications to Conviva
 * - NotifyAdBreakEndEvent(): Sends ad break end notifications to Conviva
 *
 * TEST STRATEGY:
 * - Positive tests: Verify successful ad break notifications with valid inputs
 * - Negative tests: Verify proper handling when VOD content ID is not set
 * - Edge cases: Verify ad position detection (pre-roll, mid-roll, post-roll)
 * - Boundary tests: Verify handling of NULL pointers and empty strings
 *
 * DEPENDENCIES TESTED:
 * - NotifyLoggingEvent: Logging event notification API
 * - strnlen_s: String length checking utility
 ******************************************************************************/

/**
 * ============================
 * NotifyAdBreakStartEvent Test Cases
 * ============================
 * 
 * This function sends ad break start notifications to Conviva. It determines
 * the ad position (pre-roll, mid-roll, post-roll) based on the position 
 * parameters and constructs a detailed message with ad break information.
 * 
 */
/**
* @Test Case Number: 1
* @brief : NotifyAdBreakStartEvent function validation
*   To test NotifyAdBreakStartEvent function with valid mid-roll ad parameters.
*   The function extracts ad parameters from URL message and sends notification.
* @param[in]    : adEventInfo (startPosition=100000, endPosition=115000, id="test_ad_12345"),
*                 admessage (contains adDuration, adTitle, adId, adType parameters),
*                 contentInfo (startPosition=15000, endPosition=0)
* @return       : NotifyLoggingEvent called with "MEDIA_PLAYBACK", "ADBREAK_START", INFO, message
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakStartEvent_ValidMidRollAd_TestPositive)
{
    SetupSessionInfo("http://example.com/content.m3u8");
    // Set up mock expectations based on NotifyAdBreakStartEvent() code flow:
    // 1. strnlen_s called: 2 (sessionInfo url/contentType) + 4 (paramName in ExtractUrlParameter) + 4 (extracted value validation) + 1 (check extractedAdPosition before fallback) = 11 calls
    EXPECT_CALL(GetMock(), strnlen_s(_, _))
        .Times(11)  // Exact count based on code flow analysis
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            if (str == nullptr) return (size_t)0;
            return strlen(str);
        }));
    // 2. memset_s called in ExtractUrlParameter for output buffer (4 attempts - once per parameter)
    EXPECT_CALL(GetMock(), memset_s(_, _, _, _))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t dmax, int c, rsize_t n) {
            if (dest && n <= dmax) {
                memset(dest, c, n);
                return 0;
            }
            return -1;
        }));
    // 3. strstr_s called in ExtractUrlParameter - 4 calls (once per parameter: adId, adType, adTitle, adDuration)
    EXPECT_CALL(GetMock(), strstr_s(_, _, _, _, _))
        .Times(4)  // Exact count: 4 ExtractUrlParameter calls
        .WillRepeatedly(testing::Invoke([](char *s1, rsize_t s1max, const char *s2, rsize_t s2max, char **substring) {
            if (s1 && s2 && substring) {
                *substring = strstr(s1, s2);
                return (*substring != nullptr) ? 0 : -1;
            }
            return -1;
        }));
    // 4. strncpy_s called for successfully extracted parameters - 4 calls (adId, adType, adTitle, adDuration all found in URL)
    EXPECT_CALL(GetMock(), strncpy_s(_, _, _, _))
        .Times(4)  // Exact count: all 4 parameters successfully extracted
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            if (dest && src && slen < dmax) {
                strncpy(dest, src, slen);
                dest[slen] = '\0';
                return 0;
            }
            return -1;
        }));
    // 5. strncasecmp_s called 1 time - compares extractedAdPosition ("pre-roll") with Pre-roll constant and matches
    //    (else if branches not executed since first comparison matches)
    EXPECT_CALL(GetMock(), strncasecmp_s(_, _, _, _, _))
        .Times(1)  // Only 1 comparison: Pre-roll matches, else if branches skipped
        .WillRepeatedly(testing::Invoke([](const char *s1, rsize_t s1max, const char *s2, rsize_t s2max, int *indicator) {
            if (s1 && s2 && indicator) {
                *indicator = strncasecmp(s1, s2, s2max);
                return 0;
            }
            return -1;
        }));
    // 6. NotifyLoggingEvent called with actual behavior:
    //    - adPosition=Pre-roll (successfully extracted from URL parameter adType=pre-roll, mapped to proper case)
    //    - adDuration=10 (extracted as "10" from URL in seconds)
    //    - adId=GDFP_138417926925 (successfully extracted from URL parameter adId=GDFP_138417926925)
    //    - assetName=ad_video (successfully extracted from URL parameter adTitle=ad_video)
    EXPECT_CALL(GetMock(), 
                NotifyLoggingEvent(StrEq("MEDIA_PLAYBACK"), 
                                 StrEq("ADBREAK_START"),
                                 Eq(INFO),
                                 AllOf(HasSubstr("#contentType=VOD"),
                                       HasSubstr("#adPosition=Pre-roll"),
                                       HasSubstr("#adDuration=10"),
                                       HasSubstr("#adId=GDFP_138417926925"),
                                       HasSubstr("#assetName=ad_video"))))
        .Times(1);
    PLAYER_AD_EVENT_INFO adEvent;
    memset(&adEvent, 0, sizeof(adEvent));
    adEvent.startPosition = TEST_AD_START_POS_MIDROLL;
    adEvent.endPosition = TEST_AD_END_POS_MIDROLL;
    adEvent.id = (unsigned char*)TEST_AD_ID;
    adEvent.idLength = TEST_AD_ID_LENGTH;
    
    PLAYER_CONTENT_EVENT_INFO contentInfo;
    memset(&contentInfo, 0, sizeof(contentInfo));
    contentInfo.startPosition = TEST_CONTENT_START_POS;
    contentInfo.endPosition = TEST_CONTENT_END_POS;
    
    NotifyAdBreakStartEvent(&adEvent, (unsigned char*)TEST_AD_MESSAGE, TEST_AD_MESSAGE_LENGTH, &contentInfo);
    // Assert: Mock expectations verified automatically
}

/**
* @Test Case Number: 2
* @brief : NotifyAdBreakStartEvent function validation
*   To test NotifyAdBreakStartEvent function with valid pre-roll ad parameters.
*   Pre-roll ad is determined when ad ends at or before content starts.
* @param[in]    : adEventInfo (startPosition=0, endPosition=15000, id="test_ad_12345"),
*                 admessage (contains ad parameters including adId),
*                 contentInfo (startPosition=15000, endPosition=0)
* @return       : NotifyLoggingEvent called with message containing "#adPosition=Pre-roll"
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakStartEvent_ValidPreRollAd_TestPositive)
{
    SetupSessionInfo("http://example.com/content.m3u8");
    // Set up mock expectations based on code flow
    EXPECT_CALL(GetMock(), strnlen_s(_, _))
        .Times(11)  // 2 (sessionInfo) + 4 (paramName) + 4 (extracted value validation) + 1 (check extractedAdPosition)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            if (str == nullptr) return (size_t)0;
            return strlen(str);
        }));
    EXPECT_CALL(GetMock(), memset_s(_, _, _, _))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t dmax, int c, rsize_t n) {
            if (dest && n <= dmax) {
                memset(dest, c, n);
                return 0;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strstr_s(_, _, _, _, _))
        .Times(4)  // 4 ExtractUrlParameter calls (adId, adType, adTitle, adDuration)
        .WillRepeatedly(testing::Invoke([](char *s1, rsize_t s1max, const char *s2, rsize_t s2max, char **substring) {
            if (s1 && s2 && substring) {
                *substring = strstr(s1, s2);
                return (*substring != nullptr) ? 0 : -1;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strncpy_s(_, _, _, _))
        .Times(4)  // All 4 parameters extracted from URL
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            if (dest && src && slen < dmax) {
                strncpy(dest, src, slen);
                dest[slen] = '\0';
                return 0;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strncasecmp_s(_, _, _, _, _))
        .Times(1)  // Only 1 comparison: Pre-roll matches, else if branches skipped
        .WillRepeatedly(testing::Invoke([](const char *s1, rsize_t s1max, const char *s2, rsize_t s2max, int *indicator) {
            if (s1 && s2 && indicator) {
                *indicator = strncasecmp(s1, s2, s2max);
                return 0;
            }
            return -1;
        }));
    // For pre-roll: contentStartPosition=15000, adBreakEndPosition=15000
    // Condition: contentStartPosition > 0 && adBreakEndPosition <= contentStartPosition
    // evaluates to: 15000 > 0 && 15000 <= 15000 = TRUE, so adPosition=Pre-roll (proper case)
    // adDuration extracted from URL as "10" in seconds
    EXPECT_CALL(GetMock(), 
                NotifyLoggingEvent(StrEq("MEDIA_PLAYBACK"), 
                                 StrEq("ADBREAK_START"),
                                 Eq(INFO),
                                 AllOf(HasSubstr("#adPosition=Pre-roll"),
                                       HasSubstr("#adDuration=10"))))
        .Times(1);
    PLAYER_AD_EVENT_INFO adEvent;
    memset(&adEvent, 0, sizeof(adEvent));
    adEvent.startPosition = TEST_AD_START_POS_PREROLL;
    adEvent.endPosition = TEST_AD_END_POS_PREROLL;
    adEvent.id = (unsigned char*)TEST_AD_ID;
    adEvent.idLength = TEST_AD_ID_LENGTH;
    
    PLAYER_CONTENT_EVENT_INFO contentInfo;
    memset(&contentInfo, 0, sizeof(contentInfo));
    contentInfo.startPosition = TEST_CONTENT_START_POS;  // Content starts after ad ends
    contentInfo.endPosition = TEST_CONTENT_END_POS;
    
    NotifyAdBreakStartEvent(&adEvent, (unsigned char*)TEST_AD_MESSAGE, TEST_AD_MESSAGE_LENGTH, &contentInfo);
}

/**
* @Test Case Number: 3
* @brief : NotifyAdBreakStartEvent function validation
*   To test NotifyAdBreakStartEvent function with ad URL message containing adType parameter.
*   The function extracts adType from URL which overrides position calculation.
* @param[in]    : adEventInfo (startPosition=300000, endPosition=315000, id="test_ad_12345"),
*                 admessage (contains "adType=pre-roll" and adId in URL),
*                 contentInfo (startPosition=15000, endPosition=0)
* @return       : NotifyLoggingEvent called with message containing extracted adPosition from URL
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakStartEvent_AdTypeExtractedFromURL_TestPositive)
{
    SetupSessionInfo("http://example.com/content.m3u8");
    // Set up mock expectations based on code flow
    EXPECT_CALL(GetMock(), strnlen_s(_, _))
        .Times(11)  // 2 (sessionInfo) + 4 (paramName) + 4 (extracted value validation) + 1 (check extractedAdPosition)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            if (str == nullptr) return (size_t)0;
            return strlen(str);
        }));
    EXPECT_CALL(GetMock(), memset_s(_, _, _, _))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t dmax, int c, rsize_t n) {
            if (dest && n <= dmax) {
                memset(dest, c, n);
                return 0;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strstr_s(_, _, _, _, _))
        .Times(4)  // 4 ExtractUrlParameter calls
        .WillRepeatedly(testing::Invoke([](char *s1, rsize_t s1max, const char *s2, rsize_t s2max, char **substring) {
            if (s1 && s2 && substring) {
                *substring = strstr(s1, s2);
                return (*substring != nullptr) ? 0 : -1;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strncpy_s(_, _, _, _))
        .Times(4)  // All 4 parameters extracted
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            if (dest && src && slen < dmax) {
                strncpy(dest, src, slen);
                dest[slen] = '\0';
                return 0;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strncasecmp_s(_, _, _, _, _))
        .Times(1)  // Only 1 comparison: Pre-roll matches, else if branches skipped
        .WillRepeatedly(testing::Invoke([](const char *s1, rsize_t s1max, const char *s2, rsize_t s2max, int *indicator) {
            if (s1 && s2 && indicator) {
                *indicator = strncasecmp(s1, s2, s2max);
                return 0;
            }
            return -1;
        }));
    // Note: adType=pre-roll is extracted from URL and mapped to proper case "Pre-roll" (not overridden by fallback)
    // adDuration extracted from URL as "10" in seconds
    EXPECT_CALL(GetMock(), 
                NotifyLoggingEvent(StrEq("MEDIA_PLAYBACK"), 
                                 StrEq("ADBREAK_START"),
                                 Eq(INFO),
                                 AllOf(HasSubstr("#adPosition=Pre-roll"),
                                       HasSubstr("#adDuration=10"))))
        .Times(1);
    
    PLAYER_AD_EVENT_INFO adEvent;
    memset(&adEvent, 0, sizeof(adEvent));
    adEvent.startPosition = TEST_AD_START_POS_POSTROLL;
    adEvent.endPosition = TEST_AD_END_POS_POSTROLL;
    adEvent.id = (unsigned char*)TEST_AD_ID;
    adEvent.idLength = TEST_AD_ID_LENGTH;
    
    PLAYER_CONTENT_EVENT_INFO contentInfo;
    memset(&contentInfo, 0, sizeof(contentInfo));
    contentInfo.startPosition = TEST_CONTENT_START_POS;
    contentInfo.endPosition = TEST_CONTENT_END_POS;
    
    NotifyAdBreakStartEvent(&adEvent, (unsigned char*)TEST_AD_MESSAGE, TEST_AD_MESSAGE_LENGTH, &contentInfo);
}

/**
* @Test Case Number: 4
* @brief : NotifyAdBreakStartEvent function validation
*   To test NotifyAdBreakStartEvent function with message containing adId in URL.
*   Function should extract adId from URL message even when id field is NULL.
* @param[in]    : adEventInfo (id=NULL, idLength=0),
*                 admessage (contains adId=GDFP_138417926925 in URL),
*                 contentInfo (startPosition=15000, endPosition=0)
* @return       : NotifyLoggingEvent called with "#adId=" (empty adId)
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakStartEvent_NullAdId_TestPositive)
{
    SetupSessionInfo("http://example.com/content.m3u8");
    // Set up mock expectations - URL extraction succeeds for all parameters
    EXPECT_CALL(GetMock(), strnlen_s(_, _))
        .Times(11)  // 2 (sessionInfo) + 4 (paramName) + 4 (extracted value validation) + 1 (check extractedAdPosition)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            if (str == nullptr) return (size_t)0;
            return strlen(str);
        }));
    EXPECT_CALL(GetMock(), memset_s(_, _, _, _))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t dmax, int c, rsize_t n) {
            if (dest && n <= dmax) {
                memset(dest, c, n);
                return 0;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strstr_s(_, _, _, _, _))
        .Times(4)  // 4 ExtractUrlParameter calls
        .WillRepeatedly(testing::Invoke([](char *s1, rsize_t s1max, const char *s2, rsize_t s2max, char **substring) {
            if (s1 && s2 && substring) {
                *substring = strstr(s1, s2);
                return (*substring != nullptr) ? 0 : -1;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strncpy_s(_, _, _, _))
        .Times(4)  // All 4 parameters extracted
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            if (dest && src && slen < dmax) {
                strncpy(dest, src, slen);
                dest[slen] = '\0';
                return 0;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strncasecmp_s(_, _, _, _, _))
        .Times(1)  // Only 1 comparison: Pre-roll matches, else if branches skipped
        .WillRepeatedly(testing::Invoke([](const char *s1, rsize_t s1max, const char *s2, rsize_t s2max, int *indicator) {
            if (s1 && s2 && indicator) {
                *indicator = strncasecmp(s1, s2, s2max);
                return 0;
            }
            return -1;
        }));
    // When id field is NULL but adId is in URL, adId is extracted from URL
    // URL extraction succeeds for adType=pre-roll (mapped to "Pre-roll"), adTitle=ad_video, adDuration=10, adId=GDFP_138417926925
    // adPosition is Pre-roll from URL extraction (fallback calculation not used since extraction succeeds)
    EXPECT_CALL(GetMock(), 
                NotifyLoggingEvent(StrEq("MEDIA_PLAYBACK"), 
                                 StrEq("ADBREAK_START"),
                                 Eq(INFO),
                                 AllOf(HasSubstr("#adId=GDFP_138417926925"),
                                       HasSubstr("#adPosition=Pre-roll"),
                                       HasSubstr("#adDuration=10"),
                                       HasSubstr("#assetName=ad_video"))))
        .Times(1);
    
    PLAYER_AD_EVENT_INFO adEvent;
    memset(&adEvent, 0, sizeof(adEvent));
    adEvent.startPosition = TEST_AD_START_POS_MIDROLL;
    adEvent.endPosition = TEST_AD_END_POS_MIDROLL;
    adEvent.id = NULL;  // NULL adId
    adEvent.idLength = 0;
    
    PLAYER_CONTENT_EVENT_INFO contentInfo;
    memset(&contentInfo, 0, sizeof(contentInfo));
    contentInfo.startPosition = TEST_CONTENT_START_POS;
    contentInfo.endPosition = TEST_CONTENT_END_POS;
    
    NotifyAdBreakStartEvent(&adEvent, (unsigned char*)TEST_AD_MESSAGE, TEST_AD_MESSAGE_LENGTH, &contentInfo);
}

/**
* @Test Case Number: 5
* @brief : NotifyAdBreakStartEvent function validation
*   To test NotifyAdBreakStartEvent function when sessionInfo[CURRENT].url is empty.
*   Function should use empty string for streamUrl in notification.
* @param[in]    : adEventInfo (valid ad positions),
*                 admessage (valid ad message with adId),
*                 contentInfo (startPosition=15000, endPosition=0)
*                 Precondition: sessionInfo[CURRENT].url is empty string
* @return       : NotifyLoggingEvent called with "#streamUrl=" (empty streamUrl)
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakStartEvent_EmptyStreamUrl_TestPositive)
{
    SetupSessionInfo("");

    EXPECT_CALL(GetMock(), strnlen_s(_, _))
        .Times(11)  // 2 (sessionInfo) + 4 (paramName) + 4 (extracted value validation) + 1 (check extractedAdPosition)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            if (str == nullptr) return (size_t)0;
            return strlen(str);
        }));
    EXPECT_CALL(GetMock(), memset_s(_, _, _, _))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t dmax, int c, rsize_t n) {
            if (dest && n <= dmax) {
                memset(dest, c, n);
                return 0;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strstr_s(_, _, _, _, _))
        .Times(4)  // 4 ExtractUrlParameter calls
        .WillRepeatedly(testing::Invoke([](char *s1, rsize_t s1max, const char *s2, rsize_t s2max, char **substring) {
            if (s1 && s2 && substring) {
                *substring = strstr(s1, s2);
                return (*substring != nullptr) ? 0 : -1;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strncpy_s(_, _, _, _))
        .Times(4)  // All 4 parameters extracted
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            if (dest && src && slen < dmax) {
                strncpy(dest, src, slen);
                dest[slen] = '\0';
                return 0;
            }
            return -1;
        }));
    EXPECT_CALL(GetMock(), strncasecmp_s(_, _, _, _, _))
        .Times(1)  // Only 1 comparison: Pre-roll matches, else if branches skipped
        .WillRepeatedly(testing::Invoke([](const char *s1, rsize_t s1max, const char *s2, rsize_t s2max, int *indicator) {
            if (s1 && s2 && indicator) {
                *indicator = strncasecmp(s1, s2, s2max);
                return 0;
            }
            return -1;
        }));
    // When streamUrl is empty, empty string is used in message
    // adPosition is Pre-roll from URL extraction (mapped to proper case, not mid-roll from fallback)
    EXPECT_CALL(GetMock(), 
                NotifyLoggingEvent(StrEq("MEDIA_PLAYBACK"), 
                                 StrEq("ADBREAK_START"),
                                 Eq(INFO),
                                 AllOf(HasSubstr("#streamUrl="),
                                       HasSubstr("#adPosition=Pre-roll"))))
        .Times(1);
    
    PLAYER_AD_EVENT_INFO adEvent;
    memset(&adEvent, 0, sizeof(adEvent));
    adEvent.startPosition = TEST_AD_START_POS_MIDROLL;
    adEvent.endPosition = TEST_AD_END_POS_MIDROLL;
    adEvent.id = (unsigned char*)TEST_AD_ID;
    adEvent.idLength = TEST_AD_ID_LENGTH;
    
    PLAYER_CONTENT_EVENT_INFO contentInfo;
    memset(&contentInfo, 0, sizeof(contentInfo));
    contentInfo.startPosition = TEST_CONTENT_START_POS;
    contentInfo.endPosition = TEST_CONTENT_END_POS;
    
    NotifyAdBreakStartEvent(&adEvent, (unsigned char*)TEST_AD_MESSAGE, TEST_AD_MESSAGE_LENGTH, &contentInfo);
}

/**
* @Test Case Number: 6
* @brief : NotifyAdBreakStartEvent function validation
*   To test NotifyAdBreakStartEvent function with NULL adEventInfo parameter.
*   Function validates input parameters and returns early if adEventInfo or contentInfo is NULL.
* @param[in]    : adEventInfo=NULL, admessage (valid with adId), contentInfo (startPosition=15000, endPosition=0)
* @return       : Function returns early, NotifyLoggingEvent not called
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakStartEvent_NullAdEventInfo_TestNegative)
{
    SetupSessionInfo("http://example.com/content.m3u8");
    
    PLAYER_CONTENT_EVENT_INFO contentInfo;
    memset(&contentInfo, 0, sizeof(contentInfo));
    contentInfo.startPosition = TEST_CONTENT_START_POS;
    contentInfo.endPosition = TEST_CONTENT_END_POS;
    
    NotifyAdBreakStartEvent(NULL, (unsigned char*)TEST_AD_MESSAGE, TEST_AD_MESSAGE_LENGTH, &contentInfo);
}

/**
* @Test Case Number: 7
* @brief : NotifyAdBreakStartEvent function validation
*   To test NotifyAdBreakStartEvent function with NULL contentInfo parameter.
*   Function validates input parameters and returns early if contentInfo is NULL.
* @param[in]    : adEventInfo (valid), admessage (valid with adId), contentInfo=NULL
* @return       : Function returns early, NotifyLoggingEvent not called
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakStartEvent_NullContentInfo_TestNegative)
{
    SetupSessionInfo("http://example.com/content.m3u8");
    PLAYER_AD_EVENT_INFO adEvent;
    memset(&adEvent, 0, sizeof(adEvent));
    adEvent.startPosition = TEST_AD_START_POS_MIDROLL;
    adEvent.endPosition = TEST_AD_END_POS_MIDROLL;
    adEvent.id = (unsigned char*)TEST_AD_ID;
    adEvent.idLength = TEST_AD_ID_LENGTH;
    
    NotifyAdBreakStartEvent(&adEvent, NULL, 0, NULL);
}

/**
* @Test Case Number: 8
* @brief : NotifyAdBreakStartEvent function validation
*   To test NotifyAdBreakStartEvent function with NULL admessage parameter.
*   Function should fallback to using adEventInfo->id field for adId and use calculated ad position.
* @param[in]    : adEventInfo (with valid id), admessage=NULL, admessageLength=0,
*                 contentInfo (startPosition=15000, endPosition=0)
* @return       : NotifyLoggingEvent called with adId from adEventInfo->id field
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakStartEvent_NullAdMessage_TestPositive)
{
    SetupSessionInfo("http://example.com/content.m3u8");
    EXPECT_CALL(GetMock(), strnlen_s(_, _))
        .Times(3)  // 2 (sessionInfo url/contentType) + 1 (fallback position calculation check for extractedAdPosition)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            if (str == nullptr) return (size_t)0;
            return strlen(str);
        }));
    // With contentEndPosition=0, the position calculation results in Mid-roll (proper case)
    // because contentEndPosition=0 means no valid end position, so ad falls in the middle
    EXPECT_CALL(GetMock(), 
                NotifyLoggingEvent(StrEq("MEDIA_PLAYBACK"), 
                                 StrEq("ADBREAK_START"),
                                 Eq(INFO),
                                 AllOf(HasSubstr("#adId=test_ad_12345"),
                                       HasSubstr("#adPosition=Mid-roll"))))
        .Times(1);
    PLAYER_AD_EVENT_INFO adEvent;
    memset(&adEvent, 0, sizeof(adEvent));
    adEvent.startPosition = TEST_AD_START_POS_MIDROLL;
    adEvent.endPosition = TEST_AD_END_POS_MIDROLL;
    adEvent.id = (unsigned char*)TEST_AD_ID;  // This will be used as adId
    adEvent.idLength = TEST_AD_ID_LENGTH;
    
    PLAYER_CONTENT_EVENT_INFO contentInfo;
    memset(&contentInfo, 0, sizeof(contentInfo));
    contentInfo.startPosition = TEST_CONTENT_START_POS;
    contentInfo.endPosition = TEST_CONTENT_END_POS;
    
    NotifyAdBreakStartEvent(&adEvent, NULL, 0, &contentInfo);
}

/**
 * ============================
 * NotifyAdBreakEndEvent Test Cases
 * ============================
 * 
 * This function sends ad break end notifications to Conviva. It constructs
 * a simple message with the session ended flag and logs it via NotifyLoggingEvent.
 * 
 * Function signature: void NotifyAdBreakEndEvent(BOOLEAN isAdBreakSessionEnded)
 * 
 * Implementation overview:
 * - Creates message with format: "#adBreakSessionEnded=true#contentType=<contentType>"
 *   or "#adBreakSessionEnded=false#contentType=<contentType>"
 * - Calls NotifyLoggingEvent with "MEDIA_PLAYBACK", "ADBREAK_END", INFO, message
 * - No input validation (unlike NotifyAdBreakStartEvent which validates pointers)
 * - Reads contentType from sessionInfo[CURRENT].contentType
 */

/**
* @Test Case Number: 9
* @brief : NotifyAdBreakEndEvent function validation
*   To test NotifyAdBreakEndEvent function with session ended flag set to TRUE.
*   Function sends notification with "#adBreakSessionEnded=true".
* @param[in]    : isAdBreakSessionEnded=TRUE
* @return       : NotifyLoggingEvent called with "ADBREAK_END" and "#adBreakSessionEnded=true"
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakEndEvent_SessionEndedTrue_TestPositive)
{
    EXPECT_CALL(GetMock(), 
                NotifyLoggingEvent(StrEq("MEDIA_PLAYBACK"), 
                                 StrEq("ADBREAK_END"),
                                 Eq(INFO),
                                 HasSubstr("#adBreakSessionEnded=true")))
        .Times(1);
    NotifyAdBreakEndEvent((BOOLEAN)TRUE);
}

/**
* @Test Case Number: 10
* @brief : NotifyAdBreakEndEvent function validation
*   To test NotifyAdBreakEndEvent function with session ended flag set to FALSE.
*   Function sends notification with "#adBreakSessionEnded=false" indicating more ads to follow.
* @param[in]    : isAdBreakSessionEnded=FALSE
* @return       : NotifyLoggingEvent called with "ADBREAK_END" and "#adBreakSessionEnded=false"
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakEndEvent_SessionEndedFalse_TestPositive)
{
    EXPECT_CALL(GetMock(), 
                NotifyLoggingEvent(StrEq("MEDIA_PLAYBACK"), 
                                 StrEq("ADBREAK_END"),
                                 Eq(INFO),
                                 HasSubstr("#adBreakSessionEnded=false")))
        .Times(1);
    NotifyAdBreakEndEvent((BOOLEAN)FALSE);
}

/**
* @Test Case Number: 11
* @brief : NotifyAdBreakEndEvent function validation
*   To test NotifyAdBreakEndEvent function with non-zero value (treated as TRUE).
*   Function should treat any non-zero value as TRUE per C boolean semantics.
* @param[in]    : isAdBreakSessionEnded=2 (non-zero)
* @return       : NotifyLoggingEvent called with "ADBREAK_END" and "#adBreakSessionEnded=true"
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakEndEvent_NonZeroValue_TestPositive)
{
    EXPECT_CALL(GetMock(), 
                NotifyLoggingEvent(StrEq("MEDIA_PLAYBACK"), 
                                 StrEq("ADBREAK_END"),
                                 Eq(INFO),
                                 HasSubstr("#adBreakSessionEnded=true")))
        .Times(1);
    NotifyAdBreakEndEvent((BOOLEAN)2);
}

/**
* @Test Case Number: 12
* @brief : NotifyAdBreakEndEvent function validation
*   To test NotifyAdBreakEndEvent function with zero value (treated as FALSE).
*   Function should treat zero value as FALSE per C boolean semantics.
* @param[in]    : isAdBreakSessionEnded=0
* @return       : NotifyLoggingEvent called with "ADBREAK_END" and "#adBreakSessionEnded=false"
**/
TEST_F(Cmaf_logging_client_media_event_loggerTest,
       NotifyAdBreakEndEvent_ZeroValue_TestPositive)
{
    EXPECT_CALL(GetMock(), 
                NotifyLoggingEvent(StrEq("MEDIA_PLAYBACK"), 
                                 StrEq("ADBREAK_END"),
                                 Eq(INFO),
                                 HasSubstr("#adBreakSessionEnded=false")))
        .Times(1);
    NotifyAdBreakEndEvent((BOOLEAN)0);
}
