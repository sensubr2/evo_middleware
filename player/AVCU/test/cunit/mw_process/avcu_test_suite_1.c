#include "avcu_test_common.h"
#include "avcu_test_suites.h"
#include "avcu_test_utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <CUnit.h>
#include "diag.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemutil_sync.h"
#include "system_stream_types.h"
#include "avcu_config.h"
#include "avcu_cdm_common.h"
#include "avcu_test_common.h"
#include "avcu_test_common_cdm.h"
#include "avcu_cdm_test_server_api.h"

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int avcuTestSuiteInit_1(void);
static int avcuTestSuiteCleanup_1(void);

static void avcuTest1_0(void);
static void avcuTest1_1(void);
static void avcuTest1_2(void);
static void avcuTest1_2_1(void);
static void avcuTest1_3(void);
static void avcuTest1_4(void);
static void avcuTest1_5(void);

static void avcuTest1_10(void);
static void avcuTest1_12(void);
static void sessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event);

void avcuTest_AVCU_API_SessionSendSamples(uint32_t sessionHandle,
                                          uint32_t numSamples,
                                          uint32_t requestId,
                                          int delay);

extern void avcuTest0_99(void);
uint32_t *gUserData = (uint32_t *) 0xAABBCCDD;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuTestSuiteTestsArray_1[] = {

        { "[1.0] AVCU Session Create negative tests", avcuTest1_0 },
        { "[1.1] AVCU Context Create negative tests", avcuTest1_1 },
        { "[1.2] Create AVCU Session", avcuTest1_2 },
        { "[1.2.1] Create AVCU Download Session", avcuTest1_2_1 },
        { "[1.3] Buffering Scenarios", avcuTest1_3 },
        { "[1.4] Session/context create/destroy sequence validation", avcuTest1_4 },
        { "[1.5] Check APIs not required for Frame Injection don't have side-effects", avcuTest1_5 },
        { "[1.10] Test Download Parameter bag", avcuTest1_10 },
        { "[1.12] Test AVCU download context create/destroy", avcuTest1_12 },
        { "[0.99] avcu term test process", avcuTest0_99}
};

/* Some arbitrary frame sizes of Video and Audio frames */
#define VID_1   (2048U)
#define VID_2   (4096U)
#define VID_3   (8192U)
#ifdef AVCU_METADATA_USE_V2
#define VID_4   (16384U)
#endif
#define AUD_1   ( 512U)
#define AUD_2   ( 256U)

#define AUDIO_STREAM_ID  (5U)
#define VIDEO_STREAM_ID  (9U)

#define INITIAL_TIME_POS  (123456U)

typedef struct AVCU_TEST_BUF_DATA_Tag
{
    uint8_t numFrames;
    uint32_t frame[10];
} AVCU_TEST_BUF_DATA;

static const AVCU_TEST_BUF_DATA avcuTestBufferDataArray[] = {
        {  6,  {VID_1, VID_2, VID_1, VID_2, VID_1, VID_2,     0,     0,     0,     0 }},
        {  3,  {VID_2, AUD_1, VID_3,     0,     0,     0,     0,     0,     0,     0 }},
        { 10,  {VID_1, AUD_1, VID_1, VID_1, VID_1, AUD_1, VID_1, VID_1, VID_1, VID_2 }},
        { 10,  {VID_3, AUD_2, VID_3, VID_2, VID_2, AUD_1, VID_3, VID_2, VID_1, VID_2 }},
        { 10,  {VID_3, AUD_2, VID_3, VID_1, VID_2, AUD_2, VID_1, VID_2, VID_1, VID_2 }},
        {  1,  {VID_3,     0,     0,     0,     0,     0,     0,     0,     0,     0 }},
#ifdef AVCU_METADATA_USE_V2
        { 10,  {VID_4, AUD_2, VID_4, VID_4, VID_4, AUD_1, VID_3, VID_2, VID_1, VID_2 }},
#endif
        /* End of Test data */
        {  0,  {    0,     0,     0,     0,     0,     0,     0,     0,     0,     0 }}};

static uint32_t avcuTestBufferDataArrayIdx = 0U;

static uint8_t *avcuShmBaseAddr = NULL;

static bool     avcuTestBufferOutstanding = false;

/* Extern the global config structure to enable tests to overwrite key config entries */
extern AVCU_CONFIG_MANAGER g_avcu_cfg_mgr;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifdef AVCU_METADATA_USE_V2

static AVCU_TEST_EXPECTED_SAMPLE avcuExpectedBuffer;

static uint32_t avcuRand(uint32_t limit)
{
    uint32_t divisor = RAND_MAX/(limit+1U);
    uint32_t retval = 0U;

    do
    {
        retval = rand() / divisor;
    } while (retval > limit);

    return retval;
}

bool avcuGenerateSubsampleTable(AVCU_TEST_SUBSAMPLE_INFO *pSubsampleInfo, uint32_t sampleLength)
{
  bool bSuccess = false;
  uint32_t i = 0U;
  uint32_t sum = 0U;
  uint32_t counter = 0U;

  DIAG_DECLARE_FUNCTION("avcuGenerateSubsampleTable");

  if(pSubsampleInfo == NULL)
  {
     DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Invalid params"));
  }
  else
  {
      /* Seed for randomness */
      srand((unsigned int) time(NULL));

      for(i = 0U; i < AVCU_TEST_MAX_SS_LENGTH ; ++i)
      {
          pSubsampleInfo->subsampleInfo[i] = avcuRand(sampleLength/AVCU_TEST_DIVISOR);
          ++ counter;
          sum += pSubsampleInfo->subsampleInfo[i];

          if(sum >= sampleLength)
          {
              if(counter % 2 == 0)
              {
                  if((i + 2) <= AVCU_TEST_MAX_SS_LENGTH)
                  {
                      bSuccess = true;

                      pSubsampleInfo->subsampleInfo[i + 1] = 0U;
                      pSubsampleInfo->subsampleInfo[i + 2] = 0U;
                      counter += 2U;
                  }
              }
              else
              {
                  if((i + 3) <= AVCU_TEST_MAX_SS_LENGTH)
                  {
                      bSuccess = true;

                      pSubsampleInfo->subsampleInfo[i + 1] = 0U;
                      pSubsampleInfo->subsampleInfo[i + 2] = 0U;
                      pSubsampleInfo->subsampleInfo[i + 3] = 0U;
                      counter += 3U;
                  }
              }

              if(bSuccess)
              {
                  sum -= pSubsampleInfo->subsampleInfo[i];
                  pSubsampleInfo->subsampleInfo[i] = (sampleLength - sum);
                  sum += (sampleLength - sum);
              }

              break;
          }
      }

      AVCU_CHECK_TRUE(sum == sampleLength);

      if(bSuccess)
      {
          pSubsampleInfo->subsampleInfoLength = (counter * AVCU_TEST_WORD_SIZE);
      }
      else
      {
          pSubsampleInfo->subsampleInfoLength = 0U;
      }
  }

E_EXIT:

  return bSuccess;
}

