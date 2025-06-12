
#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"

extern "C"
{
}

#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_widevine.hpp"

using namespace CDMCPP;
using namespace AbrWrapper;

TEST_GROUP(WidevineServices)
{
    void setup()
    {
        m_Services = new Services();
    }

    void teardown()
    {
        delete m_Services;

        mock().checkExpectations();
        mock().clear();
    }

    void expectDeviceCertificateToBeWritten(std::string data, bool openFails = false, bool writeFails = false)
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

    Services * m_Services;
};

TEST(WidevineServices, WriteDeviceCertificateToFlash)
{
    std::string filename("cert.bin");
    std::string data("This is a set of random file contents");

    expectDeviceCertificateToBeWritten(data);

    CHECK_TRUE(m_Services->write(filename, data));
}

TEST(WidevineServices, WriteDeviceCertificateToFlash_OpenFails)
{
    std::string filename("cert.bin");
    std::string data("This is a set of random file contents");

    expectDeviceCertificateToBeWritten(data, true);

    CHECK_FALSE(m_Services->write(filename, data));
}


TEST(WidevineServices, WriteDeviceCertificateToFlash_WriteFails)
{
    std::string filename("cert.bin");
    std::string data("This is a set of random file contents");

    expectDeviceCertificateToBeWritten(data, false, true);

    CHECK_FALSE(m_Services->write(filename, data));
}

TEST(WidevineServices, ReadDeviceCertificateFromFlash_SuccessfulReadOfNonTerminatedString)
{
    FILE *handleToFileInFlash = (FILE *)0x0A0A;
    
    std::string data("This is a set of random file contents");
    mock("stdio").setDataObject("stringToReturnFromRead", "const char *", (void *)data.c_str());

    mock("stdio").expectOneCall("fopen")
        .withParameter("pathname", "/mnt/flash/cert.bin")
        .withParameter("mode", "r")
        .andReturnValue(handleToFileInFlash);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_END);

    /* File size equals string length (string terminator is excluded).
     */
    mock("stdio").expectOneCall("ftell")
        .withParameter("stream", handleToFileInFlash)
       .andReturnValue((int)data.length());

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_SET);

    /* Read string without string terminator.
     */
    mock("stdio").expectOneCall("fread")
        .withParameter("nmemb", 1)
        .withParameter("size", data.length())
        .withParameter("stream", handleToFileInFlash)
        .andReturnValue((int)1);

    mock("stdio").expectOneCall("fclose")
       .withParameter("fp", handleToFileInFlash);

    std::string filename("cert.bin");
    std::string readString;
    CHECK_TRUE(m_Services->read(filename, &readString));
    STRCMP_EQUAL(data.c_str(), readString.c_str());
}

TEST(WidevineServices, ReadDeviceCertificateFromFlash_SuccessfulReadOfTerminatedString)
{
    FILE *handleToFileInFlash = (FILE *)0x0A0A;
    
    std::string data("This is a set of random file contents");
    mock("stdio").setDataObject("stringToReturnFromRead", "const char *", (void *)data.c_str());

    mock("stdio").expectOneCall("fopen")
        .withParameter("pathname", "/mnt/flash/cert.bin")
        .withParameter("mode", "r")
        .andReturnValue(handleToFileInFlash);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_END);

    /* File size equals string length + 1 (string terminator is included).
     */
    mock("stdio").expectOneCall("ftell")
        .withParameter("stream", handleToFileInFlash)
       .andReturnValue((int)data.length() + 1);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_SET);

    /* Read string including string terminator.
     */
    mock("stdio").expectOneCall("fread")
        .withParameter("nmemb", 1)
        .withParameter("size", data.length() + 1)
        .withParameter("stream", handleToFileInFlash)
        .andReturnValue((int)1);

    mock("stdio").expectOneCall("fclose")
       .withParameter("fp", handleToFileInFlash);

    std::string filename("cert.bin");
    std::string readString;
    CHECK_TRUE(m_Services->read(filename, &readString));
    STRCMP_EQUAL(data.c_str(), readString.c_str());
}


TEST(WidevineServices, ReadDeviceCertificateFromFlash_OpenFails)
{
    FILE *handleToFileInFlash = (FILE *)0x0A0A;

    mock("stdio").expectOneCall("fopen")
        .withParameter("pathname", "/mnt/flash/cert.bin")
        .withParameter("mode", "r")
        .andReturnValue((void *)NULL);

    std::string filename("cert.bin");
    std::string readString;
    CHECK_FALSE(m_Services->read(filename, &readString));
}

