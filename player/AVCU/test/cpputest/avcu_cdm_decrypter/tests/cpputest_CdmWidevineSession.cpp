
#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"

extern "C"
{
#include "avcu_api.h"
#include "avcu_ipc_common.h"
}

#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_widevine.hpp"

using namespace CDMCPP;
using namespace AbrWrapper;

#define CACHE_FOLDER "A:\\path\\to\\a\\folder"

static std::string sessionIdString = "KSIDPersistentSession";
static int error;

class CdmImpl : public Cdm {
 public:
  CdmImpl(IEventListener* listener, IStorage* storage, bool privacy_mode){}

~CdmImpl() {}

  // Cdm:
  Status setServiceCertificate(const std::string& certificate) override
  {

    mock("wv")
        .actualCall("setServiceCertificate");

      return widevine::Cdm::kSuccess;
  }

  Status createSession(SessionType session_type,
                               std::string* session_id) override
  {
      mock("wv").actualCall("createSession")
           .withParameter("session_type", session_type);

     session_id->append(sessionIdString);

     return (widevine::Cdm::kSuccess);
  }

  Status load(const std::string& session_id) override
  {
      mock("wv").actualCall("load")
           .withParameter("session_id", session_id.c_str());

      return widevine::Cdm::kSuccess;
  }


  Status getServiceCertificateRequest(std::string* message) override
  {return widevine::Cdm::kSuccess;}

  Status parseServiceCertificateResponse(
      const std::string& response, std::string* certificate) override
  {return widevine::Cdm::kSuccess;}

  bool isProvisioned() override
  {return true;}

  Status removeProvisioning() override
  {return widevine::Cdm::kSuccess;}

  Status removeUsageTable() override
  {return widevine::Cdm::kSuccess;}

  Status listStoredLicenses(
      std::vector<std::string>* key_set_ids) override
  {return widevine::Cdm::kSuccess;}

  Status listUsageRecords(std::vector<std::string>* ksids) override
  {return widevine::Cdm::kSuccess;}

  Status deleteUsageRecord(const std::string& key_set_id) override
  {return widevine::Cdm::kSuccess;}

  Status deleteAllUsageRecords() override
  {return widevine::Cdm::kSuccess;}

  Status generateRequest(const std::string& session_id,
                                 InitDataType init_data_type,
                                 const std::string& init_data) override
  {return widevine::Cdm::kSuccess;}

  Status load(const std::string& session_id,
                      InitDataType init_data_type,
                      const std::string& init_data) override
 {return widevine::Cdm::kSuccess;}

  Status update(const std::string& session_id,
                        const std::string& response) override
  {return widevine::Cdm::kSuccess;}

  Status getExpiration(const std::string& session_id,
                               int64_t* expiration) override
  {return widevine::Cdm::kSuccess;}

  Status getKeyStatuses(const std::string& session_id,
                                KeyStatusMap* key_statuses) override
  {return widevine::Cdm::kSuccess;}

  Status getKeyAllowedUsages(
      const std::string& session_id, const std::string& key_id,
      KeyAllowedUsageFlags* usage_flags) override
  {return widevine::Cdm::kSuccess;}

  Status getKeyAllowedUsages(
      const std::string& key_id, KeyAllowedUsageFlags* usage_flags) override
  {return widevine::Cdm::kSuccess;}

  Status setAppParameter(const std::string& key,
                                 const std::string& value) override
  {return widevine::Cdm::kSuccess;}

  Status getAppParameter(const std::string& key,
                                 std::string* result) override
  {return widevine::Cdm::kSuccess;}

  Status removeAppParameter(const std::string& key) override
  {return widevine::Cdm::kSuccess;}

  Status clearAppParameters() override
  {return widevine::Cdm::kSuccess;}

  Status close(const std::string& session_id) override
  {return widevine::Cdm::kSuccess;}

  Status remove(const std::string& session_id) override
  {return widevine::Cdm::kSuccess;}

  Status decrypt(const InputBuffer& input,
                         const OutputBuffer& output) override
  {return widevine::Cdm::kSuccess;}

