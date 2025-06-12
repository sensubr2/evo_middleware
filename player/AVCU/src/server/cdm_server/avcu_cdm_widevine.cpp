/*
  Copyright (c) Cisco Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/* Enable below to print memory used messages on most IPC messages */
/*#define AVCU_CDM_PERFORM_MEMPOOL_CHK */
/* project include files */
extern "C" {

 /*
  * Defined __STDC_CONSTANT_MACROS so that stdint.h can define macros
  * required by FFmpeg library.
  * Required due to naming clash of "common.h" between ffmpeg and Fusion CDI in CPP file.
  */
#define __STDC_CONSTANT_MACROS

/*CRT*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <sys/types.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <strings.h>
#include <errno.h>
#include <time.h>
#include <sys/timeb.h>
#include <sys/time.h>


#include "ucos.h"
#ifdef NDS_BUILD_SYSTEM_FUSION
/* Required due to naming clash of "common.h" between ffmpeg and Fusion CDI */
#define NDS_MAX_DEV_LENGTH 64
#include "pdm_fs.h"
#endif

#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemtime.h"
#include "abrdiagnostics.h"

#include "avcu_cdm_common.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_server.h"
#include "avcu_cdm_config.h"
#include "avcu_cdm_server_ipc.h"

/** AVCU CDM Server segment ID for DIAG */
extern  uint32_t                gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId
extern MEMMAN_API_MemoryPoolHandle *avcu_cdm_server_memory_pool;
AVCU_CDM_DIAGNOSTICS g_widevineDiagnostics = {0};
/* to get the avcu's IPC client id */
extern uint32_t get_avcu_client_id ( void);
}


#include "cdm.h"
#include "avcu_cdm_api.h"

#include <new>
#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_statemachine.hpp"
#include "avcu_cdm_widevine.hpp"
#include "avcu_ipc_common.h"

#ifdef __cplusplus

extern "C" {
void VGDRM_RemoveWVProvisonCertificate(void);
void VGDRM_RemoveServiceCertificate(void);
}

using namespace CDMCPP;
using namespace widevine;
using namespace std;

//using std::shared_ptr;

    // Define CDM_EXPORT to export functionality across shared library boundaries.
#if defined(WIN32)
# if defined(CDM_IMPLEMENTATION)
#  define CDM_EXPORT __declspec(dllexport)
# else
#  define CDM_EXPORT __declspec(dllimport)
# endif  // defined(CDM_IMPLEMENTATION)
#else  // defined(WIN32)
# if defined(CDM_IMPLEMENTATION)
#  define CDM_EXPORT __attribute__((visibility("default")))
# else
#  define CDM_EXPORT
# endif
#endif  // defined(WIN32)

#define MAX_NUM_OF_ALARMS   (2)
#define SESSION_ID_FILE_NAME ("\\_sessionId.txt")
#define DEVICE_CERTIFICATE_FILENAME "cert.bin"
#define DEVICE_CERTIFICATE_FILEPATH "/mnt/flash/cert.bin"
#define DEVICE_CERTIFICATE_DIR "/mnt/flash/"
#define SERVICE_CERTIFICATE_EXPIRE_ERROR_CODE 1007
#define MAX_CERTS_FILEPATH_LEN  64
typedef struct AVCU_ALARM_Details_t
{
    bool is_free;
    SYSTEMALARM_ALARM_HANDLE f_alarm_handle;
    Cdm::ITimer::IClient* client;
    void* context;
}AVCU_ALARM_Details;


// Initialise m_wideVineInit static object member of CdmWideVineSession class
CdmWideVineSession::WVInit CdmWideVineSession::m_wideVineInit;

static AVCU_ALARM_Details f_alarm_details[MAX_NUM_OF_ALARMS] = {0};

static uint32_t f_alarm_user_data = 0;

static uint32_t f_totalAvgLicenseFetchTimeCount = 0, f_totalAvgSampleDecryptTimeCount = 0;

struct timeval f_sample_decrypt_start_timestamp = (struct timeval){0}, f_sample_decrypt_end_timestamp = (struct timeval){0};

static const char kBase64Codes[] ="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=";

static std::string a2bs_hex(const std::string& byte);

const std::string kDefaultServiceCertificate = a2bs_hex(
    "0ab9020803121051434fe2a44c763bcc"
    "2c826a2d6ef9a718f7d793d005228e02"
    "3082010a02820101009e27088659dbd9"
    "126bc6ed594caf652b0eaab82abb9862"
    "ada1ee6d2cb5247e94b28973fef5a3e1"
    "1b57d0b0872c930f351b5694354a8c77"
    "ed4ee69834d2630372b5331c5710f38b"
    "dbb1ec3024cfadb2a8ac94d977d391b7"
    "d87c20c5c046e9801a9bffaf49a36a9e"
    "e6c5163eff5cdb63bfc750cf4a218618"
    "984e485e23a10f08587ec5d990e9ab0d"
    "e71460dfc334925f3fb9b55761c61e28"
    "8398c387a0925b6e4dcaa1b36228d9fe"
    "ff7e789ba6e5ef6cf3d97e6ae05525db"
    "38f826e829e9b8764c9e2c44530efe69"
    "43df4e048c3c5900ca2042c5235dc80d"
    "443789e734bf8e59a55804030061ed48"
    "e7d139b521fbf35524b3000b3e2f6de0"
    "001f5eeb99e9ec635f02030100013a0c"
    "7769646576696e652e636f6d12800332"
    "2c2f3fedc47f8b7ba88a135a355466e3"
    "78ed56a6fc29ce21f0cafc7fb253b073"
    "c55bed253d8650735417aad02afaefbe"
    "8d5687902b56a164490d83d590947515"
    "68860e7200994d322b5de07f82ef9820"
    "4348a6c2c9619092340eb87df26f63bf"
    "56c191dc069b80119eb3060d771afaae"
    "b2d30b9da399ef8a41d16f45fd121e09"
    "a0c5144da8f8eb46652c727225537ad6"
    "5e2a6a55799909bbfb5f45b5775a1d1e"
    "ac4e06116c57adfa9ce0672f19b70b87"
    "6f88e8b9fbc4f96ccc500c676cfb173c"
    "b6f52601573e2e45af1d9d2a17ef1487"
    "348c05cfc6d638ec2cae3fadb655e943"
    "1330a75d2ceeaa54803e371425111e20"
    "248b334a3a50c8eca683c448b8ac402c"
    "76e6f76e2751fbefb669f05703cec8c6"
    "4cf7a62908d5fb870375eb0cc96c508e"
    "26e0c050f3fd3ebe68cef9903ef6405b"
    "25fc6e31f93559fcff05657662b3653a"
    "8598ed5751b38694419242a875d9e00d"
    "5a5832933024b934859ec8be78adccbb"
    "1ec7127ae9afeef9c5cd2e15bd3048e8"
    "ce652f7d8c5d595a0323238c598a28");

extern AVCU_BOOL g_wv_license_key_set;


// Gets the low |n| bits of |in|.
#define GET_LOW_BITS(in, n) ((in) & ((1 << (n)) - 1))
// Gets the given (zero-indexed) bits [a, b) of |in|.
#define GET_BITS(in, a, b) GET_LOW_BITS((in) >> (a), (b) - (a))
// Calculates a/b using round-up division (only works for positive numbers).
#define CEIL_DIVIDE(a, b) ((((a) - 1) / (b)) + 1)
// Data structure for storing cert.bin
typedef std::map<std::string, std::string> StorageMap;
StorageMap files_;

void CDM_RemoveWVProvisonCertificateBackup(void)
{
    auto search = files_.find(std::string(DEVICE_CERTIFICATE_FILENAME));
    if (search != files_.end())
    {
        files_.erase(std::string(DEVICE_CERTIFICATE_FILENAME));
    }

    VGDRM_RemoveWVProvisonCertificate();
}

// Encode for standard base64 encoding (RFC4648).
// https://en.wikipedia.org/wiki/Base64
// Text    |       M        |       a       |       n        |
// ASCI    |   77 (0x4d)    |   97 (0x61)   |   110 (0x6e)   |
// Bits    | 0 1 0 0 1 1 0 1 0 1 1 0 0 0 0 1 0 1 1 0 1 1 1 0 |
// Index   |     19     |     22    |      5    |     46     |
// Base64  |      T     |      W    |      F    |      u     |
//         | <-----------------  24-bits  -----------------> |
std::string Base64Encode (const std::vector<unsigned char>& bin_input) {
  if (bin_input.empty()) {
    return std::string();
  }

  // |temp| stores a 24-bit block that is treated as an array where insertions
  // occur from high to low.
  uint32_t temp = 0;
  size_t out_index = 0;
  const size_t out_size = CEIL_DIVIDE(bin_input.size(), 3) * 4;
  std::string result(out_size, '\0');
  for (size_t i = 0; i < bin_input.size(); i++) {
    // "insert" 8-bits of data
    temp |= (bin_input[i] << ((2 - (i % 3)) * 8));

    if (i % 3 == 2) {
      result[out_index++] = kBase64Codes[GET_BITS(temp, 18, 24)];
      result[out_index++] = kBase64Codes[GET_BITS(temp, 12, 18)];
      result[out_index++] = kBase64Codes[GET_BITS(temp,  6, 12)];
      result[out_index++] = kBase64Codes[GET_BITS(temp,  0,  6)];
      temp = 0;
    }
  }

  if (bin_input.size() % 3 == 1) {
    result[out_index++] = kBase64Codes[GET_BITS(temp, 18, 24)];
    result[out_index++] = kBase64Codes[GET_BITS(temp, 12, 18)];
    result[out_index++] = '=';
    result[out_index++] = '=';
  } else if (bin_input.size() % 3 == 2) {
    result[out_index++] = kBase64Codes[GET_BITS(temp, 18, 24)];
    result[out_index++] = kBase64Codes[GET_BITS(temp, 12, 18)];
    result[out_index++] = kBase64Codes[GET_BITS(temp,  6, 12)];
    result[out_index++] = '=';
  }

  return result;
}


int DecodeBase64Char(char c) {
  const char* it = strchr(kBase64Codes, c);
  if (it == NULL)
    return -1;
  return it - kBase64Codes;
}

std::vector<uint8_t> Base64Decode(const std::string& b64_input) {
  if (b64_input.empty()) {
    return std::vector<uint8_t>();
  }

  const size_t out_size_max = CEIL_DIVIDE(b64_input.size() * 3, 4);
  std::vector<uint8_t> result(out_size_max, '\0');

  // |temp| stores 24-bits of data that is treated as an array where insertions
  // occur from high to low.
  uint32_t temp = 0;
  size_t out_index = 0;
  size_t i;
  for (i = 0; i < b64_input.size(); i++) {
    if (b64_input[i] == '=') {
      // Verify an '=' only appears at the end.  We want i to remain at the
      // first '=', so we need an inner loop.
      for (size_t j = i; j < b64_input.size(); j++) {
        if (b64_input[j] != '=') {
          return std::vector<uint8_t>();
        }
      }
      break;
    }

    const int decoded = DecodeBase64Char(b64_input[i]);
    if (decoded < 0) {
      return std::vector<uint8_t>();
    }
    // "insert" 6-bits of data
    temp |= (decoded << ((3 - (i % 4)) * 6));

    if (i % 4 == 3) {
      result[out_index++] = GET_BITS(temp, 16, 24);
      result[out_index++] = GET_BITS(temp,  8, 16);
      result[out_index++] = GET_BITS(temp,  0,  8);
      temp = 0;
    }
  }

  switch (i % 4) {
    case 1:
      return std::vector<uint8_t>();
    case 2:
      result[out_index++] = GET_BITS(temp, 16, 24);
      break;
    case 3:
      result[out_index++] = GET_BITS(temp, 16, 24);
      result[out_index++] = GET_BITS(temp,  8, 16);
      break;
    default:
      break;
  }
  result.resize(out_index);
  return result;
}

std::string HexEncode(const uint8_t* in_buffer, unsigned int size) {
  static const char kHexChars[] = "0123456789ABCDEF";

  // Each input byte creates two output hex characters.
  std::string out_buffer(size * 2, '\0');

  for (unsigned int i = 0; i < size; ++i) {
    char byte = in_buffer[i];
    out_buffer[(i << 1)] = kHexChars[(byte >> 4) & 0xf];
    out_buffer[(i << 1) + 1] = kHexChars[byte & 0xf];
  }
  return out_buffer;
}


std::string b2a_hex(const std::string& byte) {
  return HexEncode(reinterpret_cast<const uint8_t*>(byte.data()),
                   byte.length());
}

std::string Base64SafeEncode(const std::vector<uint8_t>& bin_input) {
  if (bin_input.empty()) {
    return std::string();
  }

  std::string ret = Base64Encode(bin_input);
  for (size_t i = 0; i < ret.size(); i++) {
    if (ret[i] == '+')
      ret[i] = '-';
    else if (ret[i] == '/')
      ret[i] = '_';
  }
  return ret;
}