void get_word(uint8_t *addr, uint32_t offset, uint32_t *length)
{
   uint32_t idx = 0;
   uint32_t temp_offset = 0;
   uint32_t value = 0;
   uint8_t temp_value[AVCU_TEST_WORD_SIZE] = {};

   for(idx = 0; idx < AVCU_TEST_WORD_SIZE; ++idx)
   {
      temp_offset = idx + offset;
      temp_value[idx] = *(addr + temp_offset);
      value |= (temp_value[idx] << (idx * 8)) & (0xFF << (idx * 8));
   }

   *length = value;
}

#ifdef AVCU_TEST_WRITE_TO_FILE
int avcuTestWriteExpectedFrame(FILE *fp, uint8_t *data, uint32_t length, bool isEncrypted )
{
    int status = -1;
    size_t bytes_written = 0U;
    uint8_t *temp_buf = NULL;
    uint32_t i = 0U;

    DIAG_DECLARE_FUNCTION("avcuTestWriteExpectedFrame");

    if(data == NULL || fp == NULL)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Invalid param"));
    }
    else if(fseek(fp, 0U, SEEK_END) != 0)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("fseek failed with %d", errno));
    }
    else if((temp_buf = (uint8_t *) malloc(length)) == NULL)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("malloc failed for temp buf"));
    }
    else
    {
        if(isEncrypted)
        {
            for(i = 0; i < length; ++i)
            {
                *(temp_buf + i) = ~(*data++);
            }
        }
        else
        {
            memcpy(temp_buf, data, length);
        }

        if((bytes_written = fwrite(temp_buf, 1U, length, fp)) != length)
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("fwrite Failed with %d ", errno));
        }
        else
        {
            status = 0;
        }
    }

    if(temp_buf)
    {
        free(temp_buf);
    }

    return status;
}

bool avcuTestCompareFrames(FILE *fp, uint8_t *data, uint32_t length, uint32_t file_offset)
{
   bool bSuccess = false;
   uint8_t *expectedData = NULL;
   size_t bytes_read = 0U;

   DIAG_DECLARE_FUNCTION("avcuTestCompareFrames");

   if(data == NULL || fp == NULL )
   {
       DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Invalid param"));
   }
   else if((expectedData = (uint8_t *) malloc(length)) == NULL)
   {
       DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("malloc failed for expectedData"));
   }
   else if(fseek(fp, file_offset, SEEK_SET) != 0)
   {
       DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("fseek failed with %d", errno));
   }
   else if((bytes_read = fread(expectedData, 1U, length, fp)) != length)
   {
       DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("fread Failed with %d ", errno));
   }
   else if(memcmp(data, expectedData, length) != 0)
   {
       DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("memcmp Failed with %d ", errno));
   }
   else
   {
       DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Received frame equals expected one @ %#x, length %u ", data, length));
       bSuccess = true;
   }

   if(expectedData)
   {
       free(expectedData);
   }

   return bSuccess;
}

#endif /* AVCU_TEST_WRITE_TO_FILE */

void avcuTestPrintBuf(uint8_t *buf, uint32_t size)
{
   uint32_t i = 0;

   DIAG_DECLARE_FUNCTION("avcuTestPrintBuf");

   for(i = 0; i < size; ++ i)
   {
      if(((i+1) % 16) == 0)
      {
         DIAG_LOG_INFO(AVCU_TEST_LoggingId, (" %x @ %p\n", buf[i], &buf[i]));
      }
      else
      {
         DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("%x @ %p \n", buf[i], &buf[i]));
      }
   }

   DIAG_LOG_INFO(AVCU_TEST_LoggingId,("\n"));
}

void avcuTestBufferData_populateEncDecSample(FILE *fp, uint8_t *pSample, AVCU_TEST_SUBSAMPLE_INFO *pSubsampleInfo, uint32_t sampleLength)
{
    uint32_t idx = 0U;
    uint32_t subsampleLengthClear = 0U;
    uint32_t subsampleLengthEncrypted = 0U;
    uint32_t offset = 0U;
    uint32_t bytes_per_loop = 0U;
    uint32_t element_size = 0U;

    DIAG_DECLARE_FUNCTION("avcuTestBufferData_populateEncDecSample");

    if(pSample == NULL || pSubsampleInfo == NULL)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Invalid params"));
    }
    else
    {
        bytes_per_loop = (AVCU_TEST_NUM_OF_WORDS_TO_FETCH * AVCU_TEST_WORD_SIZE);
        element_size = pSubsampleInfo->subsampleInfoLength/bytes_per_loop;

        for(idx = 0U; idx < element_size; ++idx)
        {
            get_word((uint8_t *)pSubsampleInfo->subsampleInfo, (idx *bytes_per_loop), &subsampleLengthClear);
            get_word((uint8_t *)pSubsampleInfo->subsampleInfo, ((idx *bytes_per_loop) + AVCU_TEST_WORD_SIZE), &subsampleLengthEncrypted);

            /* End of sample */
            if(subsampleLengthClear == 0U && subsampleLengthEncrypted == 0U)
            {
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("End of Sample"));
            }
            /* Only encrypted subsample */
            else if(subsampleLengthClear == 0)
            {
                memset(pSample + offset, 'E', subsampleLengthEncrypted);
#ifdef AVCU_TEST_WRITE_TO_FILE
                if(avcuTestWriteExpectedFrame(fp, pSample + offset, subsampleLengthEncrypted, true) != 0)
                {
                    DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("avcuTestWriteExpectedFrame failed "));
                }
#endif
                offset += subsampleLengthEncrypted;
            }
            /* Both clear and encrypted subsample */
            else
            {
                memset(pSample + offset, 'C', subsampleLengthClear);
#ifdef AVCU_TEST_WRITE_TO_FILE
                if(avcuTestWriteExpectedFrame(fp, pSample + offset, subsampleLengthClear, false) != 0)
                {
                    DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("avcuTestWriteExpectedFrame failed "));
                }
#endif
                offset += subsampleLengthClear;

                memset(pSample + offset, 'E', subsampleLengthEncrypted);
#ifdef AVCU_TEST_WRITE_TO_FILE
                if(avcuTestWriteExpectedFrame(fp, pSample + offset, subsampleLengthEncrypted, true) != 0)
                {
                    DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("avcuTestWriteExpectedFrame failed "));
                }
#endif
                offset += subsampleLengthEncrypted;
            }
        }

        CU_ASSERT_EQUAL(offset, sampleLength);
    }
}


static void avcuTestCdm_KeyRun_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen)
{
    DIAG_DECLARE_FUNCTION("avcuTestCdm_KeyRun_CB");

    DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("avcuSvrTestCdm_KeyRun_CB(): CdmDecrypterHandle: 0x%x, eventType: %d, licenseRequestData: 0x%x (%.10s), %d",
        cdmDecrypterHandle, eventType, licenseRequestData, licenseRequestData, licenseRequestLen) );

    CU_ASSERT_EQUAL(gUserData,userData);
}