  Status genericEncrypt(
      const std::string& session_id, const std::string& in_buffer,
      const std::string& key_id, const std::string& iv,
      GenericEncryptionAlgorithmType algorithm,
      std::string* out_buffer) override
  {return widevine::Cdm::kSuccess;}

  Status genericDecrypt(
      const std::string& session_id, const std::string& in_buffer,
      const std::string& key_id, const std::string& iv,
      GenericEncryptionAlgorithmType algorithm,
      std::string* out_buffer) override
  {return widevine::Cdm::kSuccess;}

  Status genericSign(
      const std::string& session_id, const std::string& message,
      const std::string& key_id, GenericSigningAlgorithmType algorithm,
      std::string* signature) override
  {return widevine::Cdm::kSuccess;}

  Status genericVerify(
      const std::string& session_id, const std::string& message,
      const std::string& key_id, GenericSigningAlgorithmType algorithm,
      const std::string& signature) override
  {return widevine::Cdm::kSuccess;}

  Status setVideoResolution(const std::string& session_id,
                                    uint32_t width, uint32_t height) override
  {return widevine::Cdm::kSuccess;}

  // ITimerClient:
  void onTimerExpired(void* context) override
  { };
};

widevine::Cdm::Status widevine::Cdm::initialize(
      SecureOutputType secure_output_type,
      const ClientInfo& client_info,
      IStorage* storage,
      IClock* clock,
      ITimer* timer,
      LogLevel verbosity)
{
    return static_cast<widevine::Cdm::Status>(mock("wv")
            .actualCall("initialize")
            .returnIntValueOrDefault(widevine::Cdm::kSuccess));
}

widevine::Cdm::IStorage *f_services = NULL;

widevine::Cdm * widevine::Cdm::create(widevine::Cdm::IEventListener* listener,
                     widevine::Cdm::IStorage* storage,
                     bool privacy_mode)
{
    mock("wv").actualCall("create")
        .withParameter("privacy_mode", privacy_mode);

    f_services = storage;

    return new CdmImpl(listener, storage, privacy_mode);
}

SYSTEM_STATUS CdmInstance::LockCDMDecrypterSessionMutex()
{
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS CdmInstance::UnLockCDMDecrypterSessionMutex()
{
    return AVCU_CDM_API_STATUS_OK;
}

TEST_GROUP(CdmWideVineSession)
{
    void setup()
    {

        mock("decrypter").expectOneCall("GetCdmInstance")
            .ignoreOtherParameters();

        mock("wv").expectOneCall("initialize")
            .andReturnValue(widevine::Cdm::kSuccess);

        mock("wv").expectOneCall("create")
            .withParameter("privacy_mode", true);

        mock().installComparator("int64_t", m_int64_t_Comparator);
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().removeAllComparatorsAndCopiers();
        mock().clear();
    }

    CacheFileSystemAccessorImpl m_fsAccessor;
    int64_t_Comparator m_int64_t_Comparator;
};

// test case to store session ID string
TEST(CdmWideVineSession, create_a_session_for_persistent_license)
{
    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle = (AVCU_CDM_API_INSTANCE_HANDLE) 0x88000000;
    CDMCPP::CdmWideVineSession m_session(cdmInstanceHandle);
    SYSTEMLOCATOR_Handle handle = 0xdeadbeef;
    std::string initData = "This is init data";
    std::string sessionIdFilePath;
    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE fileHandle = (void*)0xaabbccdd;
    int64_t expTruncate = 0;

    // create cdm instance for abr download.
    CDMCPP::CdmInstance m_cdmInstance = CDMCPP::CdmInstance(0u, NULL, NULL, AVCU_API_SESSION_TYPE_DOWNLOAD);

    mock("decrypter").expectOneCall("GetCdmInstance")
        .withParameter("cdmInstanceHandle", cdmInstanceHandle)
        .andReturnValue(&m_cdmInstance);

    mock("CdmInstance").expectNCalls(5, "GetCacheFsAccessor")
        .andReturnValue(&m_fsAccessor);

   // set cache directory
   m_cdmInstance.SetCacheDirectory(handle);
   // set FS accessor handle
   m_cdmInstance.SetCacheFsAccessor(&m_fsAccessor);

   mock("wv").expectOneCall("setServiceCertificate")
                    .andReturnValue(widevine::Cdm::kSuccess);

   mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
             .withParameter("handle", handle)
             .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_FILE)
             .withParameter("max_size", AVCU_IPC_MAX_FILE_PATH_SIZE)
             .withOutputParameterReturning("property_value", CACHE_FOLDER, strlen(CACHE_FOLDER) + 1)
             .andReturnValue(widevine::Cdm::kSuccess);

    // create sessionID file path.
    sessionIdFilePath.append((const char*)CACHE_FOLDER);
    sessionIdFilePath.append("\\_sessionId.txt");

    // Open session ID file for storing session ID string.
    mock("fs").expectOneCall("open")
                   .withParameter("filename", sessionIdFilePath.c_str())
                   .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::RW_CREATE)
                   .andReturnValue(fileHandle);

    mock("fs").expectOneCall("truncate")
                   .withParameter("file", fileHandle)
                   .withParameterOfType("int64_t", "offset", &expTruncate)
                   .andReturnValue(0);

    // Write "KSIDPersistentSession" session ID
    mock("fs").expectOneCall("write")
                   .withParameter("file", fileHandle)
                   .withParameter("size", sessionIdString.size())
                   .ignoreOtherParameters();

    mock("fs").expectOneCall("close")
                   .withParameter("file", fileHandle)
                   .ignoreOtherParameters();

    mock("wv").expectOneCall("createSession")
              .withParameter("session_type", widevine::Cdm::kPersistentLicense)
              .andReturnValue(widevine::Cdm::kSuccess);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(AVCU_CDM_INSTANCE_PREFIX,
                                                           (const uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           NULL)));

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