static bool CharToDigit(char ch, unsigned char* digit) {
  if (ch >= '0' && ch <= '9') {
    *digit = ch - '0';
  } else {
    ch = tolower(ch);
    if ((ch >= 'a') && (ch <= 'f')) {
      *digit = ch - 'a' + 10;
    } else {
      return false;
    }
  }
  return true;
}


// converts an ascii hex string(2 bytes per digit) into a decimal byte string
std::vector<uint8_t> a2b_hex(const std::string& byte) {
  std::vector<uint8_t> array;
  unsigned int count = byte.size();

  AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::CreateSession");

  if (count == 0 || (count % 2) != 0) {
    AVCU_CDM_DIAG_LOG_ERROR(("Invalid input size %u for string %s",  count, byte.c_str()));
    return array;
  }

  for (unsigned int i = 0; i < count / 2; ++i) {
    unsigned char msb = 0;  // most significant 4 bits
    unsigned char lsb = 0;  // least significant 4 bitshex
    if (!CharToDigit(byte[i * 2], &msb) ||
        !CharToDigit(byte[i * 2 + 1], &lsb)) {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid hex value %c%c at index %d",  byte[i * 2], byte[i * 2 + 1],i));
      return array;
    }
    array.push_back((msb << 4) | lsb);
  }
  return array;
}

std::string a2bs_hex(const std::string& byte) {
  std::vector<uint8_t> array = a2b_hex(byte);
  return std::string(array.begin(), array.end());
}

/* ********************************************************************
 * class: CdmWideVineSession
 * *********************************************************************/
CdmWideVineSession:: CdmWideVineSession(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle)
: m_session_id()
{
    uint32_t index;
    Cdm::SecureOutputType Secure_Output_Type = Cdm::kNoSecureOutput;
    CdmInstance *cdmInstance;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::CdmWideVineSession");

    AVCU_COMMON_MutexLock(&m_wideVineInit.mutex);

    cdmInstance = GetCdmInstance(cdmInstanceHandle);

    // initialise WideVine library when required
    if (++m_wideVineInit.ref_count == 1)
    {
        Cdm::ClientInfo client_info;
        int loglevel = 0;

        client_info.product_name = "Temp";
        client_info.company_name = "Cisco";
        client_info.model_name = "www";
        client_info.device_name = "unknown";
        client_info.build_info = __DATE__;

        /*
         * As a temporary fix to prevent what is believed to be random crashing inside the widevine library
         * the 'services' object is no longer created/deleted in line with 'ref_count', so the creation of more than one
         * instance is explicitly avoided here.
         */
        if (m_wideVineInit.services == NULL)
        {
            m_wideVineInit.services = new Services();
        }

        if (cdmInstance != NULL)
        {
            /* 
             * CDM 15 onwards secure output buffer param is intialilized only
             * once. Once it is configured it can't be reconfigured. Any project
             * has both secure and non-SVP playback, if CDM initialized with non
             * SVP flow then we can't play secure content. So CDM is configured
             * as secured mode always. Along with is_secure flag output buffer
             * type will be checked for non-AVP flow and output buffer will be
             * used as clear buffer only. So no impact for non-SVP flow.
             */
#ifndef SUPPORT_CDM_v15
            if (cdmInstance->IsOutputSecure() == true)
#endif /* SUPPORT_CDM_v15 */
            {
                Secure_Output_Type = Cdm::kOpaqueHandle;
            }
        }
        
        Cdm::Status status = Cdm::initialize(
            Secure_Output_Type, client_info, m_wideVineInit.services, m_wideVineInit.services, m_wideVineInit.services,static_cast<Cdm::LogLevel>(loglevel));

        if(Cdm::kSuccess != status)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("WV CDM initialisation failure"));
        }

        for(index = 0; index < MAX_NUM_OF_ALARMS; index++)
        {
            f_alarm_details[index].is_free = true;
            f_alarm_details[index].f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
            f_alarm_details[index].client = NULL;
            f_alarm_details[index].context = NULL;
        }
    }
    AVCU_COMMON_MutexUnlock(&m_wideVineInit.mutex);

    m_currentStateId = CdmDecrypterStateId_Last;

    for(index = CdmDecrypterStateId_Start; index < CdmDecrypterStateId_Last; index++)
    {
        m_StateList[index] = NULL;
    }

    m_WidevineStorageInterface = NULL;

    if (cdmInstance != NULL)
    {
        if (cdmInstance->GetCacheFsAccessor() != NULL)
        {
           /* Overwrite default storage interface.
            */
            m_WidevineStorageInterface = new ServicesCached(cdmInstance->GetCacheFsAccessor(),
                                                            cdmInstance->GetCacheFsAccessor()->getPathToCacheFolder());
            if (m_WidevineStorageInterface == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to create cache interface"));
            }
        }
#ifdef SUPPORT_CDM_v15
        else
        {
            m_WidevineStorageInterface = new Services();
        }
#endif /* SUPPORT_CDM_v15 */
    }

    m_MediaKeyCallback = new WVMediaKeyCallback();

    /* Privacy mode is an argument in the call to create the CDM, and controls the encryption of client identification, 
     * in provisioning and license requests, using a service certificate.
     * When privacy mode is turned off, a service certificate would not be needed for license acquisition.
     * CDM_v15 onwards there is no need to set the service certificate hence the privacy mode is turned off
     */
#ifdef SUPPORT_CDM_v15
    m_CMediaKeySession = widevine::Cdm::create(m_MediaKeyCallback, m_WidevineStorageInterface, false);
#else
    m_CMediaKeySession = widevine::Cdm::create(m_MediaKeyCallback, m_WidevineStorageInterface, true);
#endif
    m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Start;
    return;
};

CdmWideVineSession::~CdmWideVineSession()
{
    // create() as per Widevine CDM integration guide.
    // Creates and returns a CDM instance.  Multiple CDM instances can coexist.  CDM instances are destroyed by a typical C++ delete.
    delete m_CMediaKeySession;

    delete m_MediaKeyCallback;

    if (m_WidevineStorageInterface != NULL)
    {
        delete m_WidevineStorageInterface;
    }

    AVCU_COMMON_MutexLock(&m_wideVineInit.mutex);

    if (--m_wideVineInit.ref_count == 0)
    {
        /*
         * As a temporary fix to prevent what is believed to be random crashing inside the widevine library
         * this deconstructor will not delete the 'services' object
         * The ref_count continues to determine calls of Cdm::initialize to maintain integrity of existing CppuTests
         */
        /* delete m_wideVineInit.services; */
    }
    AVCU_COMMON_MutexUnlock(&m_wideVineInit.mutex);
}

#ifdef DEBUG_INIT_DATA
void MediaKeySessionDumpData (char *dumptxt, char* temp_init_data,const uint8_t *dumpdata, uint32_t dumpsize )
{
    //char temp_init_data[4096];
    int i, j = 0;

    if ( (dumptxt > 0) && (dumpdata != NULL) )
    {
        uint32_t iloop;
        printf("%s Begin\n", dumptxt);
        for(iloop=0;iloop<dumpsize;iloop++)
        {
            printf("%02x ", dumpdata[iloop]);
        }

        printf("\n%s End\n", dumptxt);
    }

    memset(temp_init_data,0,4096);
    for(i = 0; i < dumpsize; i++)
    {
        sprintf(&temp_init_data[j],"%02x", dumpdata[i]);
        j = j + 2;
    }
    printf("temp_init_data %s\n",temp_init_data);
}
#endif