static void avcuTestCdm_KeyUpdate_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen)
{
    DIAG_DECLARE_FUNCTION("avcuTestCdm_KeyUpdate_CB");

    DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("CdmDecrypterHandle: 0x%x, eventType: %d, licenseRequestData: 0x%x (%.10s), %d",
        cdmDecrypterHandle, eventType, licenseRequestData, licenseRequestData, licenseRequestLen) );

    CU_ASSERT_EQUAL(gUserData,userData);
}

void avcuTestBufferData_populateMetaDataSample(uint8_t *pMetadata, AVCU_TEST_SUBSAMPLE_INFO *pSubsampleInfo, uint32_t *len)
{
    uint32_t    position = 0U;

    DIAG_DECLARE_FUNCTION("avcuTestBufferData_populateMetaDataSample");

    if(pMetadata == NULL || pSubsampleInfo == NULL)
    {
       DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Invalid params"));
    }
    else
    {
        memset(pMetadata, 0U, AVCU_CDM_TEST_KEY_ID_2_LEN);
        memcpy(pMetadata, AVCU_CDM_TEST_KEY_ID_2, AVCU_CDM_TEST_KEY_ID_2_LEN);
        position += AVCU_CDM_TEST_KEY_ID_2_LEN;

        memset(pMetadata + position, 'I', AVCU_TEST_IV_LEN);
        position += AVCU_TEST_IV_LEN;

        DIAG_LOG_INFO(AVCU_TEST_LoggingId, (" WRITE - Sample Info @ %#x length %u", pMetadata + position, pSubsampleInfo->subsampleInfoLength));
        memcpy(pMetadata + position, (uint8_t *) pSubsampleInfo->subsampleInfo, pSubsampleInfo->subsampleInfoLength);
        /*avcuTestPrintBuf(pMetadata + position, pSubsampleInfo->subsampleInfoLength);*/
        *len = position + pSubsampleInfo->subsampleInfoLength;
    }
}

#endif /* AVCU_METADATA_USE_V2 */

#ifdef AVCU_METADATA_USE_V2
static void avcuTestBufferData_populateMetadata (uint8_t *pMetadata, AVCU_TEST_SUBSAMPLE_INFO *pSubsampleInfo, uint32_t sampleOffset, uint32_t len, bool isVideo)
#else
static void avcuTestBufferData_populateMetadata (uint8_t *pMetadata, uint32_t sampleOffset, uint32_t len, bool isVideo)
#endif
{
    uint32_t *pMetadata_LONG = NULL;
    static uint32_t time_pos = INITIAL_TIME_POS;

    DIAG_DECLARE_FUNCTION("avcuTestBufferData_populateMetadata");

    if(pMetadata == NULL)
    {
       DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Invalid params"));
    }
    else
    {
        pMetadata_LONG = (uint32_t *)pMetadata;

        /* Write Metadata Data */
        *pMetadata_LONG++ = sampleOffset;
        *pMetadata_LONG++ = len;
        *pMetadata_LONG++ = time_pos++;
        *pMetadata_LONG++ = 0U;
        *pMetadata_LONG++ = isVideo ? VIDEO_STREAM_ID : AUDIO_STREAM_ID;
        *pMetadata_LONG++ = isVideo ? SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC : SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS; /* stream_type */
        *pMetadata_LONG++ = isVideo ? 0 : 50; /* sample_duration */
        *pMetadata_LONG++ = 0U; /* language */
        *pMetadata_LONG++ = 0U; /* extra_data_size */
        pMetadata_LONG += 8; /* extra_data[32] */

        if (isVideo)
        {
            *pMetadata_LONG++ = 1920U; /* width */
            *pMetadata_LONG++ = 1080U; /* height */
        }
        else
        {
            *pMetadata_LONG++ = 44100U; /* sample_rate */
            *pMetadata_LONG++ = 2U;     /* channels_num */
        }

#ifdef AVCU_METADATA_USE_V2

        if(pSubsampleInfo)
        {
            *pMetadata_LONG++ = sampleOffset + len; /* Offset to the location of the Key Id */
            *pMetadata_LONG++ = AVCU_CDM_TEST_KEY_ID_2_LEN; /* Length of Key Id */
            *pMetadata_LONG++ = sampleOffset + len + AVCU_CDM_TEST_KEY_ID_2_LEN; /* Offset to the location of the initialization vector */
            *pMetadata_LONG++ = AVCU_TEST_IV_LEN; /* Length of initialization vector */
            *pMetadata_LONG++ = sampleOffset + len + AVCU_CDM_TEST_KEY_ID_2_LEN + AVCU_TEST_IV_LEN; /* Offset to the location of the sub sample info table */
            *pMetadata_LONG++ = pSubsampleInfo->subsampleInfoLength; /* Length of sub-sample Info table */
        }
        else
        {
            *pMetadata_LONG++ = 0U;
            *pMetadata_LONG++ = 0U;
            *pMetadata_LONG++ = 0U;
            *pMetadata_LONG++ = 0U;
            *pMetadata_LONG++ = 0U;
            *pMetadata_LONG++ = 0U;
        }
#endif
    }
}

#ifdef AVCU_METADATA_USE_V2
static void avcuTestBufferData_populateSample (FILE *fp, uint8_t *pSample, AVCU_TEST_SUBSAMPLE_INFO *pSubsampleInfo, uint32_t len, bool isVideo, uint32_t *pExtraSampleLength)
#else
static void avcuTestBufferData_populateSample (uint8_t *pSample, uint32_t len, bool isVideo)
#endif
{
    DIAG_DECLARE_FUNCTION("avcuTestBufferData_populateSample");

#ifndef AVCU_METADATA_USE_V2
    if (isVideo == true)
    {
        memset (pSample, 'V', len);
    }
    else
    {
        memset (pSample, 'A', len);
    }
#else

    if(pSubsampleInfo)
    {
        avcuTestBufferData_populateEncDecSample(fp, pSample, pSubsampleInfo, len);

        avcuTestBufferData_populateMetaDataSample(pSample + len, pSubsampleInfo, pExtraSampleLength);
    }
    else
    {
        if(isVideo == true)
        {
            memset (pSample, 'T', len);
        }
        else
        {
            memset (pSample, 'S', len);
        }

#ifdef AVCU_TEST_WRITE_TO_FILE
        if(avcuTestWriteExpectedFrame(fp, pSample, len, false) != 0)
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("avcuTestWriteExpectedFrame failed "));
        }
        else
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Successfully written %u of data from %#x into file ", len, pSample));
        }
#endif

        *pExtraSampleLength = 0U;
    }

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("avcuTestBufferData_populateMetaDataSample invoked len =%d extraSampleLength=%d\n", len, *pExtraSampleLength));

#endif

}