// test case to lod a session for offline playback.
TEST(CdmWideVineSession, load_a_session)
{
    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle = (AVCU_CDM_API_INSTANCE_HANDLE) 0x88000000;
    CDMCPP::CdmWideVineSession m_session(cdmInstanceHandle);
    SYSTEMLOCATOR_Handle handle = 0xdeadbeef;
    std::string initData = "This is init data";
    std::string sessionIdFilePath;
    AbrWrapper::CacheFileSystemAccessor::ACCESSOR_HANDLE fileHandle = (void*)0xaabbccdd;
    int64_t expTruncate = 0;

    // create cdm instance for abr streaming
    CDMCPP::CdmInstance m_cdmInstance = CDMCPP::CdmInstance(0u, NULL, NULL, AVCU_API_SESSION_TYPE_ABR_STREAMING);

    mock("decrypter").expectOneCall("GetCdmInstance")
        .withParameter("cdmInstanceHandle", cdmInstanceHandle)
        .andReturnValue(&m_cdmInstance);

    mock("CdmInstance").expectNCalls(5, "GetCacheFsAccessor")
        .andReturnValue(&m_fsAccessor);

   // set cache directory
   m_cdmInstance.SetCacheDirectory(handle);
   // set FS accessor handle
   m_cdmInstance.SetCacheFsAccessor(&m_fsAccessor);

  // test case precondition, write SessionID string to sessionId.txt file.
    sessionIdFilePath.append((const char*)CACHE_FOLDER);
    sessionIdFilePath.append("\\_sessionId.txt");

    // open file for writing
    mock("fs").expectOneCall("open")
              .withParameter("filename", sessionIdFilePath.c_str())
              .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::RW_CREATE)
              .andReturnValue(fileHandle);

    mock("fs").expectOneCall("truncate")
              .withParameter("file", fileHandle)
              .withParameterOfType("int64_t", "offset", &expTruncate)
              .andReturnValue(0);

    mock("fs").expectOneCall("write")
              .withParameter("file", fileHandle)
              .withParameter("size", sessionIdString.size())
              .ignoreOtherParameters();

    mock("fs").expectOneCall("close")
              .withParameter("file", fileHandle)
              .ignoreOtherParameters();

   // Open file for writing
   fileHandle = m_fsAccessor.open(sessionIdFilePath, &error);
   m_fsAccessor.truncate(fileHandle, 0);
   // write sessionId string
   m_fsAccessor.write(fileHandle, (unsigned char *)sessionIdString.c_str(), sessionIdString.size(), true);
   // close file.
   m_fsAccessor.close(fileHandle);

   mock("wv").expectOneCall("setServiceCertificate")
                    .andReturnValue(widevine::Cdm::kSuccess);

   mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
             .withParameter("handle", handle)
             .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_FILE)
             .withParameter("max_size", AVCU_IPC_MAX_FILE_PATH_SIZE)
             .withOutputParameterReturning("property_value", CACHE_FOLDER, strlen(CACHE_FOLDER) + 1)
             .andReturnValue(widevine::Cdm::kSuccess);

    mock("fs").expectOneCall("open")
                   .withParameter("filename", sessionIdFilePath.c_str())
                   .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
                   .andReturnValue(fileHandle);

    mock("fs").expectOneCall("get_size")
                   .withParameter("file", fileHandle)
                   .andReturnValue(sessionIdString.size());

    // read sessionID string
    mock("fs").expectOneCall("read")
                   .withParameter("file", fileHandle)
                   .withParameter("size", sessionIdString.size())
                   .andReturnValue(static_cast<int>(sessionIdString.size()));

    mock("fs").expectOneCall("close")
                   .withParameter("file", fileHandle)
                   .ignoreOtherParameters();

    mock("wv").expectOneCall("load")
                     .withParameter("session_id", sessionIdString.c_str())
                     .andReturnValue(widevine::Cdm::kSuccess);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CreateSession(AVCU_CDM_INSTANCE_PREFIX,
                                                           (const uint8_t *) initData.c_str(),
                                                           initData.length(),
                                                           NULL)));

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.CloseDecrypter()));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(m_session.RemoveDecrypter()));
}