SYSTEM_STATUS CdmWideVineSession::CreateSession(
                                                AVCU_CDM_API_INSTANCE_HANDLE    cdmInstanceHandle,
                                                const uint8_t                   *initData,
                                                uint32_t                        initDataLength,
                                                const SYSTEMSTRING_Handle       appDataHandle)
{
    SYSTEM_STATUS   return_status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;
    CdmInstance     *pCdmInstance = NULL;
    std::string session_id;
    Cdm::Status status = Cdm::kUnexpectedError;
    void* temp_p = NULL;
    bool isLoadSession = false;
    uint8_t cacheDirPath[AVCU_IPC_MAX_FILE_PATH_SIZE] = {0};
    std::string sessionIdFilePath;
#ifdef SUPPORT_CDM_v15
    bool cdmResponseSentToServer = false;
    std::string response_message;
    uint8_t *cdmResponseMsg;
    uint32_t cdmResponseMsgSize;
    SYSTEM_STATUS  sys_status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    SYSTEMTIME_TIMEDATE systemtime = 0;
    uint32_t milliseconds = 0;
#endif /* SUPPORT_CDM_v15 */

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::CreateSession");

    if( (initData == NULL) || (cdmInstanceHandle == 0U) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("initData(%p) invalid, or invalid cdmInstanceHandle: 0x%x", initData, cdmInstanceHandle));
    }

    pCdmInstance = GetCdmInstance(cdmInstanceHandle);
    if(NULL == pCdmInstance)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params - pCdmInstance"));
    }
    else
    {
        if (pCdmInstance->GetAvcuSessionType() == AVCU_API_SESSION_TYPE_DOWNLOAD)
        {
#ifndef SUPPORT_CDM_v15
            status = m_CMediaKeySession->setServiceCertificate(kDefaultServiceCertificate); //TBD  Dummy certificate
            AVCU_CDM_DIAG_LOG_INFO(("setServiceCertificate (status = %d) ", status));
#endif
            if (
#ifndef SUPPORT_CDM_v15
               (Cdm::kSuccess == status) &&
#endif
                (pCdmInstance->GetCacheFsAccessor() != NULL) &&
                (pCdmInstance->GetCacheDirHandle() != SYSTEMLOCATOR_ILLEGAL_HANDLE))
            {
                // create session with persistent license for download session.
                status = m_CMediaKeySession->createSession(Cdm::kPersistentLicense, &session_id);

                AVCU_CDM_DIAG_LOG_INFO(("kPersistentLicense::createSession (status = %d) (sessionId = %s)", status, session_id.c_str()));

                if ((Cdm::kSuccess == status) &&
                     (SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(pCdmInstance->GetCacheDirHandle(),
                      SYSTEMLOCATOR_PROPID_S_FILE, AVCU_IPC_MAX_FILE_PATH_SIZE, cacheDirPath))))
                {
                    sessionIdFilePath.append((const char*)cacheDirPath);
                    sessionIdFilePath.append(SESSION_ID_FILE_NAME);

                    // store session id in asset folder.
                    AVCU_CDM_DIAG_LOG_INFO(("Open session Id file (%s)", sessionIdFilePath.c_str()));
                    //open SessionID file.
                    int error;
                    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE fileHandle =  pCdmInstance->GetCacheFsAccessor()->open(sessionIdFilePath, &error);

                    if (fileHandle == NULL)
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Failed to open file %s with error %d", sessionIdFilePath.c_str(), error));
                        status = Cdm::kUnexpectedError;
                    }
                    else
                    {
                        // truncate the file.
                        pCdmInstance->GetCacheFsAccessor()->truncate(fileHandle, 0);
                        // write session id string to session Id file.
                        if ((int32_t)session_id.size() != pCdmInstance->GetCacheFsAccessor()->write(fileHandle, (unsigned char *)session_id.c_str(), session_id.size()))
                        {
                            status = Cdm::kUnexpectedError;
                            AVCU_CDM_DIAG_LOG_ERROR(("Failed to write %d bytes to %s", session_id.size(), sessionIdFilePath.c_str()));
                        }
                        // close the file
                        pCdmInstance->GetCacheFsAccessor()->close(fileHandle);
                    }
                }
            }
            else
            {
                status = Cdm::kUnexpectedError;
                AVCU_CDM_DIAG_LOG_ERROR((" cache directory (%p) or file system accessor handle (%p) not valid", pCdmInstance->GetCacheDirHandle(), pCdmInstance->GetCacheFsAccessor()));
            }
        }
        else
        {
            // if cache folder and fs accesssor handle is set, then it is an offline playback session, so load the existing session.
            if ((pCdmInstance->GetCacheFsAccessor() != NULL) &&
                 (pCdmInstance->GetCacheDirHandle() != SYSTEMLOCATOR_ILLEGAL_HANDLE))
            {
                isLoadSession = true;
            }

            if (isLoadSession)
            {
                status = Cdm::kUnexpectedError;
                if (SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(pCdmInstance->GetCacheDirHandle(),
                     SYSTEMLOCATOR_PROPID_S_FILE, AVCU_IPC_MAX_FILE_PATH_SIZE, cacheDirPath)))
                {
                    sessionIdFilePath.append((const char*)cacheDirPath);
                    sessionIdFilePath.append(SESSION_ID_FILE_NAME);

                    AVCU_CDM_DIAG_LOG_INFO(("Open session Id file (%s)", sessionIdFilePath.c_str()));

                    //open SessionID file.
                    int error;
                    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE fileHandle =
                        pCdmInstance->GetCacheFsAccessor()->open(sessionIdFilePath, &error, AbrWrapper::CacheFileSystemAccessor::READ_ONLY);

                    if (fileHandle == NULL)
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Failed to open file %s with error %d", sessionIdFilePath.c_str(), error));
                    }
                    else
                    {
                        uint64_t requestSize = pCdmInstance->GetCacheFsAccessor()->get_size(fileHandle);
                        uint32_t readBytes;
                        uint8_t *read_buffer = NULL;

                        if (NULL == (read_buffer = (uint8_t*)AVCU_CDM_MEM_malloc(requestSize + 1)))
                        {
                            AVCU_CDM_DIAG_LOG_ERROR(("Memory allocation to read the SessionId string failed...!!"));
                        }
                        else
                        {
                            readBytes = pCdmInstance->GetCacheFsAccessor()->read(fileHandle, &read_buffer, requestSize, requestSize);
                            if (readBytes == requestSize)
                            {
                                read_buffer[requestSize] = '\0';
                                session_id.append((const char*)read_buffer);
                                AVCU_CDM_DIAG_LOG_INFO(("readBytes (%d) sessionId (%s)", readBytes, session_id.c_str()));
                                // load the session
#ifndef SUPPORT_CDM_v15
                                status = m_CMediaKeySession->load(session_id);
#endif /* !SUPPORT_CDM_v15 */
                            }
                            else
                            {
                                AVCU_CDM_DIAG_LOG_ERROR(("Incomplete read :: could read (%d) out of (%d) bytes ", readBytes, requestSize));
                            }
                            // free the memory allocated to read the sessionId string from cache folder.
                            AVCU_CDM_MEM_free(read_buffer);
                            read_buffer = NULL;
                            // close the file
                            pCdmInstance->GetCacheFsAccessor()->close(fileHandle);
                        }
                    }
                }
            }
            else
            {
                // create session with temporary license for streaming session.
                AVCU_CDM_DIAG_LOG_INFO(("m_CMediaKeySession->createSession"));

                status = m_CMediaKeySession->createSession(Cdm::kTemporary, &session_id);
#ifdef SUPPORT_CDM_v15
                /*
                 * if the provisioning is not done prior to the playback, create session
                 * will fails with return value kNeedsDeviceCertificate.
                 * Then, need to send provision request and upon getting response,
                 * session creation will be called again in UpdateProvisioningResponse function
                 */
                if (Cdm::kNeedsDeviceCertificate == status)
                {
                    AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::createSession => getProvisioningRequest\n"));
                    status = m_CMediaKeySession->getProvisioningRequest(&response_message);
                    if(Cdm::kSuccess == status)
                    {
                        cdmResponseMsgSize = response_message.size();
                        cdmResponseMsg = (uint8_t *)malloc(cdmResponseMsgSize + 1);
                        if(cdmResponseMsg != NULL)
                        {
                            std::copy(response_message.begin(), response_message.end(),cdmResponseMsg);
                            cdmResponseMsg[cdmResponseMsgSize] = '\0';
                            AVCU_CDM_DIAG_LOG_INFO(("kIndividualizationRequest - resp-data %s\n",cdmResponseMsg));
                            AVCU_CDM_DIAG_LOG_INFO(("kIndividualizationRequest - resp-data size %d\n",cdmResponseMsgSize));
                            m_pCdmInstance = pCdmInstance;

                            if ( AVCU_CDM_API_STATUS_OK == TriggerSessionResponseCb(AVCU_CDM_API_EventType_ProvisionMessage,
                                                cdmResponseMsg, cdmResponseMsgSize))
                            {
                                /*
                                 * when the provisioning response is updated then
                                 * statemachine state will be CdmDecrypterStateId_Pending
                                 */
                                cdmResponseSentToServer = true;
                            }
                            free((void *)cdmResponseMsg);
                        }
                    }
                    else
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("CdmWideVineSession::createSession => getProvisioningRequest failed status = %d ", status));
                    }
                }
                else if (Cdm::kSuccess == status)
                {
                    AVCU_CDM_DIAG_LOG_INFO(("m_CMediaKeySession->createSession status (0x%x)", status));
                    m_wideVineData.m_initData = a2bs_hex(string(reinterpret_cast<const char *>(initData)));
                    /* create license request here */
                    /* as per the test suit, license request should be retried, if the return value is kQuotaExceeded */
                    const int num_retries = 5;
                    for (int i = 0; i < num_retries; i++) {
                        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::createSession => generateRequest => attempt %d\n",i));
                        status = m_CMediaKeySession->generateRequest(session_id, Cdm::kCenc,m_wideVineData.m_initData);
                        if (status == Cdm::kQuotaExceeded) {
                            usleep(500);
                            continue;
                        }
                        break;
                    }

                    if (Cdm::kSuccess == status)
                    {
                        Cdm::MessageType message_type;
                        m_MediaKeyCallback->getMessageData(session_id,message_type,response_message);
                        AVCU_CDM_DIAG_LOG_INFO(("update message_type 0x%X\n",message_type));
                        if(Cdm::kLicenseRequest == message_type)
                        {
                            AVCU_CDM_DIAG_LOG_INFO(("kLicenseRequest resp-data %s\n",(unsigned char *)(response_message.c_str())));
                            AVCU_CDM_DIAG_LOG_INFO(("kLicenseRequest resp-data size %d\n",response_message.size()));

                            std::string temp_response_message = response_message;
                            std::vector<uint8_t> response_init_data(
                                    reinterpret_cast<const uint8_t*>(temp_response_message.data()),
                                    reinterpret_cast<const uint8_t*>(temp_response_message.data() + temp_response_message.size()));
                            std::string base64_response_message = Base64Encode(response_init_data);

                            cdmResponseMsgSize = base64_response_message.size();
                            cdmResponseMsg = (uint8_t *)malloc(cdmResponseMsgSize + 1);
                            if(cdmResponseMsg != NULL)
                            {
                                AVCU_CDM_DIAG_LOG_INFO(("resp-data copy begin\n"));
                                std::copy(base64_response_message.begin(), base64_response_message.end(),
                                cdmResponseMsg);
                                cdmResponseMsg[cdmResponseMsgSize] = '\0';
                                AVCU_CDM_DIAG_LOG_INFO(("resp-data copy end\n"));
                                m_pCdmInstance = pCdmInstance;

                                if ( AVCU_CDM_API_STATUS_OK == TriggerSessionResponseCb(AVCU_CDM_API_EventType_KeyMessage,
                                                cdmResponseMsg, cdmResponseMsgSize))
                                {
                                    /*
                                     * when the license response is updated then
                                     * statemachine state will be CdmDecrypterStateId_Pending
                                     */
                                    cdmResponseSentToServer = true;
                                    sys_status = SYSTEMTIME_GetTimeMillis(&systemtime,&milliseconds);
                                    if(SYSTEMTIME_STATUS_OK == sys_status)
                                    {
                                        AVCU_LockDiagnosticsMutex();
                                        g_widevineDiagnostics.license_request_timestamp = ((systemtime*1000) + milliseconds);
                                        AVCU_UnlockDiagnosticsMutex();
                                    }
                                }
                                free((void *)cdmResponseMsg);
                            }
                        }
                    }
                }
#endif /* SUPPORT_CDM_v15 */
            }
        }

        if (Cdm::kSuccess != status)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("createSession failed status %d",status));
        }
    }
    if(Cdm::kSuccess == status)
    {
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::session_id %s initData %s initDataLength: %d",session_id.c_str(),initData,initDataLength));
        return_status = AVCU_CDM_API_STATUS_OK;

        if ( AVCU_API_STATUS_OK != AVCU_COMMON_MutexInit(&m_WidevineDecrypterSessionMutex))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("m_PlayreadyDecrypterSessionMutex Init failed"));
        }
        else
        {
            /* Remove kids from key mapping table only if kid entries have been added on GenerateKey */
            m_KidsAddedToKeyMappingTbl = false;

            /* allocate memory for state machine */
            temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterStateStart));
            if(temp_p != NULL)
            {
                m_StateList[CdmDecrypterStateId_Start] = new(temp_p) CdmDecrypterStateStart(this);
            }

            temp_p = NULL;
            temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterStateReady));
            if(temp_p != NULL)
            {
                m_StateList[CdmDecrypterStateId_Ready] = new(temp_p)  CdmDecrypterStateReady(this);
            }

            temp_p = NULL;
            temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterStatePending));
            if(temp_p != NULL)
            {
                m_StateList[CdmDecrypterStateId_Pending] = new(temp_p) CdmDecrypterStatePending(this);
            }

            temp_p = NULL;
            temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterStateError));
            if(temp_p != NULL)
            {
                m_StateList[CdmDecrypterStateId_Error] = new(temp_p) CdmDecrypterStateError(this);
            }

            temp_p = NULL;
            temp_p = AVCU_CDM_MEM_malloc(sizeof(CdmDecrypterStateClose));
            if(temp_p != NULL)
            {
                m_StateList[CdmDecrypterStateId_Close] = new(temp_p) CdmDecrypterStateClose(this);
            }

            for(index = CdmDecrypterStateId_Start; index < CdmDecrypterStateId_Last; index++)
            {
                if(m_StateList[index] == NULL)
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("memory allocation for state id(%d) failed",index));
                    return_status = AVCU_CDM_API_STATUS_ERROR;
                    break;
                }
            }

            /* free m_StateList[] memory if any of the allocation fails */
            if(return_status != AVCU_CDM_API_STATUS_OK)
            {
                for(index = CdmDecrypterStateId_Start; index < CdmDecrypterStateId_Last; index++)
                {
                    if(m_StateList[index] != NULL)
                    {
                        m_StateList[index]->~CdmDecrypterState();
                        (void)AVCU_CDM_MEM_free((void*)m_StateList[index]);
                        m_StateList[index] = NULL;
                    }
                }
                SetCurrentState(CdmDecrypterStateId_Last);
            }
            else
            {
                if (isLoadSession)
                {
                    AVCU_CDM_DIAG_LOG_INFO(("Load session, setting state to license ready"));
                    /* memory for SM allocated successfully */
                    SetCurrentState(CdmDecrypterStateId_Ready);
                    m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Ready;
                }
                else
                {
#ifdef SUPPORT_CDM_v15
                    if (cdmResponseSentToServer == true )
                    {
                        SetCurrentState(CdmDecrypterStateId_Pending);
                    }
                    else
                    {
                        SetCurrentState(CdmDecrypterStateId_Start);
                    }
#else
                    SetCurrentState(CdmDecrypterStateId_Start);
#endif /* SUPPORT_CDM_v15 */
                    m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Pending;
                }
                /* Store CDM instance handle, that allows access to keytable */
                m_pCdmInstance = pCdmInstance;
                m_wideVineData.m_initData = a2bs_hex(string(reinterpret_cast<const char *>(initData)));
                m_session_id = session_id;
                m_isGenerateRequiredAfterUpdateFailure = true;
                return_status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS CdmWideVineSession::SetServiceCertificate(
                                                            AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                                            AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    Cdm::Status cdm_status;
    Cdm::MessageType message_type;
    std::string response_message;
    int cdm_session_locked = 0;
    uint32_t service_cert_retries = 0U;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::SetServiceCertificate");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if(response_data == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else if(m_CMediaKeySession == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_CMediaKeySession is NULL"));
    }
    else if((serviceCertificateInfo == NULL)
        || (serviceCertificateInfo->serviceCertificateData.pData == NULL)
        || (serviceCertificateInfo->serviceCertificateData.size == 0U))
    {
        /* Service Certificate acquisition needs to be communicated back to client */
        response_data->pEventType = AVCU_CDM_API_EventType_ServiceCertificateRequest;
        status = AVCU_CDM_API_STATUS_OK;
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::SetServiceCertificate => Null data. Request for Service Certificate Download"));
    }
    else
    {
        if ( m_pCdmInstance != NULL )
        {
            if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                cdm_session_locked = 1;
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::SetServiceCertificate => Lock"));
            }
        }
        std::string serviceCertificateString = std::string((const char*)(serviceCertificateInfo->serviceCertificateData.pData), serviceCertificateInfo->serviceCertificateData.size);
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::SetServiceCertificate => serviceCertificateString [%s]",serviceCertificateString.c_str()));

#ifndef SUPPORT_CDM_v15
        cdm_status = m_CMediaKeySession->setServiceCertificate(a2bs_hex(serviceCertificateString.c_str()));
#else
        cdm_status = m_CMediaKeySession->setServiceCertificate(Cdm::kAllServices, a2bs_hex(serviceCertificateString.c_str()));