static uint32_t  avcuTestBufferData_populateNextShmBuffer (uint32_t numSamples,
                                                           uint32_t sampleSegmentOffset,
                                                           uint32_t sampleSegmentLength,
                                                           uint32_t metadataSegmentOffset,
                                                           uint32_t metadataEntryLength)
{
    uint8_t numFrames;
    uint32_t len;
    uint32_t idx;
    uint32_t sampleOffset = 0U;
    uint8_t *pSample = NULL;
    uint8_t *pMetadata = NULL;
#ifdef AVCU_TEST_WRITE_TO_FILE
    AVCU_TEST_SUBSAMPLE_INFO subsampleInfo = {};
    uint32_t extraSampleLength = 0U;
    size_t file_pos = 0U;
#endif

    DIAG_DECLARE_FUNCTION("avcuTestBufferData_populateNextShmBuffer");

    numFrames = avcuTestBufferDataArray[avcuTestBufferDataArrayIdx].numFrames;
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("CREATE %d frames in buffer", numFrames));

    if (numFrames != 0U)
    {
        /* Set initial pointers */
        pSample = avcuShmBaseAddr + sampleSegmentOffset;
        pMetadata = avcuShmBaseAddr + metadataSegmentOffset;

        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("pSample @ %#x pMetadata %#x", pSample, pMetadata));

#ifdef AVCU_TEST_WRITE_TO_FILE
        if((avcuExpectedBuffer.fp = fopen(AVCU_TEST_EXPECTED_STREAM_FILE_1, "a+b")) == NULL)
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, (" Failed to open test expected buffer file"));
        }
        else
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, (" Successfully opened '%s' for writing", AVCU_TEST_EXPECTED_STREAM_FILE_1));
        }
#endif
        /* Loop through the test data */
        for (idx = 0U; idx < numFrames; idx++)
        {
            len = avcuTestBufferDataArray[avcuTestBufferDataArrayIdx].frame[idx];

#ifdef AVCU_METADATA_USE_V2
            memset(&subsampleInfo, 0U, sizeof(AVCU_TEST_SUBSAMPLE_INFO));

            if(!avcuGenerateSubsampleTable(&subsampleInfo, len))
            {
               DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("avcuGenerateSubsampleTable Failed"));
               numFrames = 0U;
               break;
            }
#endif
            switch (avcuTestBufferDataArray[avcuTestBufferDataArrayIdx].frame[idx])
            {
            case AUD_1:
            case AUD_2:
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Audio Frame: Length %d  [S:%p, M:%p]", len, pSample, pMetadata));

                /* Write the metadata */
#ifdef AVCU_METADATA_USE_V2
                avcuTestBufferData_populateMetadata (pMetadata, &subsampleInfo, (sampleOffset + sampleSegmentOffset), len, false);
#else
                avcuTestBufferData_populateMetadata (pMetadata, (sampleOffset + sampleSegmentOffset), len, false);
#endif
                pMetadata += metadataEntryLength;

                /* Write the sample */
#ifdef AVCU_METADATA_USE_V2
                avcuTestBufferData_populateSample (avcuExpectedBuffer.fp, pSample, &subsampleInfo, len, false, &extraSampleLength);
                sampleOffset += len + extraSampleLength;
                pSample += len + extraSampleLength;
#else
                avcuTestBufferData_populateSample (pSample, len, false);
                sampleOffset += len;
                pSample += len;
#endif
                break;
            case VID_1:
            case VID_2:
            case VID_3:
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Video Frame: Length %d  [S:%p, M:%p]", len, pSample, pMetadata));

                /* Write the metadata */
#ifdef AVCU_METADATA_USE_V2
                avcuTestBufferData_populateMetadata (pMetadata, &subsampleInfo, (sampleOffset + sampleSegmentOffset), len, true);
#else
                avcuTestBufferData_populateMetadata (pMetadata, (sampleOffset + sampleSegmentOffset), len, true);
#endif
                pMetadata += metadataEntryLength;

                /* Write the sample */
#ifdef AVCU_METADATA_USE_V2
                avcuTestBufferData_populateSample (avcuExpectedBuffer.fp, pSample, &subsampleInfo, len, true, &extraSampleLength);
                sampleOffset += len + extraSampleLength;
                pSample += len + extraSampleLength;
#else
                avcuTestBufferData_populateSample (pSample, len, true);
                sampleOffset += len;
                pSample += len;
#endif
                break;
#ifdef AVCU_METADATA_USE_V2
            case VID_4:
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Video Frame: Length %d  [S:%p, M:%p]", len, pSample, pMetadata));

                avcuTestBufferData_populateMetadata (pMetadata, NULL, (sampleOffset + sampleSegmentOffset), len, true);
                pMetadata += metadataEntryLength;

                avcuTestBufferData_populateSample (avcuExpectedBuffer.fp, pSample, NULL, len, true, &extraSampleLength);
                sampleOffset += len + extraSampleLength;
                pSample += len + extraSampleLength;

                break;
#endif                
            default:
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Nothing: Length %d  [S:%p, M:%p]", len, pSample, pMetadata));
                break;
            }
        }

#ifdef AVCU_TEST_WRITE_TO_FILE
        if((file_pos = ftell(avcuExpectedBuffer.fp)) == -1)
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("ftell failed with %d", errno));
        }
        else
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Expected stream file size %u", file_pos));
        }

        /* Close the expected sample file */
        if(avcuExpectedBuffer.fp)
        {
            (void)fclose(avcuExpectedBuffer.fp);
        }
#endif

        avcuTestBufferDataArrayIdx++;
    }

    return numFrames;
}

/******************************************************************************
 * Thread decoupler for avcuTest_AVCU_API_SessionSendSamples
 *****************************************************************************/
typedef struct STR_MOCK_AVCU_API_SESSION_CB_FUNC
{
    uint32_t sessionHandle;
    uint32_t numSamples;
    uint32_t requestId;
    int delay;
} T_AVCU_TEST_AVCU_API_SessionSendSamples;

static void* avcuTest_AVCU_API_SessionSendSamples_Decoupled(void *args)
{
    T_AVCU_TEST_AVCU_API_SessionSendSamples *params = (T_AVCU_TEST_AVCU_API_SessionSendSamples*)args;

   /* usleep(params->delay); */

    /* The buffer has been returned - the next could now be processed */
    avcuTestBufferOutstanding = false;

    (void) AVCU_API_SessionSendSamples (params->sessionHandle,
                                        params->numSamples,
                                        params->requestId,
                                        AVCU_API_STREAM_STATUS_OK);
    free( params );

    return NULL;
}

void avcuTest_AVCU_API_SessionSendSamples(uint32_t sessionHandle,
                                          uint32_t numSamples,
                                          uint32_t requestId,
                                          int delay)
{
    int rv = -1;
    pthread_t new_thread;
    T_AVCU_TEST_AVCU_API_SessionSendSamples *resp_obj = NULL;

    resp_obj = malloc(sizeof(T_AVCU_TEST_AVCU_API_SessionSendSamples));
    if (resp_obj != NULL)
    {
        resp_obj->sessionHandle = sessionHandle;
        resp_obj->numSamples = numSamples;
        resp_obj->requestId = requestId;
        resp_obj->delay = delay;
        rv = pthread_create(&new_thread,
                NULL,
                avcuTest_AVCU_API_SessionSendSamples_Decoupled,
                (void*)resp_obj);
        if (rv != 0)
        {
            free(resp_obj);
        }
        else
        {
            pthread_detach(new_thread);
        }
    }
}