namespace CDMCPP{

TEST_GROUP(WidevinePersistentServices)
{
    void setup()
    {
        m_Services = new ServicesCached(&m_fsAccessor, CACHE_FOLDER);
        m_cdmInstance = new CDMCPP::CdmInstance(0u, NULL, NULL);

        m_devCertFileName = "cert.bin";
        m_devCertFilePath = makeFilePath(m_devCertFileName);
    }

    void teardown()
    {
        delete m_Services;
        delete m_cdmInstance;

        mock().checkExpectations();
        mock().clear();
    }

    void delete_widevine_services(CDMCPP::CdmWideVineSession *session)
    {
        delete session->m_wideVineInit.services;
    }

    std::string makeFilePath(std::string filename)
    {
        std::string filepath(CACHE_FOLDER);
        filepath.append(m_fsAccessor.get_separator());
        filepath.append(filename);

        return filepath;
    }

    void expectDeviceCertificateToBeReadFromFlash(std::string data, bool openFails = false, bool readFails = false)
    {
        static FILE *handleToFileInFlash = (FILE *)0x0A0A;

        mock("stdio").expectOneCall("fopen")
            .withParameter("pathname", "/mnt/flash/cert.bin")
            .withParameter("mode", "r")
            .andReturnValue(openFails ? NULL : handleToFileInFlash);

        if (openFails)
        {
            mock("stdio").expectNoCall("fseek");
            mock("stdio").expectNoCall("ftell");
            mock("stdio").expectNoCall("fread");
            mock("stdio").expectNoCall("fclose");
        }
        else
        {
            mock("stdio").expectOneCall("fseek")
                .withParameter("stream", handleToFileInFlash)
                .withParameter("offset", 0)
                .withParameter("whence", SEEK_END);

            mock("stdio").expectOneCall("ftell")
                .withParameter("stream", handleToFileInFlash)
                .andReturnValue((int)(data.size()));

            mock("stdio").expectOneCall("fseek")
                .withParameter("stream", handleToFileInFlash)
                .withParameter("offset", 0)
                .withParameter("whence", SEEK_SET);

            mock("stdio").setDataObject("stringToReturnFromRead", "const char *", (void *)data.c_str());

            mock("stdio").expectOneCall("fread")
                .withParameter("nmemb", 1)
                .withParameter("size", data.size())
                .withParameter("stream", handleToFileInFlash)
                .andReturnValue((int)(readFails ? 0 : 1));

            mock("stdio").expectOneCall("fclose")
               .withParameter("fp", handleToFileInFlash);
        }
    }

    void expectDeviceCertificateToBeWrittenCache(std::string data, bool writeFails = false)
    {
        mock("fs").expectOneCall("open")
            .withParameter("filename", m_devCertFilePath.c_str())
            .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::RW_CREATE)
            .andReturnValue(&m_devCertFileName);

        mock("fs").expectOneCall("write")
            .withParameter("file", &m_devCertFileName)
            .withParameter("size", data.size())
            .ignoreOtherParameters()
            .andReturnValue((writeFails ? 0 : (int)data.size()));

        mock("fs").expectOneCall("close")
            .withParameter("file", &m_devCertFileName)
            .ignoreOtherParameters();
    }