#endif /* !SUPPORT_CDM_v15 */

        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::SetServiceCertificate =>status 0x%X\n",status));
        if(Cdm::kSuccess != cdm_status)
        {
        /* Incase the data in the flash is corrupted the new service certificate needs to be requested */
            AVCU_CDM_DIAG_LOG_ERROR(("CdmWideVineSession::SetServiceCertificate => failed status %d",status));
            response_data->pEventType = AVCU_CDM_API_EventType_ServiceCertificateRequest;
            status = AVCU_CDM_API_STATUS_OK;
        }
        else
        {
            status = AVCU_CDM_API_STATUS_OK;
            response_data->errorCode = 0;
        }
        if (cdm_session_locked == 1 )
        {
            if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::SetServiceCertificate => Unlock"));
            }
        }
    }
    AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::SetServiceCertificate return status =%d \n",status));
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmWideVineSession::UpdateServiceCertificate(
                                                            AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                                             uint32_t httpCode,
                                                            AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA *response_data)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    Cdm::Status cdm_status;
    Cdm::MessageType message_type;
    std::string response_message;
    int cdm_session_locked = 0;
    uint32_t service_cert_retries = 0U;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::UpdateServiceCertificate");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if(response_data == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else if(m_CMediaKeySession == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_CMediaKeySession is NULL"));
    }
    if((serviceCertificateInfo == NULL)
        || (serviceCertificateInfo->serviceCertificateData.pData == NULL)
        || (serviceCertificateInfo->serviceCertificateData.size == 0U))
    {
        /* Service Certificate acquisition needs to be communicated back to client */
        response_data->pEventType = AVCU_CDM_API_EventType_ServiceCertificateError;
        response_data->errorCode = httpCode;
        status = AVCU_CDM_API_STATUS_ERROR;
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateServiceCertificate => Null data. Request for Service Certificate Download"));
    }
    else
    {
        cdm_session_locked = 0;
        if ( m_pCdmInstance != NULL )
        {
            if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                cdm_session_locked = 1;
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateServiceCertificate => Lock"));
            }
        }

        std::string serviceCertificateString = std::string((const char*)(serviceCertificateInfo->serviceCertificateData.pData), serviceCertificateInfo->serviceCertificateData.size);
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateServiceCertificate => serviceCertificateString [%s]serviceCertificateInfo->serviceCertificateData.size [%d]",
                                serviceCertificateString.c_str(),
                                serviceCertificateInfo->serviceCertificateData.size));

#ifndef SUPPORT_CDM_v15
        cdm_status = m_CMediaKeySession->setServiceCertificate(a2bs_hex(serviceCertificateString.c_str()));
#else
        cdm_status = m_CMediaKeySession->setServiceCertificate(Cdm::kAllServices, a2bs_hex(serviceCertificateString.c_str()));
#endif /* !SUPPORT_CDM_v15 */
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateServiceCertificate =>status 0x%X\n",status));
        if(Cdm::kSuccess != cdm_status)
        {
            /*Incase the server returns invalid service certificate then error needs to be notified.*/
            AVCU_CDM_DIAG_LOG_ERROR(("CdmWideVineSession::UpdateServiceCertificate => failed status %d",status));
            response_data->pEventType = AVCU_CDM_API_EventType_ServiceCertificateError;
            response_data->errorCode = cdm_status;
            status = AVCU_CDM_API_STATUS_ERROR;
        }
        else
        {
            status = AVCU_CDM_API_STATUS_OK;
            response_data->errorCode = 0;
        }
        if (cdm_session_locked == 1 )
        {
            if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateServiceCertificate => Unlock"));
            }
        }
    }
    AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateServiceCertificate return status =%d \n",status));
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmWideVineSession::UpdateProvisioningResponse(
                            const uint8_t*                  provisioningResponseData,
                            uint32_t                        provisioningResponseLength,
                            AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                            AVCU_CDM_API_EventType          *pEventType,
                            ACVU_CDM_RAW_DATA              *pLicenseRequest,
                            uint32_t                                     *cdmStatus)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS  sys_status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    Cdm::Status cdm_status;
    Cdm::MessageType message_type;
    std::string response_message;
    int cdm_session_locked = 0;
    SYSTEMTIME_TIMEDATE systemtime = 0;
    uint32_t milliseconds = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::UpdateProvisioningResponse");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if(strncmp((char *)provisioningResponseData, ERROR_STRING_PREFIX,ERROR_STRING_PREFIX_LIMIT) == 0)
    {
        /* License acquisition error needs to be communicated back to client for error handling */
        *pEventType = AVCU_CDM_API_EventType_ProvisioningFetchError;
        m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Error;
        AVCU_CDM_DIAG_LOG_ERROR(("Fetching Provisioning data failed with error %s",provisioningResponseData));

        AVCU_LockDiagnosticsMutex();
        g_widevineDiagnostics.drm_provision_complete = 0;
        AVCU_UnlockDiagnosticsMutex();
        return status;
    }

    if((cdmSessionCallback == NULL) || (pEventType ==  NULL) || (pLicenseRequest == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else if(m_CMediaKeySession == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_CMediaKeySession is NULL"));
    }
    else if(m_MediaKeyCallback == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_MediaKeyCallback is NULL"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("session_id %s provisioningResponseData %s cert_len %d",(uint8_t *)(m_session_id.c_str()),provisioningResponseData, strlen((const char*)provisioningResponseData)));

        cdm_session_locked = 0;
        if ( m_pCdmInstance != NULL )
        {
            if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                cdm_session_locked = 1;
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateProvisioningResponse => Lock"));
            }
        }
        AVCU_LockDiagnosticsMutex();
        g_widevineDiagnostics.drm_provision_complete = 1;
        AVCU_UnlockDiagnosticsMutex();
#ifndef SUPPORT_CDM_v15
        cdm_status = m_CMediaKeySession->update(m_session_id,string(reinterpret_cast<const char *>(provisioningResponseData)));

        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::update => status 0x%X\n",cdm_status));
#else
        cdm_status = m_CMediaKeySession->handleProvisioningResponse(string(reinterpret_cast<const char *>(provisioningResponseData)));
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::handleProvisioningResponse => status 0x%X\n",cdm_status));

        if (Cdm::kSuccess == cdm_status)
        {
            /*
             * In CDM version 15, widevine session can be created after provisioning.
             * so cdm session creation is done here. In case the device is already provisioned,
             * then the session creation is done after update the device certificate
             */
            cdm_status = m_CMediaKeySession->createSession(Cdm::kTemporary, &m_session_id);
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateProvisioningResponse => createSession => status 0x%X\n",cdm_status));
            if (Cdm::kSuccess == cdm_status)
            {
                /* as per the test suit, license request should be retried, if the return value is kQuotaExceeded */
                const int num_retries = 5;
                for (int i = 0; i < num_retries; i++) {
                    AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateProvisioningResponse => createSession => attempt %d\n",i));
                    cdm_status = m_CMediaKeySession->generateRequest(m_session_id, Cdm::kCenc,m_wideVineData.m_initData);
                    if (cdm_status == Cdm::kQuotaExceeded) {
                        usleep(500);
                        continue;
                    }
                    break;
                }
            }
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateProvisioningResponse => generateRequest => status 0x%X\n",cdm_status));
        }
#endif /* !SUPPORT_CDM_v15 */

        *cdmStatus = (uint32_t)cdm_status;
       if (Cdm::kSuccess == cdm_status)
        {
            m_MediaKeyCallback->getMessageData(m_session_id,message_type,response_message);
            AVCU_CDM_DIAG_LOG_INFO(("update message_type 0x%X\n",message_type));
            if(Cdm::kLicenseRequest == message_type)
            {
                AVCU_CDM_DIAG_LOG_INFO(("kLicenseRequest resp-data %s\n",(unsigned char *)(response_message.c_str())));
                AVCU_CDM_DIAG_LOG_INFO(("kLicenseRequest resp-data size %d\n",response_message.size()));

                std::string temp_response_message = response_message;
                std::vector<uint8_t> response_init_data(
                    reinterpret_cast<const uint8_t*>(temp_response_message.data()),
                    reinterpret_cast<const uint8_t*>(temp_response_message.data() + temp_response_message.size()));
                std::string base64_response_message = Base64Encode(response_init_data);
                pLicenseRequest->pData = (uint8_t *)malloc(base64_response_message.size() + 1);
                if(pLicenseRequest->pData != NULL)
                {
                    std::copy(base64_response_message.begin(), base64_response_message.end(),
                    pLicenseRequest->pData);
                    pLicenseRequest->pData[base64_response_message.size()] = '\0';
                    pLicenseRequest->size = base64_response_message.size();
                }
                *pEventType = AVCU_CDM_API_EventType_KeyMessage;
                sys_status = SYSTEMTIME_GetTimeMillis(&systemtime,&milliseconds);
                if(SYSTEMTIME_STATUS_OK == sys_status)
                {
                    AVCU_LockDiagnosticsMutex();
                    g_widevineDiagnostics.license_request_timestamp = ((systemtime*1000) + milliseconds);
                    AVCU_UnlockDiagnosticsMutex();
                }
                status = AVCU_CDM_API_STATUS_OK;
            }
        }
        else
        {
            /* When the service certificate is expired and also provision certficate is deleted,
              the update provision with expire service cert return kUnexpectedError.
              For the next playback session the service certificate should be fetched. Hence deleting the
              service certificate.
            */
            if(Cdm::kUnexpectedError == cdm_status)
            {
                VGDRM_RemoveServiceCertificate();
            }
            /* NOTE:: In case of update provision error set license status as error also. */
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateProvisioningResponse Setting widevine license status as CdmDecrypterLicenseStatus_Error \n"));
            m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Error;
            *pEventType = AVCU_CDM_API_EventType_ProvisioningUpdateError;
        }

        status = AVCU_CDM_API_STATUS_OK;

        if (cdm_session_locked == 1 )
        {
            if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateProvisioningResponse => Unlock"));
            }
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmWideVineSession::RequestLicense(
                                                uint8_t                             ui8LDL,
                                                const AVCU_CDM_API_SessionCallback  cdmSessionCallback,
                                                AVCU_CDM_API_EventType              *pEventType,
                                                ACVU_CDM_RAW_DATA                   *pLicenseRequest)
{
    SYSTEM_STATUS  status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS  sys_status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    Cdm::MessageType message_type;
    std::string response_message;
    Cdm::Status cdm_status;
    int cdm_session_locked = 0;
    SYSTEMTIME_TIMEDATE systemtime = 0;
    uint32_t milliseconds = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("RequestLicense");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if( (cdmSessionCallback == NULL) || (pLicenseRequest == NULL) || (pEventType == NULL) )
    {
        AVCU_CDM_DIAG_LOG_ERROR((" Invalid params "));
    }
    else if(m_CMediaKeySession == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_CMediaKeySession is NULL"));
    }
    else if(m_MediaKeyCallback == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_MediaKeyCallback is NULL"));
    }
    else
    {
        cdm_session_locked = 0;
        if ( m_pCdmInstance != NULL )
        {
            if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                cdm_session_locked = 1;
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::RequestLicense => Lock"));
            }
        }
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::RequestLicense => Enter m_CMediaKeySession->generateRequest\n"));
        cdm_status = m_CMediaKeySession->generateRequest(m_session_id, Cdm::kCenc,m_wideVineData.m_initData);

        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::RequestLicense => status 0x%X\n",cdm_status));
        if(cdm_status == Cdm::kUnexpectedError)
        {
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::RequestLicense Removing the Widewine Provision Certificate \n"));
            CDM_RemoveWVProvisonCertificateBackup();
            cdm_status = m_CMediaKeySession->generateRequest(m_session_id, Cdm::kCenc,m_wideVineData.m_initData);
        }

        if(Cdm::kSuccess == cdm_status)
        {
            m_MediaKeyCallback->getMessageData(m_session_id,message_type,response_message);
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::RequestLicense => message_type 0x%X",message_type));
            if(Cdm::kLicenseRequest == message_type)
            {
                std::string temp_response_message = response_message;
                std::vector<uint8_t> response_init_data(
                    reinterpret_cast<const uint8_t*>(temp_response_message.data()),
                    reinterpret_cast<const uint8_t*>(temp_response_message.data() + temp_response_message.size()));
                std::string base64_response_message = Base64Encode(response_init_data);
                pLicenseRequest->pData = (uint8_t *)malloc(base64_response_message.size() + 1);
                if(pLicenseRequest->pData != NULL)
                {
                    std::copy(base64_response_message.begin(), base64_response_message.end(),pLicenseRequest->pData);
                    pLicenseRequest->pData[base64_response_message.size()] = '\0';
                    pLicenseRequest->size = base64_response_message.size();
                }

                *pEventType = AVCU_CDM_API_EventType_KeyMessage;
                /*License request is possible only if Provisioning is complete. Provisioning is done only once per STB and retained across reboots*/                
                AVCU_LockDiagnosticsMutex();
                g_widevineDiagnostics.drm_provision_complete = 1;

                sys_status = SYSTEMTIME_GetTimeMillis(&systemtime,&milliseconds);
                if(SYSTEMTIME_STATUS_OK == sys_status)
                {
                    g_widevineDiagnostics.license_request_timestamp = ((systemtime*1000) + milliseconds);
                }
                AVCU_UnlockDiagnosticsMutex();
                status = AVCU_CDM_API_STATUS_OK;
            }
            if(Cdm::kIndividualizationRequest == message_type)
            {
                pLicenseRequest->pData = (uint8_t *)malloc(response_message.size() + 1);
                if(pLicenseRequest->pData != NULL)
                {
                    std::copy(response_message.begin(), response_message.end(),pLicenseRequest->pData);
                    pLicenseRequest->pData[response_message.size()] = '\0';
                    pLicenseRequest->size = response_message.size();
                 }

                AVCU_CDM_DIAG_LOG_INFO(("kLicenseRequest kIndividualizationRequest - resp-data %s\n",pLicenseRequest->pData));
                AVCU_CDM_DIAG_LOG_INFO(("kLicenseRequest kIndividualizationRequest - resp-data size %d\n",pLicenseRequest->size));

                *pEventType = AVCU_CDM_API_EventType_ProvisionMessage;
                status = AVCU_CDM_API_STATUS_OK;
            }
        }

        if (cdm_session_locked == 1 )
        {
            if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::RequestLicense => Unlock"));
            }
        }
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::RequestLicense => Exit m_CMediaKeySession->generateRequest\n"));
    }

    /* Set to known values on error */
    if(status != AVCU_CDM_API_STATUS_OK && pEventType != NULL)
    {
        *pEventType = AVCU_CDM_API_EventType_KeyError;
        m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Error;
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmWideVineSession::UpdateDecrypter(
                                                const uint8_t*                  licenseData,
                                                uint32_t                        licenseLength,
                                                AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                                                AVCU_CDM_API_EventType          *pEventType,
                                                ACVU_CDM_RAW_DATA              *pSessionID,
                                                uint32_t                                     *cdmStatus)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS  sys_status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    Cdm::Status cdm_status;
    int cdm_session_locked = 0;
    char* token = NULL;
    int error_reason =0;
    SYSTEMTIME_TIMEDATE systemtime = 0;
    uint32_t milliseconds = 0;
    uint32_t licenseFetchTime = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::UpdateDecrypter");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if((cdmSessionCallback == NULL) || (pEventType ==  NULL) || (licenseData == NULL))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else if(strncmp((char *)licenseData, ERROR_STRING_PREFIX,ERROR_STRING_PREFIX_LIMIT) == 0)
    {
            AVCU_LockDiagnosticsMutex();
            g_widevineDiagnostics.license_fetch_num_failures ++;
            token = strchr((char*)licenseData, ':');
            if(token != NULL)
            {
                error_reason = atoi(token+1);
                g_widevineDiagnostics.license_fetch_last_error = error_reason;
            }
            AVCU_UnlockDiagnosticsMutex();

            if(error_reason == SERVICE_CERTIFICATE_EXPIRE_ERROR_CODE)
            {
                /*
                Incase the expired service certificate is set the CDM , the generate
                request triggered for license returns "1007".Since the generate request was already sucessful,
                the next generate request return "Request already generated".So the session needs to be
                closed and create session needs to be triggered. Also request for service certificate
                needs to be triggered.
                */
                VGDRM_RemoveServiceCertificate();
                status = ReCreateSession();
                if(status == AVCU_CDM_API_STATUS_OK)
                {
                    *pEventType = AVCU_CDM_API_EventType_ServiceCertificateRequest;
                }
            }
            else if(error_reason == LICENSE_REQUEST_CANCELLED_CODE)
            {
                *pEventType = AVCU_CDM_API_EventType_LicenseRequestCancelled;
                m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Error;
                AVCU_CDM_DIAG_LOG_INFO(("LICENSE req cancelled m_WidevineLicenseStatus:%d",m_WidevineLicenseStatus));
                status = AVCU_CDM_API_STATUS_OK;
            }

            if(status != AVCU_CDM_API_STATUS_OK)
            {
                /* License acquisition error needs to be communicated back to client */
                *pEventType = AVCU_CDM_API_EventType_LicenseFetchError;
                m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Error;
                AVCU_CDM_DIAG_LOG_ERROR(("Fetching License data failed with error %s",licenseData));
            }
        return status;
    }
    else if(m_MediaKeyCallback == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("m_MediaKeyCallback is NULL"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("session_id %s licenseData %s",(uint8_t *)(m_session_id.c_str()),licenseData));
        cdm_session_locked = 0;
        if ( m_pCdmInstance != NULL )
        {
            if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                cdm_session_locked = 1;
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateDecrypter => Lock"));
            }
        }
        std::string temp_message = reinterpret_cast<const char *>(licenseData);

        std::vector<uint8_t> message_data = Base64Decode(temp_message);
        if (message_data.size() == 0)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Base64 decode of json data failed"));
        }
        std::string reply_body((const char*)(&message_data[0]),
                              message_data.size());

        cdm_status = m_CMediaKeySession->update(m_session_id,reply_body);
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::update => status 0x%X\n",cdm_status));

        *cdmStatus = (uint32_t)cdm_status;

        if(Cdm::kSuccess == cdm_status)
        {
            *pEventType = AVCU_CDM_API_EventType_KeyReady;
            m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Ready;

            sys_status = SYSTEMTIME_GetTimeMillis(&systemtime,&milliseconds);
            AVCU_LockDiagnosticsMutex();
            if(SYSTEMTIME_STATUS_OK == sys_status)
            {
                g_widevineDiagnostics.license_response_timestamp = ((systemtime*1000) + milliseconds);
            }

            /* License fetch time calculation. */
            licenseFetchTime = (g_widevineDiagnostics.license_response_timestamp - g_widevineDiagnostics.license_request_timestamp);

            g_widevineDiagnostics.license_fetch_time_avg = \
                ((g_widevineDiagnostics.license_fetch_time_avg * f_totalAvgLicenseFetchTimeCount)+licenseFetchTime)/(f_totalAvgLicenseFetchTimeCount+1);
            f_totalAvgLicenseFetchTimeCount ++;
            AVCU_UnlockDiagnosticsMutex();
            status = AVCU_CDM_API_STATUS_OK;
        }
        else
        {
            m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Error;
            *pEventType = AVCU_CDM_API_EventType_KeyError;
        }

        if (cdm_session_locked == 1 )
        {
            if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::UpdateDecrypter => Unlock"));
            }
        }

    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