/*===========================================================================*/

static void sessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event)
{
    uint32_t numSamples;

    DIAG_DECLARE_FUNCTION("sessionCb");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
    DIAG_LOG_PARAMS(AVCU_TEST_LoggingId, ("sessionHandle=%d event=%d", event.eventType));

    switch (event.eventType)
    {
    case AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES:
        {
            /* Only one buffer should be sent at a time to the client */
            AVCU_CHECK_TRUE(avcuTestBufferOutstanding == false);
            avcuTestBufferOutstanding = true;

            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Event:\n"));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  formatVersion           = %d\n", event.payload.requestSamples.formatVersion));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  requestId               = %d\n", event.payload.requestSamples.requestId));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  numSamples              = %d\n", event.payload.requestSamples.numSamples));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    sampleSegmentOffset   = %d\n", event.payload.requestSamples.payload.V1.sampleSegmentOffset));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    sampleSegmentLength   = %d\n", event.payload.requestSamples.payload.V1.sampleSegmentLength));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    metadataSegmentOffset = %d\n", event.payload.requestSamples.payload.V1.metadataSegmentOffset));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    metadataEntryLength   = %d\n", event.payload.requestSamples.payload.V1.metadataEntryLength));

            /* Populate SHM data buffer before sending the samples */
            numSamples = avcuTestBufferData_populateNextShmBuffer (event.payload.requestSamples.numSamples,
                                                                   event.payload.requestSamples.payload.V1.sampleSegmentOffset,
                                                                   event.payload.requestSamples.payload.V1.sampleSegmentLength,
                                                                   event.payload.requestSamples.payload.V1.metadataSegmentOffset,
                                                                   event.payload.requestSamples.payload.V1.metadataEntryLength);

            /* Send the event back with some samples */
            if (numSamples != 0U)
            {
                avcuTest_AVCU_API_SessionSendSamples (sessionHandle, numSamples, event.payload.requestSamples.requestId, 1000U);
            }
        }
        break;

    default:
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Unexpected Event=%d", event.eventType));
        break;
    }

E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

static void avcuTest_AvcuBufferTest (uint32_t numBuffers, uint32_t numSamples)
{
    AVCU_API_SESSION_CREATION_INFO sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    AVCU_API_CONTEXT_HANDLE contextHandle = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
    uint8_t url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    AVCU_API_PARAM_BAG avcu_param_bag;
    AVCU_API_STREAM_INFO* pStreamInfo;
    AVCU_API_FRAME frame;
    uint32_t idx = 0U;
    uint32_t arrayIdx = 0U;
    uint32_t numSamplesProcessed = 0U;
    uint32_t expectedTimePos = INITIAL_TIME_POS;
    uint32_t numStreams = 2U;
    SYSTEM_STATUS temp_stat;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

#ifdef AVCU_METADATA_USE_V2
#ifdef AVCU_TEST_WRITE_TO_FILE
    static size_t file_pos = 0U;
    FILE *fp = NULL;
#endif
    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle = 0U;
    AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle = 0U;
#endif

    DIAG_DECLARE_FUNCTION("avcuTest_AvcuBufferTest");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
    DIAG_LOG_INFO(AVCU_TEST_LoggingId,("Buffer Test: Num %d, Samples %d", numBuffers, numSamples));

    /* Override the configuration option to use a specifc number of buffers and samples for this iteration. */
    g_avcu_cfg_mgr.frame_injection_cm_num_buffers = numBuffers;
    g_avcu_cfg_mgr.frame_injection_cm_num_samples_per_buffer = numSamples;

    /* Create an AVCU session */
    AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &sessionInfo));

#ifdef AVCU_METADATA_USE_V2
    AVCU_TEST_TRY(AVCU_CDM_Test_API_CreateInstance(sessionInfo.sessionHandle, NULL, &cdmInstanceHandle));

    AVCU_TEST_TRY(AVCU_CDM_Test_API_CreateDecrypterInstance(cdmInstanceHandle,
                                                                (const uint8_t *) MEDIA_KEY_SYSTEM_CLEARKEY_NAME,
                                                                (const uint8_t *) AVCU_CDM_TEST_INITDATA_2,
                                                                AVCU_CDM_TEST_FIND_LEN(AVCU_CDM_TEST_INITDATA_2_LEN, (const char *) AVCU_CDM_TEST_INITDATA_2),
                                                                (const uint8_t *) AVCU_CDM_TEST_APPDATA_1,
                                                                AVCU_CDM_TEST_APPDATA_1_LEN,
                                                                &cdmDecrypterHandle ) );

    AVCU_TEST_TRY(AVCU_CDM_Test_API_GenerateKey(cdmDecrypterHandle,
                                                gUserData,
                                                avcuTestCdm_KeyRun_CB) );

    AVCU_TEST_TRY(AVCU_CDM_Test_API_MediaKeyUpdate(cdmDecrypterHandle,
                                                   gUserData,
                                                   avcuTestCdm_KeyUpdate_CB,
                                                   (const uint8_t *) AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_A_D,
                                                   AVCU_CDM_TEST_FIND_LEN(AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_A_D_LEN,(const char *)AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_A_D)) );