    void expectDeviceCertificateToBeWrittenFlash(std::string data, bool openFails = false, bool writeFails = false)
    {
        static FILE *handleToFileInFlash;

        handleToFileInFlash  = (openFails) ? ((FILE *)NULL) : ((FILE *)0x0A0A);

        mock("stdio").expectOneCall("fopen")
            .withParameter("pathname", "/mnt/flash/cert.bin")
            .withParameter("mode", "w")
            .andReturnValue(handleToFileInFlash);

        if (openFails)
        {
            mock("stdio").expectNoCall("fwrite");
            mock("stdio").expectNoCall("fclose");
        }
        else
        {
            int n_written = (writeFails) ? 0 : 1;

            mock("stdio").expectOneCall("fwrite")
                .withStringParameter("ptr", data.c_str())
                .withParameter("size", data.length())
                .withParameter("nmemb", 1)
                .withParameter("stream", handleToFileInFlash)
                .andReturnValue(n_written);

            mock("stdio").expectOneCall("fclose")
                .withParameter("fp", handleToFileInFlash);
        }
    }

    CacheFileSystemAccessorImpl m_fsAccessor;
    ServicesCached * m_Services;
    CDMCPP::CdmInstance * m_cdmInstance;

    std::string m_devCertFileName;
    std::string m_devCertFilePath;
};

TEST(WidevinePersistentServices, WidevineInitialization)
{
    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle = (AVCU_CDM_API_INSTANCE_HANDLE) 0xAA;

    /* 1st instance with overwritten storage interface.
     *
     * Wxpect widevine initialisation.
     */
    mock("wv").expectOneCall("initialize")
            .andReturnValue(widevine::Cdm::kSuccess);

    mock("decrypter").expectOneCall("GetCdmInstance")
        .withParameter("cdmInstanceHandle", cdmInstanceHandle)
        .andReturnValue(m_cdmInstance);

    mock("CdmInstance").expectNCalls(3, "GetCacheFsAccessor")
        .andReturnValue(&m_fsAccessor);

    mock("wv").expectOneCall("create")
        .withParameter("privacy_mode", true);

    CdmWideVineSession *wv_session1 = new CdmWideVineSession(cdmInstanceHandle);
    CHECK(f_services != NULL);

    /* 2nd instance with default storage interface.
     *
     * Widevine is initialised, so expect no widevine initialisation.
     */
    mock("decrypter").expectOneCall("GetCdmInstance")
        .withParameter("cdmInstanceHandle", cdmInstanceHandle); // returns NULL

    mock("wv").expectOneCall("create")
        .withParameter("privacy_mode", true);

    CdmWideVineSession *wv_session2 = new CdmWideVineSession(cdmInstanceHandle);
    CHECK(f_services == NULL);

    /* 3rd instance with default storage interface.
     *
     * Widevine is initialised, so again expect no widevine initialisation.
     */
    mock("decrypter").expectOneCall("GetCdmInstance")
        .withParameter("cdmInstanceHandle", cdmInstanceHandle)
        .andReturnValue(m_cdmInstance);

    mock("CdmInstance").expectOneCall("GetCacheFsAccessor"); // returns NULL
  
    mock("wv").expectOneCall("create")
        .withParameter("privacy_mode", true);

    CdmWideVineSession *wv_session3 = new CdmWideVineSession(cdmInstanceHandle);
    CHECK(f_services == NULL);

    delete wv_session1;
    delete wv_session2;
    delete wv_session3;

    /* Create another instance - expect widevine initialisation.
     */
    mock("wv").expectOneCall("initialize")
            .andReturnValue(widevine::Cdm::kSuccess);

    mock("decrypter").expectOneCall("GetCdmInstance")
        .withParameter("cdmInstanceHandle", cdmInstanceHandle); // returns NULL

    mock("wv").expectOneCall("create")
        .withParameter("privacy_mode", true);

    wv_session1 = new CdmWideVineSession(cdmInstanceHandle);
    CHECK(f_services == NULL);

    delete_widevine_services(wv_session1);

    delete wv_session1;

}