SYSTEM_STATUS CdmWideVineSession::Decrypt(const ACVU_CDM_RAW_DATA *kid,
                            const uint8_t           *pCiphertext,
                            const uint32_t          ciphertextLen,
                            const ACVU_CDM_RAW_DATA *iv,
                            uint8_t                 *pCleartext)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    Cdm::InputBuffer input;
    Cdm::OutputBuffer output;
    Cdm::Pattern kPatternNone;
    int cdm_session_locked = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::Decrypt");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("KID: ", kid->pData, kid->size);

    if(pCiphertext != pCleartext)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Widevine expects in-place decryption, pCiphertext and pCleartext are mismatching"));
    }
    // Now it's safe to call decrypt in-place decryption
    else
    {
        cdm_session_locked = 0;
        if ( m_pCdmInstance != NULL )
        {
            if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                cdm_session_locked = 1;
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::Decrypt => Lock"));
            }
        }

        input.key_id = kid->pData;
        input.key_id_length = kid->size;
        input.iv =iv->pData;
        input.iv_length = iv->size;
        input.data = pCiphertext;
        input.data_length = ciphertextLen;
        input.encryption_scheme = Cdm::kAesCtr;
        input.pattern = kPatternNone;

        output.data = pCleartext;
        output.data_length = ciphertextLen;

        // Decrypt without keys loaded should fail.
        Cdm::Status status = m_CMediaKeySession->decrypt(
#ifdef SUPPORT_CDM_v15
                m_session_id,
#endif /* SUPPORT_CDM_v15 */
                input, output);
        if (Cdm::kSuccess != status) {
            AVCU_CDM_DIAG_LOG_WARN(("CdmWideVineSession::Decrypt FAILED!"));
        }

        if (cdm_session_locked == 1 )
        {
            if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::Decrypt => Unlock"));
            }
        }
    }


    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;

}