#endif /* AVCU_METADATA_USE_V2 */

    /* Output the session data */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("sessionInfo:\n"));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  hdl                   = %d", sessionInfo.sessionHandle));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  urlSysLocHdl          = %#x", sessionInfo.url));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  deviceInstance        = %#x", sessionInfo.deviceInstance));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  regiondId             = %d", sessionInfo.regionId));
    AVCU_TEST_TRY(SYSTEMLOCATOR_GetStringProperty(sessionInfo.url, SYSTEMLOCATOR_PROPID_S_URI, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH, url));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  url=%s", url));

    /* Save the base address of the SHM area */
    avcuShmBaseAddr = (uint8_t *)sessionInfo.deviceInstance;

    /* Create an AVCU context for this URL */
    AVCU_TEST_TRY(AVCU_API_InitParameterBag(&avcu_param_bag));
    AVCU_TEST_TRY(AVCU_API_CreateContext((const char *)url, &avcu_param_bag, &contextHandle));

    /* Call to Read the Stream Info for this context */
    AVCU_TEST_TRY(AVCU_API_ReadStreamInfo(contextHandle, &pStreamInfo));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("pStreamInfo:"));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  contextCaps             = %d", pStreamInfo->contextCaps));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  esNumber                = %d", pStreamInfo->esNumber));
    /* Sanity check that the above matches the expectation of the test data */
    AVCU_CHECK_TRUE(pStreamInfo->esNumber == 2U);

    for (idx =0U; idx < pStreamInfo->esNumber; idx++)
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  [%d]......................", idx));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    streamId              = %d", pStreamInfo->esArray[idx].streamId));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    streamType            = %d", pStreamInfo->esArray[idx].streamType));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    encodingType          = %d", pStreamInfo->esArray[idx].encodingType));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    language              = '%s'", pStreamInfo->esArray[idx].language));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    extraDataSize         = %d", pStreamInfo->esArray[idx].extraDataSize));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    frame_rate            = %f", pStreamInfo->esArray[idx].frame_rate));

        if (pStreamInfo->esArray[idx].streamType == AVCU_API_STREAM_TYPE_VIDEO)
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Video: width        = %d", pStreamInfo->esArray[idx].width));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Video: height       = %d", pStreamInfo->esArray[idx].height));

            /* Verify some of the video data */
            AVCU_CHECK_TRUE(pStreamInfo->esArray[idx].streamId == VIDEO_STREAM_ID);
            AVCU_CHECK_TRUE(pStreamInfo->esArray[idx].streamType == AVCU_API_STREAM_TYPE_VIDEO);
        }
        else
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Audio: sign         = %d", pStreamInfo->esArray[idx].sign));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Audio: endian       = %d", pStreamInfo->esArray[idx].endian));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Audio: sample_rate  = %d", pStreamInfo->esArray[idx].sample_rate));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Audio: channels_num = %d", pStreamInfo->esArray[idx].channels_num));

            /* Verify some of the audio data */
            AVCU_CHECK_TRUE(pStreamInfo->esArray[idx].streamId == AUDIO_STREAM_ID);
            AVCU_CHECK_TRUE(pStreamInfo->esArray[idx].streamType == AVCU_API_STREAM_TYPE_AUDIO);
        }
    }

    /* Get frames - Each frame from the structure should be returned in order */
    arrayIdx = 0U;
    while(avcuTestBufferDataArray[arrayIdx].numFrames != 0U)
    {
        for (idx = 0U; idx < avcuTestBufferDataArray[arrayIdx].numFrames; idx++)
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Expected Frame: %d",  avcuTestBufferDataArray[arrayIdx].frame[idx]));

            temp_stat = avcuTest_GetFrame(contextHandle, &frame);
            AVCU_TEST_TRY(temp_stat);

            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("frame:"));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  streamId                 = %d", frame.streamId));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  timePosition             = %d", frame.timePosition));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  is_timeposition_accurate = %d", frame.is_timeposition_accurate));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  pBuffer                  = %p", frame.pBuffer));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  bufferSize               = %d", frame.bufferSize));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    data                   = %c...", *((uint8_t *)(frame.pBuffer))));

            /* Sanity check the frame is ordered correctly and contains the expected data*/
            AVCU_CHECK_TRUE(frame.bufferSize == avcuTestBufferDataArray[arrayIdx].frame[idx]);
            AVCU_CHECK_TRUE(frame.timePosition == expectedTimePos);

            if ((avcuTestBufferDataArray[arrayIdx].frame[idx] == AUD_1) ||
                (avcuTestBufferDataArray[arrayIdx].frame[idx] == AUD_2))
            {
                /* Audio */
                AVCU_CHECK_TRUE(frame.streamId == AUDIO_STREAM_ID);
#ifdef AVCU_TEST_WRITE_TO_FILE
                /*DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("A: file_pos @ %u frame.pBuffer %#x frame.bufferSize %u ", file_pos, frame.pBuffer, frame.bufferSize));*/

                if((fp = fopen(AVCU_TEST_EXPECTED_STREAM_FILE_1, "rb")) == NULL)
                {
                    DIAG_LOG_ERROR(AVCU_TEST_LoggingId, (" Failed to open test expected buffer file with error %u ", errno));
                }
                else
                {
                    AVCU_CHECK_TRUE(avcuTestCompareFrames(fp, frame.pBuffer, frame.bufferSize, file_pos) == true);
                    file_pos += frame.bufferSize;
                }

                /* Close the expected sample file */
                if(fp)
                {
                    (void)fclose(fp);
                }

#else
                AVCU_CHECK_TRUE(*((uint8_t *)(frame.pBuffer)) == ('A'));
#endif
            }
            else
            {
                /* Video */
                AVCU_CHECK_TRUE(frame.streamId == VIDEO_STREAM_ID);
#ifdef AVCU_TEST_WRITE_TO_FILE
                /*DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("V: file_pos @ %u frame.pBuffer %#x frame.bufferSize %u ", file_pos, frame.pBuffer, frame.bufferSize));*/

                if((fp = fopen(AVCU_TEST_EXPECTED_STREAM_FILE_1, "rb")) == NULL)
                {
                    DIAG_LOG_ERROR(AVCU_TEST_LoggingId, (" Failed to open test expected buffer file with error %u ", errno));
                }
                else
                {
                    AVCU_CHECK_TRUE(avcuTestCompareFrames(fp, frame.pBuffer, frame.bufferSize, file_pos) == true);
                    file_pos += frame.bufferSize;
                }

                /* Close the expected sample file */
                if(fp)
                {
                    (void)fclose(fp);
                }

#else
                AVCU_CHECK_TRUE(*((uint8_t *)(frame.pBuffer)) == ('V'));
#endif
            }

            AVCU_TEST_TRY(AVCU_API_AdvanceFrame(contextHandle));

            /* Small delay - allows new data to be received */
            usleep(1000);

            expectedTimePos++;
            numSamplesProcessed++;
        }
        arrayIdx++;
    }

E_EXIT:

    /* Free Context and session */
    if(sessionInfo.url !=  SYSTEMLOCATOR_ILLEGAL_HANDLE)
    {
        temp_stat = SYSTEMLOCATOR_Delete(sessionInfo.url);
        if(!SYSTEM_STATUS_IS_OK(temp_stat))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("SYSTEMLOCATOR_Delete failed with status = 0x%x", temp_stat));
        }
    }
    if(contextHandle != AVCU_API_CONTEXT_HANDLE_ILLEGAL)
    {
        temp_stat = AVCU_API_DestroyContext(contextHandle);
        if(!SYSTEM_STATUS_IS_OK(temp_stat))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroyContext failed with status = 0x%x", temp_stat));
        }
    }

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        temp_stat = AVCU_API_DestroySession(sessionInfo.sessionHandle);
        if(!SYSTEM_STATUS_IS_OK(temp_stat))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroySession failed with status = 0x%x", temp_stat));
        }
    }
#ifdef AVCU_METADATA_USE_V2
    AVCU_TEST_TRY(AVCU_CDM_Test_API_MediaKeyClose(cdmDecrypterHandle));
    AVCU_TEST_TRY(AVCU_CDM_Test_API_MediaKeyRemove(cdmDecrypterHandle));
    AVCU_TEST_TRY(AVCU_CDM_Test_API_DestroyInstance(cdmInstanceHandle));
#endif

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}