TEST(WidevinePersistentServices, WriteAndReadToCache)
{
    std::string filename("randomFileName.ext");
    std::string data("This is a set of random file contents");

    std::string filepath = makeFilePath(filename);

    // Successful write to file system
    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::RW_CREATE)
        .andReturnValue(&filename);

    mock("fs").expectOneCall("write")
        .withParameter("file", &filename)
        .withParameter("size", data.size())
        .ignoreOtherParameters();

    mock("fs").expectOneCall("close")
        .withParameter("file", &filename)
        .ignoreOtherParameters();

    CHECK_TRUE(m_Services->write(filename, data));

    // Failed write to file system
    filename.assign("AnotherFileName.ext");
    filepath.assign(makeFilePath(filename));

    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::RW_CREATE)
        .andReturnValue(&filename);

    // Don't write all the data expected
    mock("fs").expectOneCall("write")
        .withParameter("file", &filename)
        .withParameter("size", data.size())
        .ignoreOtherParameters()
        .andReturnValue((unsigned int)(data.size() - 1));

    mock("fs").expectOneCall("close")
        .withParameter("file", &filename)
        .ignoreOtherParameters();

    CHECK_FALSE(m_Services->write(filename, data));

    // Attempt to read a file that doesn't exist
    filename.assign("ThisFileDoesNotExist");
    filepath.assign(makeFilePath(filename));

    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)NULL);

    std::string readString;

    CHECK_FALSE(m_Services->read(filename, &readString));

    // Fail to read from file system
    filename.assign("ThisFileDoesExist");
    filepath.assign(makeFilePath(filename));

    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue(&filename);

    mock("fs").expectOneCall("get_size")
        .withParameter("file", &filename);

    mock("fs").expectOneCall("read")
        .withParameter("file", &filename)
        .withParameter("size", data.size())
        .andReturnValue(static_cast<int>(data.size() - 1));

    mock("fs").expectOneCall("close")
        .withParameter("file", &filename)
        .ignoreOtherParameters();

    m_fsAccessor.setFileContents(&filename, (unsigned char *)data.c_str(), data.size());

    CHECK_FALSE(m_Services->read(filename, &readString));

    // Successful read
    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue(&filename);

    mock("fs").expectOneCall("get_size")
        .withParameter("file", &filename);

    mock("fs").expectOneCall("read")
        .withParameter("file", &filename)
        .withParameter("size", data.size());

    mock("fs").expectOneCall("close")
        .withParameter("file", &filename)
        .ignoreOtherParameters();

    CHECK_TRUE(m_Services->read(filename, &readString));
    CHECK_EQUAL(data, readString);
}

TEST(WidevinePersistentServices, CopyDeviceCertificateToFlashOnWriteToCache)
{
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    expectDeviceCertificateToBeWrittenCache(data);
    expectDeviceCertificateToBeWrittenFlash(data);

    bool result = m_Services->write("cert.bin", data);
    CHECK_TRUE(result);
}

TEST(WidevinePersistentServices, CopyDeviceCertificateToFlash_CopyFails_FailureToCreateFileInFlash)
{
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    expectDeviceCertificateToBeWrittenCache(data);
    expectDeviceCertificateToBeWrittenFlash(data, true);

    CHECK_FALSE(m_Services->write("cert.bin", data));
}

TEST(WidevinePersistentServices, CopyDeviceCertificateToFlash_CopyFails_FailureToWriteToFlash)
{
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    expectDeviceCertificateToBeWrittenCache(data);
    expectDeviceCertificateToBeWrittenFlash(data, true, true);

    CHECK_FALSE(m_Services->write("cert.bin", data));
}