SYSTEM_STATUS CdmWideVineSession::DecryptSubSample(const ACVU_CDM_RAW_DATA *kid,
                            const uint8_t           *pCiphertext,
                            const uint32_t          ciphertextLen,
                            const ACVU_CDM_RAW_DATA *iv,
                            uint8_t                 *pCleartext,
                            AVCU_CDM_API_SUBSAMPLE_INFO subsample_info)
{
    SYSTEM_STATUS return_status = AVCU_CDM_API_STATUS_ERROR;
    Cdm::InputBuffer input;
    Cdm::OutputBuffer output;
    Cdm::Pattern kPatternNone;
    int widevine_decrypter_session_locked = 0;
    int cdm_session_locked = 0;
    double sample_decrypt_time;


    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::Decrypt");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if(m_WidevineLicenseStatus == CdmDecrypterLicenseStatus_Close)
    {
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession:: CdmDecrypterLicenseStatus_Close"));
        return (return_status);
    }

    /* check the license ready status for encrypted samples only if secure flag is true */
    if ((subsample_info.is_secure == true) && (kid->pData == NULL && subsample_info.is_clear == true))
    {
       /* skip license ready check */
    }
    else
    {
        /* Wait for decryption till the license is updated */
        while(m_WidevineLicenseStatus != CdmDecrypterLicenseStatus_Ready)
        {
            if((m_WidevineLicenseStatus == CdmDecrypterLicenseStatus_Close) ||
                (m_WidevineLicenseStatus == CdmDecrypterLicenseStatus_Error))
            {
                return_status = AVCU_CDM_API_STATUS_DRM_LICENSE_NOT_FOUND;
                AVCU_CDM_DIAG_LOG_ERROR(("License Error - Content cannot be decrypted"));
                return (return_status);
            }
            /* Sleep for 10 mseconds rather than 1 second to avoid playback start delay */
            usleep(10000);
        }
    }

    if((pCiphertext != pCleartext) && (!subsample_info.is_secure))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Widevine expects in-place decryption, pCiphertext and pCleartext are mismatching"));
    }
    // Now it's safe to call decrypt in-place decryption
    else
    {
        if ( AVCU_COMMON_MutexLock(&m_WidevineDecrypterSessionMutex) == AVCU_API_STATUS_OK )
            widevine_decrypter_session_locked = 1;

        cdm_session_locked = 0;
        if ( m_pCdmInstance != NULL )
        {
            if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                cdm_session_locked = 1;
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::DecryptSubSample => Lock"));
            }
        }

        input.key_id = kid->pData;
        input.key_id_length = kid->size;
        input.iv =iv->pData;
        input.iv_length = iv->size;

        if(subsample_info.is_clear)
        {
            input.encryption_scheme = Cdm::kClear;
        }
        else
        {
            input.encryption_scheme = Cdm::kAesCtr;
        }

        input.block_offset = subsample_info.block_offset;
        input.data = pCiphertext;
        input.data_length = ciphertextLen;
        if(subsample_info.sample_type == AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST_AND_LAST)
        {
            input.first_subsample = true;
            input.last_subsample = true;
        }
        if(subsample_info.sample_type == AVCU_CDM_API_SUBSAMPLE_TYPE_LAST)
        {
            input.first_subsample = false;
            input.last_subsample = true;
        }
        if(subsample_info.sample_type == AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST)
        {
            input.first_subsample = true;
            input.last_subsample = false;
        }
        if(subsample_info.sample_type == AVCU_CDM_API_SUBSAMPLE_TYPE_INTERMEDIATE) 
        {
            input.first_subsample = false;
            input.last_subsample = false;
        }

        if (subsample_info.is_secure)
        {
            input.is_video= subsample_info.is_video;

            output.data_offset= subsample_info.SecureRegionOffset;
            /* as video only secure secure flag is updated with viddeo/audio flag */
            output.is_secure = subsample_info.is_video;
            output.data_length = subsample_info.output_length;
        }
        else
        {
            output.data_length = ciphertextLen;
        }

        output.data = pCleartext;

        if((subsample_info.sample_type == AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST) ||
           (subsample_info.sample_type == AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST_AND_LAST))
        {
            gettimeofday(&f_sample_decrypt_start_timestamp, 0);
        }

        // Decrypt without keys loaded should fail.
        Cdm::Status status = m_CMediaKeySession->decrypt(
#ifdef SUPPORT_CDM_v15
                m_session_id,
#endif /* SUPPORT_CDM_v15 */
                input, output);
        if(Cdm::kSuccess == status)
        {
            if((subsample_info.sample_type == AVCU_CDM_API_SUBSAMPLE_TYPE_LAST) ||
               (subsample_info.sample_type == AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST_AND_LAST))
            {
                gettimeofday(&f_sample_decrypt_end_timestamp, 0);

                AVCU_LockDiagnosticsMutex();

                /* Calculate each sample decryption time */
                sample_decrypt_time = (f_sample_decrypt_end_timestamp.tv_sec - f_sample_decrypt_start_timestamp.tv_sec) * 1000.0f + (f_sample_decrypt_end_timestamp.tv_usec - f_sample_decrypt_start_timestamp.tv_usec) / 1000.0f;

                /* NOTE: For sample decryption average time we have to use below formula
                   sampleDecryptTimeAvg = ((PrevSampleDecryptTimeAvg * NumOfValuesUsedForAverage)+currentSampleDecryptTime)/(NumOfValuesUsedForAverage+1)

                   For the 1st correct sample (i.e. for which sample there is no license fetch error) "PrevSampleDecryptTimeAvg == NumOfValuesUsedForAverage == 0" 
                 */
                g_widevineDiagnostics.decryption_time_average = \
                    ((g_widevineDiagnostics.decryption_time_average * f_totalAvgSampleDecryptTimeCount)+sample_decrypt_time)/(f_totalAvgSampleDecryptTimeCount+1);
                f_totalAvgSampleDecryptTimeCount ++;
                f_sample_decrypt_start_timestamp = f_sample_decrypt_end_timestamp = (struct timeval){0};

                AVCU_UnlockDiagnosticsMutex();
            }
            return_status = AVCU_CDM_API_STATUS_OK;
        }
        else if(Cdm::kKeyUsageBlockedByPolicy == status)
        {
            return_status = AVCU_CDM_API_STATUS_DRM_COPY_PROTECTION_FAILURE;
        }
        else
        {
            return_status = AVCU_CDM_API_STATUS_DRM_RIGHTS_NOT_AVAILABLE;
        }

        if (cdm_session_locked == 1 )
        {
            if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
            {
                AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::DecryptSubSample => Unlock"));
            }
        }
        if (widevine_decrypter_session_locked == 1 )
            AVCU_COMMON_MutexUnlock(&m_WidevineDecrypterSessionMutex);

    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(return_status);
    return return_status;

}
SYSTEM_STATUS CdmWideVineSession::ReCreateSession()
{
    SYSTEM_STATUS ret_status = AVCU_CDM_API_STATUS_ERROR;
    std::string session_id;
    Cdm::Status status = Cdm::kUnexpectedError;
    uint8_t cacheDirPath[AVCU_IPC_MAX_FILE_PATH_SIZE] = {0};
    std::string sessionIdFilePath;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::ReCreateSession");

    int cdm_session_locked = 0;

    if ( m_pCdmInstance != NULL )
    {
        if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
        {
            cdm_session_locked = 1;
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::ReCreateSession => Lock"));
        }

        status = m_CMediaKeySession->close(m_session_id);

        AVCU_CDM_DIAG_LOG_ERROR(("close status %d",status));

        if(Cdm::kSuccess == status)
        {
            if (m_pCdmInstance->GetAvcuSessionType() == AVCU_API_SESSION_TYPE_DOWNLOAD)
            {
                if ((m_pCdmInstance->GetCacheFsAccessor() != NULL) 
                    &&(m_pCdmInstance->GetCacheDirHandle() != SYSTEMLOCATOR_ILLEGAL_HANDLE))
                {
                    status = m_CMediaKeySession->createSession(Cdm::kPersistentLicense, &session_id);
                     if ((Cdm::kSuccess == status) &&
                     (SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetStringProperty(m_pCdmInstance->GetCacheDirHandle(),
                      SYSTEMLOCATOR_PROPID_S_FILE, AVCU_IPC_MAX_FILE_PATH_SIZE, cacheDirPath))))
                    {
                        sessionIdFilePath.append((const char*)cacheDirPath);
                        sessionIdFilePath.append(SESSION_ID_FILE_NAME);

                        // store session id in asset folder.
                        AVCU_CDM_DIAG_LOG_INFO(("Open session Id file (%s)", sessionIdFilePath.c_str()));
                        //open SessionID file.
                        int error;
                        AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE fileHandle =  m_pCdmInstance->GetCacheFsAccessor()->open(sessionIdFilePath, &error);

                        if (fileHandle == NULL)
                        {
                            AVCU_CDM_DIAG_LOG_ERROR(("Failed to open file %s with error %d", sessionIdFilePath.c_str(), error));
                            status = Cdm::kUnexpectedError;
                        }
                        else
                        {
                            // truncate the file.
                            m_pCdmInstance->GetCacheFsAccessor()->truncate(fileHandle, 0);
                            // write session id string to session Id file.
                            if ((int32_t)session_id.size() != m_pCdmInstance->GetCacheFsAccessor()->write(fileHandle, (unsigned char *)session_id.c_str(), session_id.size()))
                            {
                                status = Cdm::kUnexpectedError;
                                AVCU_CDM_DIAG_LOG_ERROR(("Failed to write %d bytes to %s", session_id.size(), sessionIdFilePath.c_str()));
                            }
                            // close the file
                            m_pCdmInstance->GetCacheFsAccessor()->close(fileHandle);
                        }
                    }
                }
                else
                {
                    status = Cdm::kUnexpectedError;
                    AVCU_CDM_DIAG_LOG_ERROR((" cache directory (%p) or file system accessor handle (%p) not valid",
                                            m_pCdmInstance->GetCacheDirHandle(), 
                                            m_pCdmInstance->GetCacheFsAccessor()));
                }
            }
            else
            {
                status = m_CMediaKeySession->createSession(Cdm::kTemporary, &session_id);
            }
        }
    }
    if(Cdm::kSuccess == status)
    {
        m_session_id = session_id;
        ret_status = AVCU_CDM_API_STATUS_OK;
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("createSession failed status %d",status));
    }
    if (cdm_session_locked == 1 )
    {
        if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
        {
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::ReCreateSession => Unlock"));
        }
    }
    /* nothing to be done for now */
    AVCU_CDM_DIAG_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

SYSTEM_STATUS CdmWideVineSession::CloseDecrypter()
{
    SYSTEM_STATUS ret_status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::CloseDecrypter");

    int cdm_session_locked = 0;
    if ( m_pCdmInstance != NULL )
    {
        if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
        {
            cdm_session_locked = 1;
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::CloseDecrypter => Lock"));
        }
    }

    Cdm::Status status = m_CMediaKeySession->close(m_session_id);
    if(Cdm::kSuccess == status)
    {
        ret_status = AVCU_CDM_API_STATUS_OK;
    }
    m_WidevineLicenseStatus = CdmDecrypterLicenseStatus_Close;
    if (cdm_session_locked == 1 )
    {
        if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
        {
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::CloseDecrypter => Unlock"));
        }
    }

    /* nothing to be done for now */
    AVCU_CDM_DIAG_LOG_FN_EXIT(ret_status);
    return (ret_status);
}
SYSTEM_STATUS CdmWideVineSession::RemoveDecrypter()
{
    SYSTEM_STATUS   status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t        index = 0U;
    int cdm_session_locked = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::RemoveDecrypter");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if ( m_pCdmInstance != NULL )
    {
        if (m_pCdmInstance->LockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
        {
            cdm_session_locked = 1;
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::RemoveDecrypter => Lock"));
        }
    }

    for(index = CdmDecrypterStateId_Start; index < CdmDecrypterStateId_Last; index++)
    {
        if(m_StateList[index] != NULL)
        {
            m_StateList[index]->~CdmDecrypterState();
            (void)AVCU_CDM_MEM_free((void*)m_StateList[index]);
            m_StateList[index] = NULL;
        }
    }
    if (cdm_session_locked == 1 )
    {
        if ( m_pCdmInstance->UnLockCDMDecrypterSessionMutex() == AVCU_CDM_API_STATUS_OK )
        {
            AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::RemoveDecrypter => Unlock"));
        }
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    status = AVCU_CDM_API_STATUS_OK;
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

bool CdmWideVineSession::SessionExists(const uint8_t *initData, uint32_t initDataLength)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::SessionExists");
    bool ret = false;
    std::string temp_initData;

    if(initData == NULL || initDataLength == 0)
    {
        /* do nothing */
    }
    else
    {
        temp_initData = a2bs_hex(string(reinterpret_cast<const char *>(initData)));
        if((m_wideVineData.m_initDataLength == initDataLength) && (temp_initData.compare(m_wideVineData.m_initData) == 0))
        {
            AVCU_CDM_DIAG_LOG_INFO(("initData: %p", initData));
            ret = true;
        }
        else
        {
        /* do nothing */
        }
    }

    return ret;
}

SYSTEM_STATUS CdmWideVineSession::TriggerSessionResponseCb(
                     AVCU_CDM_API_EventType eventType,
                     uint8_t *cdmResponseMsg,
                     uint32_t cdmResponseMsgSize)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_API_EventType responseEventType = eventType;
    AVCU_CDM_API_SessionCallback cdmSessionCallback = NULL;
    void *sessionCbPrivData;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::TriggerSessionResponseCb");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if(cdmResponseMsg == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else if(m_pCdmInstance == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("pCdmInstance is NULL"));
    }
    else
    {
        m_pCdmInstance->GetSessionCallback(&cdmSessionCallback);
        m_pCdmInstance->GetSessionCallbackData(&sessionCbPrivData);

        if (m_pCdmInstance->GetAvcuSessionType() == AVCU_API_SESSION_TYPE_MSE_STREAMING )
        {
            switch (eventType)
            {
                case AVCU_CDM_API_EventType_KeyMessage:
                case AVCU_CDM_API_EventType_ProvisionMessage:

                    if (cdmSessionCallback != NULL)
                    {
                        AVCU_CDM_IPC_MESSAGE *reply_msg = NULL;
                        uint32_t ipcMsgLen = 0U;

                        AVCU_CDM_DIAG_LOG_INFO(("cdmResponseMsgSize = %d\n",cdmResponseMsgSize));

                        /* IPC Stuff for dyn mem */
                        ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE) + AVCU_CDM_WORD_ALIGNED_SZ(cdmResponseMsgSize+1);
                        reply_msg = (AVCU_CDM_IPC_MESSAGE *) AVCU_CDM_SVR_MEM_Calloc(1U, ipcMsgLen);
                        if(reply_msg == NULL)
                        {
                            AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sending full IPC message: %d", ipcMsgLen));

                            /* try with less memory in order to send fail message */
                            ipcMsgLen = sizeof(AVCU_CDM_IPC_MESSAGE);
                            reply_msg = (AVCU_CDM_IPC_MESSAGE *) AVCU_CDM_SVR_MEM_Calloc(1U, ipcMsgLen);
                            if(reply_msg == NULL)
                            {
                                AVCU_CDM_DIAG_LOG_ERROR(("Unable to allocate memory for sending error IPC message: %d", ipcMsgLen));
                            }

                            status = AVCU_CDM_API_STATUS_ERROR;
                        }
                        else
                        {
                            AVCU_CDM_DIAG_LOG_INFO(("Enter AVCU_CDM_IpcStoreVarData\n"));

                            AVCU_CDM_IpcInitVarData(&reply_msg->payload.CDMSessionResponse.vszMem, ipcMsgLen);
                            if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcStoreVarData( cdmResponseMsg,
                                                                cdmResponseMsgSize,
                                                                &reply_msg->payload.CDMSessionResponse.event_dataObj,
                                                                &reply_msg->payload.CDMSessionResponse.vszMem))
                            {
                                AVCU_CDM_DIAG_LOG_ERROR(("Failed to store LicenseReqObj in IPC"));
                            }
                            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcMarkClosedVarData( /* mark it closed / reset idxVarDataBuf buffer to be read from peer side */
                                                                &reply_msg->payload.CDMSessionResponse.vszMem))
                            {
                                AVCU_CDM_DIAG_LOG_ERROR(("Failed to close var len IPC"));
                            }
                            else
                            {
                                AVCU_CDM_DIAG_LOG_INFO(("Exit AVCU_CDM_IpcStoreVarData & AVCU_CDM_IpcMarkClosedVarData\n"));
                                /* all passed till here */
                                status = AVCU_CDM_API_STATUS_OK;
                            }
                        }

                        AVCU_CDM_DIAG_LOG_INFO(("TriggerSessionResponseCb => eventType = %d\n", eventType));

                        if(status != AVCU_CDM_API_STATUS_OK)
                        {
                            /* send error if there is any failure in prepare buffer for IPC */
                            if (responseEventType == AVCU_CDM_API_EventType_KeyMessage)
                            {
                                responseEventType = AVCU_CDM_API_EventType_KeyError;
                            }
                        }

                        reply_msg->status = status;
                        reply_msg->payload.CDMSessionResponse.eventType = responseEventType;
                        reply_msg->payload.CDMSessionResponse.cdmSessionCallback = cdmSessionCallback;
                        reply_msg->payload.CDMSessionResponse.cdmDecrypterHandle = m_DecrypterHandle;
                        reply_msg->payload.CDMSessionResponse.userData = sessionCbPrivData;
                        reply_msg->clientId = get_avcu_client_id();

                        if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendMsgToClient(reply_msg->clientId, AVCU_CDM_IPC_MSG_TO_CLI_CDM_SESSION_CALLBACK, reply_msg, ipcMsgLen))
                        {
                            /* overwrite status only if it was successful and IPC had failed */
                            status = AVCU_CDM_API_STATUS_ERROR;

                            AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed"));
                        }

                        if (reply_msg != NULL)
                        {
                            AVCU_CDM_SVR_MEM_Free(reply_msg);
                            reply_msg = NULL;
                        }
                    }
                    break;

                default:
                    break;
            }
        }
        else
        {
            if (cdmSessionCallback != NULL)
            {
                AVCU_CDM_DIAG_LOG_INFO(("call cdm session callback\n"));
                cdmSessionCallback(m_DecrypterHandle, sessionCbPrivData,
                            eventType,
                            cdmResponseMsg,cdmResponseMsgSize);
                status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }
    AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::TriggerSessionResponseCb return status =%d \n",status));
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return (status);
}