/*===========================================================================*/
static void avcuTest1_0(void)
{
    AVCU_API_SESSION_CREATION_INFO sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    uint32_t numStreams = 2U;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    DIAG_DECLARE_FUNCTION("avcuTest1_0");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_UNDEF, sessionCb, numStreams, streamInfo, false, &sessionInfo));
    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_LAST, sessionCb, numStreams, streamInfo, false, &sessionInfo));
    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, NULL, numStreams, streamInfo, false, &sessionInfo));
    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_DOWNLOAD, NULL, 0, NULL, false, &sessionInfo));

E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}


/*===========================================================================*/
static void avcuTest1_1(void)
{
    AVCU_API_CONTEXT_HANDLE contextHandle;
    AVCU_API_PARAM_BAG avcu_param_bag;

    DIAG_DECLARE_FUNCTION("avcuTest1_1");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_TRY(AVCU_API_InitParameterBag(&avcu_param_bag));

    AVCU_TEST_FAILURE(AVCU_API_CreateContext("avcu://1000", &avcu_param_bag, &contextHandle));
    AVCU_TEST_FAILURE(AVCU_API_CreateContext("avcu://", &avcu_param_bag, &contextHandle));
    AVCU_TEST_FAILURE(AVCU_API_CreateContext("mse://a", &avcu_param_bag, &contextHandle));
    AVCU_TEST_FAILURE(AVCU_API_CreateContext("", &avcu_param_bag, &contextHandle));
    AVCU_TEST_FAILURE(AVCU_API_CreateContext("http://fred/foo/bar.mp4", &avcu_param_bag, &contextHandle));

    /* Check /NDS/test exists so that following 2 tests are meaningful */
    AVCU_TEST_TRY(AVCU_API_CreateContext("/NDS/test", &avcu_param_bag, &contextHandle));
    AVCU_TEST_TRY(AVCU_API_DestroyContext(contextHandle));

    AVCU_TEST_FAILURE(AVCU_API_CreateContext("/NDS/test", NULL, &contextHandle));
    AVCU_TEST_FAILURE(AVCU_API_CreateContext("/NDS/test", &avcu_param_bag, NULL));

E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

/*===========================================================================*/
static void avcuTest1_10(void)
{
    AVCU_API_PARAM_BAG avcu_param_bag;

    DIAG_DECLARE_FUNCTION("avcuTest1_10");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_TRY(AVCU_API_InitParameterBag(&avcu_param_bag));
    AVCU_TEST_FAILURE(AVCU_API_SetParameterBagDownloadDirectory(&avcu_param_bag, NULL ));
    AVCU_TEST_FAILURE(AVCU_API_SetParameterBagDownloadEventNotifyFunc(&avcu_param_bag, NULL ));
    AVCU_TEST_TRY(AVCU_API_SetParameterBagDownloadDirectory(&avcu_param_bag, "/tmp/download" ));

E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

/*===========================================================================*/
static void avcuTest1_12(void)
{
    AVCU_API_SESSION_CREATION_INFO  sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    SYSTEMLOCATOR_Handle            url_obj = SYSTEMOBJECT_HANDLE_INVALID;
    unsigned char                   *mpd_url="www.dummyserver.co.uk/myfile.mpd";
    uint8_t                         url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    SYSTEM_STATUS                   status;
    AVCU_API_CONTEXT_HANDLE         contextHandle;
    AVCU_API_PARAM_BAG              avcu_param_bag;

    DIAG_DECLARE_FUNCTION("avcuTest1_12");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_TRY(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI, SYSTEMLOCATOR_TYPE_URI_RESOURCE, &url_obj));
    AVCU_TEST_TRY(SYSTEMLOCATOR_SetStringProperty(url_obj, SYSTEMLOCATOR_PROPID_S_URI, mpd_url));
    sessionInfo.url = url_obj;

    AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_DOWNLOAD, NULL, 0, NULL, false, &sessionInfo));

    /* Output the session data */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("sessionInfo:\n"));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  hdl                   = %d", sessionInfo.sessionHandle));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  urlSysLocHdl          = %#x", sessionInfo.url));
    AVCU_TEST_TRY(SYSTEMLOCATOR_GetStringProperty(sessionInfo.url, SYSTEMLOCATOR_PROPID_S_URI, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH, url));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  url=%s", url));

    AVCU_TEST_TRY(AVCU_API_InitParameterBag(&avcu_param_bag));
    AVCU_TEST_TRY(AVCU_API_SetParameterBagDownloadDirectory(&avcu_param_bag, "/tmp/download" ));
    AVCU_TEST_TRY(AVCU_API_CreateContext((const char *)url, &avcu_param_bag, &contextHandle));

E_EXIT:
    /* Free Context and session */
    if(sessionInfo.url != SYSTEMLOCATOR_ILLEGAL_HANDLE)
    {
        status = SYSTEMLOCATOR_Delete(sessionInfo.url);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("SYSTEMLOCATOR_Delete failed with status = 0x%x", status));
        }
    }

    if(contextHandle != AVCU_API_CONTEXT_HANDLE_ILLEGAL)
    {
        status = AVCU_API_DestroyContext(contextHandle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroyContext failed with status = 0x%x", status));
        }
    }

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        status = AVCU_API_DestroySession(sessionInfo.sessionHandle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroySession failed with status = 0x%x", status));
        }
    }

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}


/*===========================================================================*/
static void avcuTest1_2(void)
{

    AVCU_API_SESSION_CREATION_INFO sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint8_t url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    AVCU_API_PARAM_BAG avcu_param_bag;
    uint32_t numStreams = 2U;
    SYSTEM_STATUS status;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    DIAG_DECLARE_FUNCTION("avcuTest1_2");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &sessionInfo));

    /* Output the session data */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("sessionInfo:\n"));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  hdl                   = %d", sessionInfo.sessionHandle));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  urlSysLocHdl          = %#x", sessionInfo.url));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  deviceInstance        = %#x", sessionInfo.deviceInstance));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  regiondId             = %d", sessionInfo.regionId));
    AVCU_TEST_TRY(SYSTEMLOCATOR_GetStringProperty(sessionInfo.url, SYSTEMLOCATOR_PROPID_S_URI, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH, url));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  url=%s", url));


    AVCU_TEST_TRY(AVCU_API_InitParameterBag(&avcu_param_bag));
    AVCU_TEST_TRY(AVCU_API_CreateContext((const char *)url, &avcu_param_bag, &contextHandle));

E_EXIT:
    /* Free Context and session */
    if(sessionInfo.url != SYSTEMLOCATOR_ILLEGAL_HANDLE)
    {
        status = SYSTEMLOCATOR_Delete(sessionInfo.url);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("SYSTEMLOCATOR_Delete failed with status = 0x%x", status));
        }
    }

    if(contextHandle != AVCU_API_CONTEXT_HANDLE_ILLEGAL)
    {
        status = AVCU_API_DestroyContext(contextHandle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroyContext failed with status = 0x%x", status));
        }
    }

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        status = AVCU_API_DestroySession(sessionInfo.sessionHandle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroySession failed with status = 0x%x", status));
        }
    }

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