TEST(WidevineServices, ReadDeviceCertificateFromFlash_ReadFails)
{
    FILE *handleToFileInFlash = (FILE *)0x0A0A;

    mock("stdio").expectOneCall("fopen")
        .withParameter("pathname", "/mnt/flash/cert.bin")
        .withParameter("mode", "r")
        .andReturnValue(handleToFileInFlash);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_END);

    /* File size is 10 bytes.
     */
    mock("stdio").expectOneCall("ftell")
        .withParameter("stream", handleToFileInFlash)
       .andReturnValue(10);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_SET);

    /* Attempt to read 10 bytes but 0 returned.
     */
    mock("stdio").expectOneCall("fread")
        .withParameter("nmemb", 1)
        .withParameter("size", 10)
        .withParameter("stream", handleToFileInFlash)
        .andReturnValue(0);

    mock("stdio").expectOneCall("fclose")
       .withParameter("fp", handleToFileInFlash);

    std::string filename("cert.bin");
    std::string readString;
    CHECK_FALSE(m_Services->read(filename, &readString));
}

TEST(WidevineServices, ReadDeviceCertificateFromFlash_FseekToTheEndFails)
{
    FILE *handleToFileInFlash = (FILE *)0x0A0A;
    std::string filename("cert.bin");
    std::string readString;

    mock("stdio").expectOneCall("fopen")
        .withParameter("pathname", "/mnt/flash/cert.bin")
        .withParameter("mode", "r")
        .andReturnValue(handleToFileInFlash);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_END)
        .andReturnValue(-1);

    mock("stdio").expectOneCall("fclose")
       .withParameter("fp", handleToFileInFlash);

    CHECK_FALSE(m_Services->read(filename, &readString));
}


TEST(WidevineServices, ReadDeviceCertificateFromFlash_FtellFails)
{
    FILE *handleToFileInFlash = (FILE *)0x0A0A;
    std::string filename("cert.bin");
    std::string readString;

    mock("stdio").expectOneCall("fopen")
        .withParameter("pathname", "/mnt/flash/cert.bin")
        .withParameter("mode", "r")
        .andReturnValue(handleToFileInFlash);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_END);

    mock("stdio").expectOneCall("ftell")
        .withParameter("stream", handleToFileInFlash)
        .andReturnValue(-1);

    mock("stdio").expectOneCall("fclose")
       .withParameter("fp", handleToFileInFlash);

    CHECK_FALSE(m_Services->read(filename, &readString));
}

TEST(WidevineServices, ReadDeviceCertificateFromFlash_FileEmpty)
{
    FILE *handleToFileInFlash = (FILE *)0x0A0A;
    std::string filename("cert.bin");
    std::string readString;

    mock("stdio").expectOneCall("fopen")
        .withParameter("pathname", "/mnt/flash/cert.bin")
        .withParameter("mode", "r")
        .andReturnValue(handleToFileInFlash);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_END);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_SET);

    mock("stdio").expectOneCall("ftell")
        .withParameter("stream", handleToFileInFlash)
        .andReturnValue(0);

    mock("stdio").expectOneCall("fclose")
       .withParameter("fp", handleToFileInFlash);

    CHECK_FALSE(m_Services->read(filename, &readString));
}

TEST(WidevineServices, ReadDeviceCertificateFromFlash_FseekToTheBeginningFails)
{
    FILE *handleToFileInFlash = (FILE *)0x0A0A;
    std::string filename("cert.bin");
    std::string readString;

    mock("stdio").expectOneCall("fopen")
        .withParameter("pathname", "/mnt/flash/cert.bin")
        .withParameter("mode", "r")
        .andReturnValue(handleToFileInFlash);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_END);

    mock("stdio").expectOneCall("ftell")
        .withParameter("stream", handleToFileInFlash);

    mock("stdio").expectOneCall("fseek")
        .withParameter("stream", handleToFileInFlash)
        .withParameter("offset", 0)
        .withParameter("whence", SEEK_SET)
        .andReturnValue(-1);

    mock("stdio").expectOneCall("fclose")
       .withParameter("fp", handleToFileInFlash);

    CHECK_FALSE(m_Services->read(filename, &readString));
}