bool CdmWideVineSession::IsKIDSupported(const ACVU_CDM_RAW_DATA *kid)
{
    bool kIdsMatch = false;
    Cdm::Status cdm_status;
    Cdm::KeyAllowedUsageFlags usage_flags;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::IsKIDSupported");

    if(kid != NULL && kid->pData != NULL )
    {
        std::string key_id((const char*)(kid->pData),kid->size);

        /* Wait till the license is updated */
        while(m_WidevineLicenseStatus != CdmDecrypterLicenseStatus_Ready)
        {
            if((m_WidevineLicenseStatus == CdmDecrypterLicenseStatus_Close) ||
            (m_WidevineLicenseStatus == CdmDecrypterLicenseStatus_Error))
            {
                /* make it true here and DecryptSubSample function will return proper error */
                return true;
            }

            /* Sleep for 10 mseconds rather than 1 second to avoid playback start delay */
            usleep(10000);
        }

        cdm_status = m_CMediaKeySession->getKeyAllowedUsages(key_id, &usage_flags);
        if(Cdm::kSuccess == cdm_status)
        {
            kIdsMatch = true;
            AVCU_CDM_DIAG_LOG_INFO(("m_CMediaKeySession::getKeyAllowedUsages => KeyAllowedUsageFlags %d",usage_flags));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_ERROR(("m_CMediaKeySession::getKeyAllowedUsages => status 0x%X",cdm_status));
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("kid is null"));
        if (m_WidevineLicenseStatus != CdmDecrypterLicenseStatus_Close)
        {
            /*
             * if keyid from the given sample is null, the sample is clear,
             * so CDM can use any session to copy clear sample
             */
            kIdsMatch = true;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(kIdsMatch);
    return kIdsMatch;
}

WVMediaKeyCallback::WVMediaKeyCallback()
: m_license_response(), m_provision_response()
{
    m_KeyMsg = NULL;
    m_KeyLength = 0;
    m_KeyState = KEY_UNDEF;
}

void WVMediaKeyCallback::onMessage(const std::string& session_id, Cdm::MessageType message_type,const std::string& message)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("WVMediaKeyCallback::onMessage");

    m_session_id = session_id;
    m_MessageType = message_type;

    AVCU_CDM_DIAG_LOG_INFO(("m_session_id %s m_MessageType %d\n",m_session_id.c_str(),m_MessageType));

    if(Cdm::kLicenseRequest == message_type)
    {
        m_license_response = message;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(0);
}

// There has been a change in the keys in the session or their status.
void WVMediaKeyCallback::onKeyStatusesChange(const std::string& session_id
#ifdef SUPPORT_CDM_v15
, bool has_new_usable_key)
#else
  )
#endif /* SUPPORT_CDM_v15 */
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("WVMediaKeyCallback::onKeyStatusesChange");

    AVCU_CDM_DIAG_LOG_FN_EXIT(0);
}

// A remove() operation has been completed.
void WVMediaKeyCallback::onRemoveComplete(const std::string& session_id)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("WVMediaKeyCallback::onRemoveComplete");

    AVCU_CDM_DIAG_LOG_FN_EXIT(0);
}

// Called when a deferred action has completed.
void WVMediaKeyCallback::onDeferredComplete(const std::string& session_id,
                                Cdm::Status result)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("WVMediaKeyCallback::onDeferredComplete");

    AVCU_CDM_DIAG_LOG_FN_EXIT(0);
}

#ifndef SUPPORT_CDM_v15
// Called when the CDM requires a new device certificate
void WVMediaKeyCallback::onDirectIndividualizationRequest(
    const std::string& session_id, const std::string& request)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("WVMediaKeyCallback::onDirectIndividualizationRequest");

    m_session_id = session_id;
    m_MessageType = Cdm::kIndividualizationRequest;
    m_provision_response = request;

    AVCU_CDM_DIAG_LOG_FN_EXIT(0);
}
#endif /* !SUPPORT_CDM_v15 */

void WVMediaKeyCallback::getMessageData(std::string session_id, Cdm::MessageType& message_type, std::string& response_message)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("WVMediaKeyCallback::getMessageData");

    if(session_id.compare(m_session_id) == 0)
    {
        message_type = m_MessageType;
        if(Cdm::kIndividualizationRequest == m_MessageType)
        {
            response_message = m_provision_response;
            AVCU_CDM_DIAG_LOG_INFO(("kIndividualizationRequest - m_session_id %s",session_id.c_str()));
        }
        else if(Cdm::kLicenseRequest == m_MessageType)
        {
            response_message = m_license_response;
            AVCU_CDM_DIAG_LOG_INFO(("kLicenseRequest - m_session_id %s",session_id.c_str()));
        }
        else
        {
            AVCU_CDM_DIAG_LOG_INFO((" message_type not mapped %d\n",message_type));
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO((" session id not matched\n"));
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(0);
}

void CdmWideVineSession::handleEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CdmWideVineSession::handleEvent");

    if((m_currentStateId == CdmDecrypterStateId_Last) || (m_StateList[m_currentStateId]->m_cdmDecrypterSession == NULL))
    {
        AVCU_CDM_DIAG_LOG_INFO((" m_currentStateId %d\n",m_currentStateId));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("CdmWideVineSession::handleEvent => Enter handleStateEvent\n"));
        /* normal case */
        m_StateList[m_currentStateId]->handleStateEvent((CdmDecrypterSessionEvent)event, pEventData, eventDataLen);
    }
}

void WVMediaKeyCallback::Close()
{
    if(m_KeyMsg != NULL)
    {
        (void)AVCU_CDM_MEM_free(m_KeyMsg);
        m_KeyMsg = NULL;
        m_KeyLength = 0U;
    }
}

WVMediaKeyCallback::~WVMediaKeyCallback()
{
    Close();
}

Services::Services() {
   files_.clear();
    //bootup usecase, load it in RAM if not present
    auto search = files_.find(std::string(DEVICE_CERTIFICATE_FILENAME));
    if (search == files_.end())
    {
        FILE *fp = fopen(DEVICE_CERTIFICATE_FILEPATH, "r");
        if (fp != NULL)
        {
            long file_size = 0u;

            if (-1 == fseek(fp, 0, SEEK_END))
            {
                int l_errno = errno;

                AVCU_CDM_DIAG_LOG_ERROR(("fseek(..., SEEK_END) failed, errno = %d", l_errno));
            }
            else if (-1 == (file_size = ftell(fp)))
            {
                int l_errno = errno;

                AVCU_CDM_DIAG_LOG_ERROR(("ftell() failed, errno = %d", l_errno));
            }
            else if (-1 == fseek(fp, 0, SEEK_SET))
            {
                int l_errno = errno;

                AVCU_CDM_DIAG_LOG_ERROR(("fseek(..., SEEK_SET) failed, errno = %d", l_errno));
            }
            else if (file_size <= 0)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("File is empty"));
            }
            else
            {
                /* We know the size of file and it is not empty. Let's try to load it.
                 */
                AVCU_CDM_DIAG_LOG_INFO(("Services::read()  file_size = %ld", file_size));
                char *buffer = (char *)AVCU_CDM_MEM_calloc(1, file_size);
                if (buffer != NULL)
                {
                    if (1 != fread(buffer, file_size, 1, fp))
                    {
                        AVCU_CDM_DIAG_LOG_ERROR(("Failed to read %ld bytes from file: %s", file_size, DEVICE_CERTIFICATE_FILENAME));
                    }
                    else
                    {
                       files_[std::string(DEVICE_CERTIFICATE_FILENAME)] = std::string((const char*)buffer, file_size);
                    }
                    (void)AVCU_CDM_MEM_free(buffer);
                }
            }
            fclose(fp);
        }
    }
}

Services::~Services() {
}

//Storage
bool Services::read(const std::string& name,
                    std::string* data)
{
    bool success = false;
    char file_path[64] = {0};

    AVCU_CDM_DIAG_LOG_FN_ENTRY("Services::read");

    sprintf(file_path,"%s%s", DEVICE_CERTIFICATE_DIR,name.c_str());
    FILE *fp = fopen(file_path, "r");
    if (fp == NULL)
    {
        int l_errno = errno;

        AVCU_CDM_DIAG_LOG_ERROR(("fopen() failed, file = %s, errno = %d", DEVICE_CERTIFICATE_FILEPATH, l_errno));

    }
    else
    {
        long file_size = 0u;

        if (-1 == fseek(fp, 0, SEEK_END))
        {
            int l_errno = errno;

            AVCU_CDM_DIAG_LOG_ERROR(("fseek(..., SEEK_END) failed, errno = %d", l_errno));
        }
        else if (-1 == (file_size = ftell(fp)))
        {
            int l_errno = errno;

            AVCU_CDM_DIAG_LOG_ERROR(("ftell() failed, errno = %d", l_errno));
        }
        else if (-1 == fseek(fp, 0, SEEK_SET))
        {
            int l_errno = errno;

            AVCU_CDM_DIAG_LOG_ERROR(("fseek(..., SEEK_SET) failed, errno = %d", l_errno));
        }
        else if (file_size <= 0)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("File is empty"));
        }
        else
        {
            /* We know the size of file and it is not empty. Let's try to load it.
             */
            AVCU_CDM_DIAG_LOG_INFO(("Services::read()  file_size = %ld", file_size));
            char *buffer = (char *)AVCU_CDM_MEM_calloc(1, file_size);
            if (buffer != NULL)
            {
                if (1 != fread(buffer, file_size, 1, fp))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to read %ld bytes from file: %s", file_size, DEVICE_CERTIFICATE_FILENAME));
                }
                else
                {
                   *data = std::string((const char*)buffer, file_size);
                    success = true;
                    //If not in RAM, then load it
                    auto search = files_.find(name);
                    if (search == files_.end())
                    {
                        files_[name] = *data;
                    }
                }
                (void)AVCU_CDM_MEM_free(buffer);
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("Services::read()  buffer allocation failed...!!"));
            }
        }

      (void)fclose(fp);
    }

     //Flash file failed, so fallback to RAM
    if(success != true)
    {
        auto search = files_.find(name);
        if (search != files_.end())
        {
            *data = files_[name];
            success = true;
        }
    }
    AVCU_CDM_DIAG_LOG_INFO(("Services::read()  success (%d)", success));
    return success;
}

bool Services::write(const std::string& name,
                     const std::string& data)
{
    bool result = true;
    char file_path[64] = {0};
    int fd=-1;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("Services::write");

     /*
      * Already written to RAM as back up. Hence result is always true.
      */
    files_[name].clear();
    files_[name] = data;

    sprintf(file_path,"%s%s", DEVICE_CERTIFICATE_DIR,name.c_str());

    /* Write data to file. */
    FILE *fp = fopen(file_path, "w");
    if (fp == NULL)
    {
        int l_errno = errno;

        AVCU_CDM_DIAG_LOG_ERROR(("fopen() failed, file = %s, errno = %d", file_path, l_errno));
    }
    else
    {
        uint32_t n_bytes = data.length();

        if (1 != fwrite(data.c_str(), (size_t)n_bytes, 1, fp))
        {
            AVCU_CDM_DIAG_LOG_ERROR(("fwrite() failed to write %u bytes to file: %s", n_bytes, file_path));
        }
	 else
	 {
            fd=fileno(fp);
            fsync(fd);
	 }

        (void)fclose(fp);
    }

    AVCU_CDM_DIAG_LOG_INFO(("Services::write()  name = %s, size = %d result %d", name.c_str(), data.length(), result));

    return result;
}