/*===========================================================================*/
static void avcuTest1_2_1(void)
{
    AVCU_API_SESSION_CREATION_INFO  sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    SYSTEMLOCATOR_Handle            url_obj = SYSTEMOBJECT_HANDLE_INVALID;
    unsigned char                   *mpd_url="www.dummyserver.co.uk/myfile.mpd";
    uint8_t                         url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    SYSTEM_STATUS                   status;

    DIAG_DECLARE_FUNCTION("avcuTest1_2_1");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_TRY(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI, SYSTEMLOCATOR_TYPE_URI_RESOURCE, &url_obj));
    AVCU_TEST_TRY(SYSTEMLOCATOR_SetStringProperty(url_obj, SYSTEMLOCATOR_PROPID_S_URI, mpd_url));
    sessionInfo.url = url_obj;

    AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_DOWNLOAD, NULL, 0, NULL, false, &sessionInfo));

    /* Output the session data */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("sessionInfo:\n"));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  hdl                   = %d", sessionInfo.sessionHandle));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  urlSysLocHdl          = %#x", sessionInfo.url));
    AVCU_TEST_TRY(SYSTEMLOCATOR_GetStringProperty(sessionInfo.url, SYSTEMLOCATOR_PROPID_S_URI, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH, url));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  url=%s", url));

E_EXIT:
    /* Free Context and session */
    if(sessionInfo.url != SYSTEMLOCATOR_ILLEGAL_HANDLE)
    {
        status = SYSTEMLOCATOR_Delete(sessionInfo.url);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("SYSTEMLOCATOR_Delete failed with status = 0x%x", status));
        }
    }

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        status = AVCU_API_DestroySession(sessionInfo.sessionHandle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroySession failed with status = 0x%x", status));
        }
    }

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

/*===========================================================================*/
static void avcuTest1_3(void)
{
    DIAG_DECLARE_FUNCTION("avcuTest1_3");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    /* Run the test with (the default) 2 buffers, 10 samples per buffer */
    avcuTest_AvcuBufferTest (2U, 10U);

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

/*===========================================================================*/
static void avcuTest1_4(void)
{
    AVCU_API_SESSION_CREATION_INFO sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    AVCU_API_SESSION_CREATION_INFO sessionInfo2 = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint8_t url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    AVCU_API_PARAM_BAG avcu_param_bag;
    uint32_t numStreams = 2U;
    SYSTEM_STATUS status;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    DIAG_DECLARE_FUNCTION("avcuTest1_4");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &sessionInfo));

    AVCU_TEST_TRY(SYSTEMLOCATOR_GetStringProperty(sessionInfo.url, SYSTEMLOCATOR_PROPID_S_URI, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH, url));
    AVCU_TEST_TRY(AVCU_API_InitParameterBag(&avcu_param_bag));
    AVCU_TEST_TRY(AVCU_API_CreateContext((const char *)url, &avcu_param_bag, &contextHandle));
    AVCU_TEST_TRY(SYSTEMLOCATOR_Delete(sessionInfo.url));

    /* Can't destroy session before context */
    AVCU_TEST_FAILURE(AVCU_API_DestroySession(sessionInfo.sessionHandle));

    /* Can't create more than 1 concurrent session */
    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &sessionInfo2));

E_EXIT:
    /* Free Context and session */
    if(sessionInfo.url != SYSTEMLOCATOR_ILLEGAL_HANDLE)
    {
        status = SYSTEMLOCATOR_Delete(sessionInfo.url);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("SYSTEMLOCATOR_Delete failed with status = 0x%x", status));
        }
    }

    if(contextHandle != AVCU_API_CONTEXT_HANDLE_ILLEGAL)
    {
        status = AVCU_API_DestroyContext(contextHandle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroyContext failed with status = 0x%x", status));
        }
    }

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        status = AVCU_API_DestroySession(sessionInfo.sessionHandle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroySession failed with status = 0x%x", status));
        }
    }

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}


/*===========================================================================*/
static void avcuTest1_5(void)
{
    AVCU_API_SESSION_CREATION_INFO sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    AVCU_API_CONTEXT_HANDLE contextHandle = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
    uint8_t url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    AVCU_API_PARAM_BAG avcu_param_bag;
    uint32_t numStreams = 2U;
    SYSTEM_STATUS status;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    DIAG_DECLARE_FUNCTION("avcuTest1_5");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    /* Create session */
    AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &sessionInfo));
    AVCU_TEST_TRY(SYSTEMLOCATOR_GetStringProperty(sessionInfo.url, SYSTEMLOCATOR_PROPID_S_URI, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH, url));

    /* Create context */
    AVCU_TEST_TRY(AVCU_API_InitParameterBag(&avcu_param_bag));
    AVCU_TEST_TRY(AVCU_API_CreateContext((const char *)url, &avcu_param_bag, &contextHandle));
    AVCU_TEST_TRY(SYSTEMLOCATOR_Delete(sessionInfo.url));

    /* Call halt context & stall context with enable = true & false, check no errors result */
    AVCU_TEST_TRY(AVCU_API_HaltContext(contextHandle, 0));
    AVCU_TEST_TRY(AVCU_API_HaltContext(contextHandle, 1));
    AVCU_TEST_TRY(AVCU_API_StallContext(contextHandle, 0));
    AVCU_TEST_TRY(AVCU_API_StallContext(contextHandle, 1));

E_EXIT:
    if(sessionInfo.url !=  SYSTEMLOCATOR_ILLEGAL_HANDLE)
    {
        status = SYSTEMLOCATOR_Delete(sessionInfo.url);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("SYSTEMLOCATOR_Delete failed with status = 0x%x", status));
        }
    }

    /* Destroy context */
    if(contextHandle != AVCU_API_CONTEXT_HANDLE_ILLEGAL)
    {
        status = AVCU_API_DestroyContext(contextHandle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroyContext failed with status = 0x%x", status));
        }
    }

    /* Destroy session */
    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        status = AVCU_API_DestroySession(sessionInfo.sessionHandle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroySession failed with status = 0x%x", status));
        }
    }

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

/*===========================================================================*/
void AVCU_TEST_addSuite_1(const char *suiteName, int numOfTests, ...){
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuTestSuiteInit_1, avcuTestSuiteCleanup_1);

    if (numOfTests == -1){
        for (i=0; i<(sizeof(avcuTestSuiteTestsArray_1)/sizeof(avcuTestSuiteTestsArray_1[0])); i++){
            CU_add_test(pSuite, avcuTestSuiteTestsArray_1[i].pName, avcuTestSuiteTestsArray_1[i].pTestFunc);
        }
    }
    else{
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++){
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuTestSuiteTestsArray_1[testNumber].pName, avcuTestSuiteTestsArray_1[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuTestSuiteInit_1(void)
{
    return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuTestSuiteCleanup_1(void)
{
    return 0; /* SUCCESS */
}