TEST(WidevinePersistentServices, CopyDeviceCertificateToFlashOnWriteToCache_CopyFails_WriteToCacheFails)
{
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    expectDeviceCertificateToBeWrittenCache(data, true);
    mock("stdio").expectNoCall("fopen");
    mock("stdio").expectNoCall("fwrite");
    mock("stdio").expectNoCall("fclose");

    CHECK_FALSE(m_Services->write("cert.bin", data));
}

TEST(WidevinePersistentServices, CopyDeviceCertificateFromFlashOnReadFromCache)
{

    std::string readString;
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    /* Certificate not found in cache. */
    mock("fs").expectOneCall("open")
        .withParameter("filename", m_devCertFilePath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)NULL);

    expectDeviceCertificateToBeReadFromFlash(data);
    expectDeviceCertificateToBeWrittenCache(data);

    CHECK_TRUE(m_Services->read(m_devCertFileName, &readString));
    STRCMP_EQUAL(data.c_str(), readString.c_str());
}

TEST(WidevinePersistentServices, CopyDeviceCertificateFromFlashOnReadFromCache_NoNeedToCopyCertificateAlreadyCached)
{
    std::string readString;
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    m_fsAccessor.setFileContents(&m_devCertFileName, (unsigned char *)data.c_str(), data.size());

    /* Certificate found in cache. */
    mock("fs").expectOneCall("open")
        .withParameter("filename", m_devCertFilePath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)&m_devCertFileName);

    mock("fs").expectOneCall("get_size")
        .withParameter("file", &m_devCertFileName);

    mock("fs").expectOneCall("read")
        .withParameter("file", &m_devCertFileName)
        .withParameter("size", data.size())
        .andReturnValue(static_cast<int>(data.size()));

    mock("fs").expectOneCall("close")
        .withParameter("file", &m_devCertFileName)
        .ignoreOtherParameters();

    CHECK_TRUE(m_Services->read(m_devCertFileName, &readString));
}

TEST(WidevinePersistentServices, CopyDeviceCertificateFromFlashOnReadFromCache_OpenFileFromFlashFails)
{
    std::string readString;
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    /* Certificate not found in cache - we will try to copy it from flash. */
    mock("fs").expectOneCall("open")
        .withParameter("filename", m_devCertFilePath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)NULL);

    /* Read from flash fails. */
    expectDeviceCertificateToBeReadFromFlash(data, true);

    CHECK_FALSE(m_Services->read(m_devCertFileName, &readString));
}

TEST(WidevinePersistentServices, CopyDeviceCertificateFromFlashOnReadFromCache_ReadFromFlashFails)
{
    std::string readString;
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    /* Certificate not found in cache - we will try to copy it from flash. */
    mock("fs").expectOneCall("open")
        .withParameter("filename", m_devCertFilePath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)NULL);

    /* Read from flash fails. */
    expectDeviceCertificateToBeReadFromFlash(data, false, true);

    CHECK_FALSE(m_Services->read(m_devCertFileName, &readString));
}


TEST(WidevinePersistentServices, CopyDeviceCertificateFromFlashOnExistsInCache)
{

    std::string readString;
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    /* Certificate not found in cache. */
    mock("fs").expectOneCall("open")
        .withParameter("filename", m_devCertFilePath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)NULL);

    expectDeviceCertificateToBeReadFromFlash(data);
    expectDeviceCertificateToBeWrittenCache(data);

    CHECK_TRUE(m_Services->exists(m_devCertFileName));
}

TEST(WidevinePersistentServices, CopyDeviceCertificateFromFlashOnExistsInCache_NoNeedToCopyCertificateAlreadyCached)
{
    std::string readString;
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    m_fsAccessor.setFileContents(&m_devCertFileName, (unsigned char *)data.c_str(), data.size());

    /* Certificate found in cache. */
    mock("fs").expectOneCall("open")
        .withParameter("filename", m_devCertFilePath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)&m_devCertFileName);

    mock("fs").expectOneCall("close")
        .withParameter("file", &m_devCertFileName)
        .ignoreOtherParameters();

    CHECK_TRUE(m_Services->exists(m_devCertFileName));
}