bool Services:: exists(const std::string& name)
{
    bool result = false;
    char file_path[64] = {0};
    long file_size = 0u;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("Services::exists");

    sprintf(file_path,"%s%s", DEVICE_CERTIFICATE_DIR,name.c_str());
    /* File opening */
    FILE *fp= fopen(file_path, "r");

    if (fp != NULL)
    {
        if (-1 == fseek(fp, 0, SEEK_END))
        {
            int l_errno = errno;

            AVCU_CDM_DIAG_LOG_ERROR(("fseek(..., SEEK_END) failed, errno = %d", l_errno));
        }
        else if (-1 == (file_size = ftell(fp)))
        {
            int l_errno = errno;

            AVCU_CDM_DIAG_LOG_ERROR(("ftell() failed, errno = %d", l_errno));
        }
        else if (file_size <= 0)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("File is empty"));
        }
        else
        {
            result = true;
            AVCU_CDM_DIAG_LOG_INFO(("file size:%u", file_size));
        }

        fclose(fp);
    }

     //Check in RAM, to confirm
     if(result != true)
     {
         auto search = files_.find(name);
         if (search != files_.end())
         {
              result = true;
         }
     }

    AVCU_CDM_DIAG_LOG_INFO(("Services::exists()  name = %s result %d ", name.c_str(), result));
    return result;
}

bool Services::remove(const std::string& name)
{
    char file_path[MAX_CERTS_FILEPATH_LEN] = {0};
    int32_t ret = -1;

    /* Sometimes prefix gets repeated, so only accept relative path
     * Subject to max file_path size.
     */
    if(strstr(name.c_str(),"/") ||
        (name.size()+strlen(DEVICE_CERTIFICATE_DIR) >= MAX_CERTS_FILEPATH_LEN))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("name = %s. Wrong absolute path or size. result %d ", name.c_str(), FALSE));
        return FALSE;
    }

    if (name.empty())
    {
        files_.clear();
    }
    else
    {
        files_.erase(name);
    }

    //Remove from Flash
    sprintf(file_path,"%s%s", DEVICE_CERTIFICATE_DIR,name.c_str());
    ret = remove(file_path);
    if(ret!=0)
    {
        return FALSE;
    }
    else
    {
        sync();
        return TRUE;
    }
}

int32_t Services::size(const std::string& name)
{
    int32_t ret_val = -1;
    char file_path[64] = {0};


    sprintf(file_path,"%s%s", DEVICE_CERTIFICATE_DIR,name.c_str());

    /* File reading */
    FILE *fp= fopen(file_path, "r");

    if (fp != NULL)
    {
        fseek(fp , 0, SEEK_END);
        ret_val = ftell(fp );
        fseek(fp , 0, SEEK_SET);
        fclose(fp);
    }

    //Check in RAM, to confirm
    if(ret_val == -1)
    {
        auto search = files_.find(name);
        if (search != files_.end())
        {
             ret_val = files_[name].size();
        }
    }

    return ret_val;
}

bool Services::list(std::vector<std::string>* names)
{
    names->clear();
    for (StorageMap::iterator it = files_.begin(); it != files_.end(); it++)
    {
        names->push_back(it->first);
    }
    return TRUE;
}

//IClock return time in milliseconds
int64_t Services::now()
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;
    SYSTEMTIME_TIMEDATE ms_systemtime = 0;
    uint32_t ms_milliseconds = 0;
    int64_t now_time = 0;
    int64_t sec_to_ms = 0;

    status = SYSTEMTIME_GetTimeMillis(&ms_systemtime,&ms_milliseconds);
    if(SYSTEMTIME_STATUS_OK == status)
    {
        /* convert the seconds to milliseconds */
        sec_to_ms = ((int64_t)ms_systemtime * (int64_t)1000);
        now_time = sec_to_ms + (int64_t)ms_milliseconds;
    }

    return now_time;
}

static void TimerCallback (SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle)
{
    int index = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TimerCallback");

    for(index = 0; index < MAX_NUM_OF_ALARMS; index++)
    {
        if((f_alarm_details[index].is_free == false) &&
            (f_alarm_details[index].f_alarm_handle == handle ))
        {
            f_alarm_details[index].client->onTimerExpired(f_alarm_details[index].context);
            f_alarm_details[index].is_free = true;
            f_alarm_details[index].f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
            f_alarm_details[index].client = NULL;
            f_alarm_details[index].context = NULL;
            break;
        }
    }
}


//ITimer
void Services::setTimeout(int64_t delay_ms,
                        IClient* client,
                        void* context)
{
    SYSTEMALARM_ALARM_INFO alarm_info = {0};
    SYSTEMALARM_ALARM_HANDLE time_out_alarm_hdl;
    SYSTEM_STATUS sys_status;
    int index = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("Services::setTimeout");

    for(index = 0; index < MAX_NUM_OF_ALARMS; index++)
    {
        if(f_alarm_details[index].is_free == true)
        {
            alarm_info.is_absolute = false;
            alarm_info.alarm_data.rel_info.user_data = f_alarm_user_data;
            alarm_info.alarm_data.rel_info.callback = (SYSTEMALARM_Callback)TimerCallback;
            alarm_info.alarm_data.rel_info.timeout = delay_ms;
            alarm_info.alarm_data.rel_info.is_repeating = false;

            sys_status = SYSTEMALARM_Set(&alarm_info, &time_out_alarm_hdl);

            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                f_alarm_details[index].f_alarm_handle = time_out_alarm_hdl;
                f_alarm_details[index].client = client;
                f_alarm_details[index].context = context;
                f_alarm_details[index].is_free = false;
            }
            else
            {
                AVCU_CDM_DIAG_LOG_ERROR(("setTimeout failed"));
            }
            break;
        }
    }
}

void Services::cancel(IClient* client)
{
    SYSTEM_STATUS sys_status;
    int index = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("Services::cancel");

    for(index = 0; index < MAX_NUM_OF_ALARMS; index++)
    {
        if((f_alarm_details[index].is_free == false) &&
            (f_alarm_details[index].client == client ))
        {
            sys_status = SYSTEMALARM_Cancel(f_alarm_details[index].f_alarm_handle);
            if (!SYSTEM_STATUS_IS_OK(sys_status)) {
                AVCU_CDM_DIAG_LOG_WARN(("cancel failed, but alarm structure invalidated anyway"));
            }
            f_alarm_details[index].is_free = true;
            f_alarm_details[index].f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
            f_alarm_details[index].client = NULL;
            f_alarm_details[index].context = NULL;
            break;
        }
    }
}

bool ServicesCached::read(const std::string& name,
        std::string* data)
{
    bool success = false;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("ServicesCached::read");

    // Attempt to open the file in the cache folder
    std::string filepath = m_cacheFolder + name;
    int error;
    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE file = m_fsAccessor->open(filepath, &error, AbrWrapper::CacheFileSystemAccessor::READ_ONLY);

    if (file == NULL) {
        if (name != DEVICE_CERTIFICATE_FILENAME) {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to open file %s with error %d", filepath.c_str(), error));
        }
        else {
            AVCU_CDM_DIAG_LOG_INFO(("Failed to open file %s from cache with error %d", filepath.c_str(), error));
            //Device certificate not found in cache folder, try to read it from flash.
            if (Services::read(name, data)) {
                // Copy certificate to cache.
                if (writeNoCertCopy(name, *data)) {
                    success = true;
                } else {
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to copy %s file from flash to cache", name.c_str()));
                }
            } else {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to load %s file from flash", name.c_str()));
            }
        }
    }
    else {
        // Find the file size
        int64_t fileSize = static_cast<int64_t>(m_fsAccessor->get_size(file));
        // Allocate a read buffer with space for terminating NULL
        char * readBuffer = reinterpret_cast<char*>(AVCU_CDM_MEM_malloc(fileSize));
        if (NULL == readBuffer) {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to allocate %lld byte buffer for read", fileSize));
        } else {
            if (fileSize != m_fsAccessor->read(file,
                        reinterpret_cast<unsigned char **>(&readBuffer),
                        fileSize,
                        fileSize)) {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to read %lld bytes from %s", fileSize, filepath.c_str()));
            } else {
                *data = std::string((const char*)readBuffer, fileSize);
                success = true;
            }
            (void)AVCU_CDM_MEM_free(readBuffer);
        }
        m_fsAccessor->close(file);
    }

    AVCU_CDM_DIAG_LOG_INFO(("ServicesCached::read()  filepath = %s result %d ", filepath.c_str(), success));

    return success;
}


bool ServicesCached::writeNoCertCopy(const std::string& name, const std::string& data)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("ServicesCached::writeNoCertCopy");

    // Attempt to open the file in the cache folder
    std::string filepath = m_cacheFolder + name;
    int error;
    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE file = m_fsAccessor->open(filepath, &error);

    bool success = (file != NULL) ? true : false;

    if (!success) {
        AVCU_CDM_DIAG_LOG_WARN(("Failed to open file %s with error %d", filepath.c_str(), error));
    } else {
        if ((int32_t)data.size() != m_fsAccessor->write(file, (unsigned char *)data.c_str(), data.size())) {
            success = false;
            AVCU_CDM_DIAG_LOG_WARN(("Failed to write %d bytes to %s", data.size(), filepath.c_str()));
        }

        m_fsAccessor->close(file);
    }

    return success;
}

bool ServicesCached::write(const std::string& name, const std::string& data)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("ServicesCached::write");

    bool success = writeNoCertCopy(name, data);

    if (success && (name == DEVICE_CERTIFICATE_FILENAME)){
        /* Copy certificate to the flash folder.  */
        success = Services::write(name, data);
    }

    AVCU_CDM_DIAG_LOG_INFO(("ServicesCached::write()  filepath = %s result %d ", name.c_str(), success));

    return success;
}

bool ServicesCached::exists(const std::string& name)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("ServicesCached::exists");

    // Attempt to open the file in the cache folder
    std::string filepath = m_cacheFolder + name;
    std::string data;
    int error;

    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE file = m_fsAccessor->open(filepath, &error, AbrWrapper::CacheFileSystemAccessor::READ_ONLY);

    bool success = (file != NULL) ? true : false;

    if ((file == NULL) && (name == DEVICE_CERTIFICATE_FILENAME)) {
        AVCU_CDM_DIAG_LOG_INFO(("Failed to open file %s from cache with error %d", filepath.c_str(), error));
        // cert.bin not available in cache, try to read from flash.
        if (Services::read(name, &data)) {
            // certificate exists in flash, copy certificate to cache.
            if (writeNoCertCopy(name, data)) {
                success = true;
            } else {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to copy %s file from flash to cache", name.c_str()));
            }
        } else {
            AVCU_CDM_DIAG_LOG_ERROR(("Failed to load %s file from flash", name.c_str()));
        }
    }

    if (file != NULL) {
        m_fsAccessor->close(file);
    }

    AVCU_CDM_DIAG_LOG_INFO(("ServicesCached::exists()  filepath = %s result %d ", filepath.c_str(), success));

    return success;
}

bool ServicesCached::remove(const std::string& name)
{
    std::string filepath = m_cacheFolder + name;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("ServicesCached::remove");

    bool success = m_fsAccessor->remove(filepath);

    AVCU_CDM_DIAG_LOG_INFO(("ServicesCached::remove()  filepath = %s result %d ", filepath.c_str(), success));

    return success;
}

int32_t ServicesCached::size(const std::string& name)
{
    // Attempt to open the file in the cache folder
    std::string filepath = m_cacheFolder + name;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("ServicesCached::size");
    int error;
    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE file = m_fsAccessor->open(filepath, &error, AbrWrapper::CacheFileSystemAccessor::READ_ONLY);

    bool success = (file != NULL) ? true : false;
    int32_t size = -1;

    if (success) {
        size = (int32_t) m_fsAccessor->get_size(file);
        m_fsAccessor->close(file);
    }

    AVCU_CDM_DIAG_LOG_INFO(("ServicesCached::size()  filepath = %s result %d size %d", filepath.c_str(), success, size));

    return size;
}

bool ServicesCached::list(std::vector<std::string>* names)
{
    // Strip the trailing separator off our cache folder when we
    // make the call to list files
    m_fsAccessor->list_files(m_cacheFolder.substr(0, m_cacheFolder.size() -1), names);

    return true;
}



#endif   /* _cplusplus_ */