TEST(WidevinePersistentServices, CopyDeviceCertificateFromFlashOnExistsInCache_OpenFileFromFlashFails)
{
    std::string readString;
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    /* Certificate not found in cache - we will try to copy it from flash. */
    mock("fs").expectOneCall("open")
        .withParameter("filename", m_devCertFilePath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)NULL);

    /* Read from flash fails. */
    expectDeviceCertificateToBeReadFromFlash(data, true);

    CHECK_FALSE(m_Services->exists(m_devCertFileName));
}

TEST(WidevinePersistentServices, CopyDeviceCertificateFromFlashOnExistsInCache_ReadFromFlashFails)
{
    std::string readString;
    std::string data("This is a set of random file contents");

    mock().strictOrder();

    /* Certificate not found in cache - we will try to copy it from flash. */
    mock("fs").expectOneCall("open")
        .withParameter("filename", m_devCertFilePath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)NULL);

    /* Read from flash fails. */
    expectDeviceCertificateToBeReadFromFlash(data, false, true);

    CHECK_FALSE(m_Services->exists(m_devCertFileName));
}

TEST(WidevinePersistentServices, FileSystemOperations)
{
    // Check file exists - expect failure
    std::string filename("TestFileName1.ext");
    std::string filepath = makeFilePath(filename);

    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)NULL);

    CHECK_FALSE(m_Services->exists(filename));

    // Check file size of non-existant file
    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)NULL);

    CHECK_EQUAL(-1, m_Services->size(filename));

    // Write file
    std::string data("Some dummy file contents for the test");
    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::RW_CREATE)
        .andReturnValue(&filename);

    mock("fs").expectOneCall("write")
        .withParameter("file", &filename)
        .withParameter("size", data.size())
        .ignoreOtherParameters();

    mock("fs").expectOneCall("close")
        .withParameter("file", &filename)
        .ignoreOtherParameters();

    CHECK_TRUE(m_Services->write(filename, data));

    // Check file exists - expect success
    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue(&filename);

    mock("fs").expectOneCall("close")
        .withParameter("file", &filename)
        .ignoreOtherParameters();

    CHECK_TRUE(m_Services->exists(filename));

    // Check file size
    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue(&filename);

    mock("fs").expectOneCall("get_size")
        .withParameter("file", &filename);

    mock("fs").expectOneCall("close")
        .withParameter("file", &filename)
        .ignoreOtherParameters();

    CHECK_EQUAL((int32_t)data.size(), m_Services->size(filename));

    // Add another file
    std::string filename2("TestFileName2.ext");
    std::string filepath2(makeFilePath(filename2));

    std::string data2("Some other dummy file contents for the test");
    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath2.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::RW_CREATE)
        .andReturnValue(&filename2);

    mock("fs").expectOneCall("write")
        .withParameter("file", &filename2)
        .withParameter("size", data.size())
        .ignoreOtherParameters();

    mock("fs").expectOneCall("close")
        .withParameter("file", &filename2)
        .ignoreOtherParameters();

    CHECK_TRUE(m_Services->write(filename2, data));

    // List files
    mock("fs").expectOneCall("list_files")
        .withParameter("folder", CACHE_FOLDER);

    std::vector<std::string> expectedFiles;
    expectedFiles.push_back(filename);
    expectedFiles.push_back(filename2);

    m_fsAccessor.setFolderContents(expectedFiles);

    std::vector<std::string> files;
    CHECK_TRUE(m_Services->list(&files));

    CHECK_EQUAL(2, files.size());
    CHECK_EQUAL(files.at(0), filename);
    CHECK_EQUAL(files.at(1), filename2);

    // Remove first file
    mock("fs").expectOneCall("remove")
        .withParameter("filename", filepath.c_str())
        .andReturnValue(true);

    CHECK_TRUE(m_Services->remove(filename));

    // Check file does not exist any more
    mock("fs").expectOneCall("open")
        .withParameter("filename", filepath.c_str())
        .withParameter("accessMode", AbrWrapper::CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue((void *)NULL);

    CHECK_FALSE(m_Services->exists(filename));

    // Try and remove it again - expect failure
    mock("fs").expectOneCall("remove")
        .withParameter("filename", filepath.c_str())
        .andReturnValue(false);

    CHECK_FALSE(m_Services->remove(filename));
}
}
