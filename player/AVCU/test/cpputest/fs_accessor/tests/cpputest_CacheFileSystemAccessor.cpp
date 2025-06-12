#include "systemutil_api.fff.h"

#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"
#include <iostream>
#include <queue>
using namespace std;
#include "abr_wrapper_cache_file_system_accessor_impl.hpp"
#include "sam.h"

#define SAM_FILENAME "test_asset_file_name"


#define ROOT_PATH "a:\\root_dir"
#define GRANDPARENT_PATH ROOT_PATH"\\grandparent_dir"
#define PARENT_PATH GRANDPARENT_PATH"\\parent_dir"

#define FILENAME1 "str_file.STR"
#define FILENAME2 "dat_file.DAT"
#define FILENAME3 "strfile1.STR"
#define TEST_CACHE_PATH "A:\\cache"
#define TEST_MAP_FILE   "A:\\cache\\_NameMap.txt"
#define TEST_FILE_PATH(parent_path, filename) parent_path"\\"filename
#define TEST_MAP_ENTRY(parent_path, filename) "{\""parent_path"\\"filename"\",\""parent_path"\\"filename"\"}"

#define _4K (1 << 12)
#define ALIGNMENT_MASK(alignment) ((alignment) - 1)
#define ALIGN_UP_4K(val) (((uint64_t)(val) + ALIGNMENT_MASK(_4K)) & ~ALIGNMENT_MASK(_4K))
#define ALIGN_DOWN_4K(val) ((uint64_t)(val) & ~ALIGNMENT_MASK(_4K))
#define TEST_BUFFER_SZ (_4K * 3)
static int error;

class SamFileMock
{
    public:
#define SAM_FILEOBJ_MAGIC (0x38945016)
        SamFileMock(porting::string& filename,
                XLONG flags)
            : filename(filename)
            , magic(SAM_FILEOBJ_MAGIC)
            , fpos(0)
            , fsize(0)
            , flags(flags)
        {
#define SamFileMockMaxSz (16 * 1024)
            data = (XCHAR *)malloc(SamFileMockMaxSz);
        }

        ~SamFileMock()
        {
            free(data);
        }

        uint64_t addOffset(XLONG offset)
        {
            return (fpos += (uint64_t)offset);
        }

        porting::string filename;
        const XLONG magic;
        uint64_t fpos;
        uint64_t fsize;
        XLONG flags;
        XCHAR *data;
};

std::vector<SamFileMock *> *fileObjs;


int64_t XI64toInt64t(const XI64 & xi64)
{
    return ((int64_t)xi64.DontUseIt[0] << 32) | ((int64_t)xi64.DontUseIt[1]);
}

XI64 Int64tToXI64(const int64_t & int64)
{
    XI64 xi64;
    xi64.DontUseIt[0] = int64 >> 32;
    xi64.DontUseIt[1] = int64 & 0xffffffff;
    return xi64;
}

void XI64GetLong(const XI64* ptargetf, XLONG* phigh, XULONG* plow)
{
    /* 32-bit arch mock */
    *phigh = ptargetf->DontUseIt[0];
    *plow = ptargetf->DontUseIt[1];
}


void XI64SetLong(XI64* ptargetf, XLONG high, XULONG low)
{
    /* 32-bit arch mock */
    ptargetf->DontUseIt[0] = high;
    ptargetf->DontUseIt[1] = low;
}

static XLONG sam_initialised = 0;
XLONG SAM_InternalInit(XLONG InitMode)
{
    sam_initialised++;
    return mock().actualCall("SAM_InternalInit")
        .withIntParameter("InitMode", InitMode)
        .returnIntValueOrDefault(SAM_OK);
}

XLONG SAM_IsInitialised(void)
{
    return mock().actualCall("SAM_IsInitialised")
        .returnIntValueOrDefault(sam_initialised);
}

XSTATUS SAM_Terminate(void)
{
    if (sam_initialised > 0)
    {
        --sam_initialised;
        return mock().actualCall("SAM_Terminate")
            .returnIntValueOrDefault(SAM_OK);
    }
    else
    {
        return mock().actualCall("SAM_Terminate")
            .returnIntValueOrDefault(SAM_NOT_INITIALISED);
    }
}

XCHAR *sam_file_contents[2] = {NULL};
SAM_STATUS SAM_Open(XLONG client_id, XCHAR * samname, XLONG flags, XI64 *pfileSize, XLONG *sam_handle)
{
    SamFileMock *fileObj = NULL;
    /* search for samname in fileObj queue */
    porting::string filename = (char *)samname;
    for (std::vector<SamFileMock *>::iterator it = fileObjs->begin(); it != fileObjs->end(); ++it) {
        if (!(*it)->filename.compare(filename)) {
            fileObj = *it;
            break;
        }
    }

    if (!fileObj)
    {
        fileObj = new SamFileMock(filename, flags);

        fileObjs->push_back(fileObj); // push into queue for later cleanup in teardown()
    }


    *sam_handle = (XLONG)fileObj;
    fileObj->fpos = 0;

    if ((fileObj->flags & SAM_MODE_TRUNCATE) == SAM_MODE_TRUNCATE)
    {
            fileObj->fsize = 0;
    }

    return mock().actualCall("SAM_Open")
        .withParameter("client_id", client_id)
        .withStringParameter("samname", (const char *)samname)
        .withParameter("flags", flags)
        .withOutputParameterOfType("XI64", "pfileSize", pfileSize)
        .returnIntValueOrDefault(SAM_OK);
}

SAM_STATUS SAM_Close(XLONG client_id, XLONG sam_handle)
{
    SamFileMock *fileObj = (SamFileMock *)sam_handle;
    if (fileObj->magic == SAM_FILEOBJ_MAGIC)
    {
        return mock().actualCall("SAM_Close")
            .withParameter("client_id", client_id)
            .withParameter( "sam_handle", sam_handle)
            .returnIntValueOrDefault(SAM_OK);
    }
    else
    {
        return mock().actualCall("SAM_Close")
            .withParameter("client_id", client_id)
            .withParameter("sam_handle", sam_handle)
            .returnIntValueOrDefault(SAM_INVALID_HANDLE);
    }
}

SAM_STATUS SAM_Write(XLONG client_id, XLONG sam_handle, XCHAR * writebuffer, XLONG length_bytes, XLONG * bytes_written)
{
    SamFileMock *fileObj = (SamFileMock *)sam_handle;
    XLONG status = SAM_INVALID_HANDLE;
    do
    {
        if (fileObj->magic != SAM_FILEOBJ_MAGIC)
        {
            break;
        }
        else if ((fileObj->flags & SAM_MODE_VFS) && ((uint64_t)writebuffer & ALIGNMENT_MASK(_4K)))
        {
            status = SAM_INVALID_PARAMETERS;
            break;
        }
        else
        {
            memcpy(fileObj->data + fileObj->fpos, writebuffer, length_bytes);
            *bytes_written = length_bytes;
            fileObj->fpos += *bytes_written;
            if (fileObj->fpos > fileObj->fsize) fileObj->fsize = fileObj->fpos;
            status = SAM_OK;
        }
    } while(false);

    if (fileObj->filename == porting::string(TEST_MAP_FILE))
    {
        return mock().actualCall("SAM_Write")
            .withParameter("client_id", client_id)
            .withParameter("sam_handle", sam_handle)
            .withParameterOfType("XCHAR*", "writebuffer", writebuffer)
            .withParameter("length_bytes", length_bytes)
            .returnIntValueOrDefault(status);
    }

    return mock().actualCall("SAM_Write")
        .withParameter("client_id", client_id)
        .withParameter("sam_handle", sam_handle)
        .withParameter("writebuffer", writebuffer)
        .withParameter("length_bytes", length_bytes)
        .returnIntValueOrDefault(status);
}

SAM_STATUS SAM_Read(XLONG client_id, XLONG sam_handle, XCHAR *readbuffer, XLONG length_bytes, XLONG * bytes_read)
{
    SamFileMock *fileObj = (SamFileMock *)sam_handle;

    if ((fileObj->fpos + (uint64_t)length_bytes) > fileObj->fsize) length_bytes = (XLONG)(fileObj->fsize - fileObj->fpos);
    *bytes_read = length_bytes;
    memcpy(readbuffer, fileObj->data + fileObj->fpos, length_bytes);
    fileObj->fpos += length_bytes;

    return mock().actualCall("SAM_Read")
        .withParameter("client_id", client_id)
        .withParameter("sam_handle", sam_handle)
        .withParameter("readbuffer", readbuffer)
        .withParameter("length_bytes", length_bytes)
        .returnIntValueOrDefault(SAM_OK);
}

SAM_STATUS SAM_IsDir(XLONG client_id, XCHAR * directory_name, XBOOL * isDir)
{
//  *IsDir = (XBOOL)mock().getData("isDirectory").getIntValue();;
    return mock().actualCall("SAM_IsDir")
        .withParameter("client_id", client_id)
        .withStringParameter("directory_name", (const char *)directory_name)
        .withOutputParameter("isDir", isDir)
        .returnIntValueOrDefault(SAM_OK);
}

SAM_STATUS SAM_MkDir(XLONG client_id, XCHAR * directory_name)
{
    return mock().actualCall("SAM_MkDir")
        .withParameter("client_id", client_id)
        .withStringParameter("directory_name", (const char *)directory_name)
        .returnIntValueOrDefault(SAM_OK);
}

SAM_STATUS SAM_Seek(XLONG client_id, XLONG sam_handle, XI64 * offset, SAM_SEEK_MODE seek_mode, XI64 * new_offset)
{
    SamFileMock *fileObj = (SamFileMock *)sam_handle;
    fileObj->fpos = XI64toInt64t(*offset);
    if (fileObj->fpos > fileObj->fsize) fileObj->fsize = fileObj->fpos;
    *new_offset = *offset;
    return mock().actualCall("SAM_Seek")
        .withParameter("client_id", client_id)
        .withParameter("sam_handle", sam_handle)
        .withParameterOfType("XI64", "offset", offset)
        .withParameter("seek_mode", seek_mode)
        .returnIntValueOrDefault(SAM_OK);
}

SAM_STATUS SAM_GetSize(XLONG client_id, XLONG sam_handle, XI64 * new_offset)
{
    SamFileMock *fileObj = (SamFileMock *)sam_handle;
    XLONG status = SAM_INVALID_HANDLE;
    if (fileObj->magic == SAM_FILEOBJ_MAGIC)
    {
        XI64SetLong(new_offset, (XLONG)(fileObj->fsize >> 32), (XLONG)(fileObj->fsize & 0xffffffff));
        status = SAM_OK;
    }
    return mock().actualCall("SAM_GetSize")
        .withParameter("client_id", client_id)
        .withParameter("sam_handle", sam_handle)
        .returnIntValueOrDefault(status);
}

SAM_STATUS SAM_Truncate(XLONG client_id,XLONG sam_handle, XI64 * new_size)
{
    SamFileMock *fileObj = (SamFileMock *)sam_handle;

    mock().actualCall("SAM_Truncate")
        .withParameter("client_id", client_id)
        .withParameter("sam_handle", sam_handle)
        .withParameterOfType("XI64", "new_size", new_size);

    // If this is a VFS file we will align up the size
    if (fileObj->flags & SAM_MODE_VFS) {
        *new_size = Int64tToXI64(ALIGN_UP_4K(XI64toInt64t(*new_size)));
    }

    fileObj->fsize = XI64toInt64t(*new_size);

    if (fileObj->fpos > fileObj->fsize) fileObj->fsize = fileObj->fpos;

    return  SAM_OK;

}

SAM_STATUS SAM_Delete(_in_ XLONG client_id, _in_  XCHAR * samname)
{
    return mock().actualCall("SAM_Delete")
        .withParameter("client_id", client_id)
        .withStringParameter("samname", (const char *)samname)
        .returnUnsignedIntValueOrDefault(SAM_OK);
}

porting::vector<porting::string> f_files;



PUBFUNC SAM_STATUS SAM_Enumerate( _in_  XLONG client_id,_in_  XCHAR * root_search, _in_ XLONG match_flags,_in_  XCHAR * match_pattern,_in_  XLONG maxdepth,_in_  XLONG context,_in_	XTVENUMCB pxtvenumcb )
{


    for (porting::vector<porting::string>::iterator it = f_files.begin();
            it != f_files.end(); it++) {

        xtvfsStatusObject stat;
        // Truncate the filename to 8dot3 format
        size_t extension = it->rfind(".");
        // Take a copy of the old filename
        porting::string filenameToReturn = *it;

        porting::string newExtension = "";
        // Truncate the extension (if required)
        if (extension != porting::string::npos) {
            // extension is the position (counting from 0) of where the
            // last '.' is in the filename
            if (it->length() - extension > 4) {
                newExtension.assign(it->substr(extension, 2));
                newExtension.append("_1");
                filenameToReturn.replace(extension, filenameToReturn.length(), newExtension);
            } else {
                newExtension.assign(filenameToReturn.substr(extension, 4));
            }
        } else {
            extension = it->length();
        }
        // Truncate the filename (if required)
        if (extension > 8) {
            porting::string newFilename = it->substr(0, 6);
            char trunStr[3] = "_1";
            filenameToReturn.replace(0, filenameToReturn.length(), newFilename + porting::string(trunStr));
            filenameToReturn.append(newExtension);
        }

        snprintf(stat.filename, 15, "%s", filenameToReturn.c_str());

        pxtvenumcb((char *)filenameToReturn.c_str(), &stat);
    }

    return mock().actualCall("SAM_Enumerate")
        .withParameter("client_id", client_id)
        .withStringParameter("root_search", (const char *)root_search)
        .withParameter("match_flags", match_flags)
        .withStringParameter("match_pattern", (const char *)match_pattern)
        .withParameter("maxdepth", maxdepth)
        .withParameter("context", context)
        .returnUnsignedIntValueOrDefault(SAM_OK);
}

namespace AbrWrapper {


class XCHARSTARComparator : public MockNamedValueComparator
{
public:
    virtual bool isEqual(const void* object1, const void* object2)
    {
        const char *value1 = (const char *)object1;
        const char *value2 = (const char *)object2;
        return (0 == strcmp(value1, value2));
    }

    virtual SimpleString valueToString(const void* object)
    {
        return (const char *)object;
    }
};

class XLONGComparator : public MockNamedValueComparator
{
public:
    virtual bool isEqual(const void* object1, const void* object2)
    {
        const XLONG *xlong1 = (const XLONG *)object1;
        const XLONG *xlong2 = (const XLONG *)object2;
        return (*xlong1 == *xlong2);
    }

    virtual SimpleString valueToString(const void* object)
    {
        const XLONG *xlong = (const XLONG *)object;
        SimpleString value = StringFrom(*xlong);

        return value;
    }
};

class XI64Comparator : public MockNamedValueComparator
{
public:
    virtual bool isEqual(const void* object1, const void* object2)
    {
        const XI64 *  xi64[2] = { (const XI64 *)object1, (const XI64 *)object2 };
        return ((xi64[0]->DontUseIt[0] == xi64[1]->DontUseIt[0]) && (xi64[0]->DontUseIt[1] == xi64[1]->DontUseIt[1]));
    }

    virtual SimpleString valueToString(const void* object)
    {
        const XI64 *xi64 = (const XI64 *)object;
        SimpleString high = HexStringFrom(xi64->DontUseIt[0]);
        SimpleString low = HexStringFrom(xi64->DontUseIt[1]);

        return high + ":" + low;
    }
};

class XI64Copier : public MockNamedValueCopier
{
public:

    virtual void copy(void* out, const void* in)
    {
        *(XI64*)out = *(const XI64*)in;
    }
};



static unsigned char *unaligned_buf;
static unsigned char *src_buffer;
TEST_GROUP(CacheFileSystemAccessorTest)
{

    XI64Comparator xi64_comparator;
    XI64Copier xi64_copier;
    XLONGComparator xlong_comparator;
    XCHARSTARComparator xcharstar_comparator;

    CacheFileSystemAccessorImpl *m_fsAccess;

    void setup()
    {
        m_fsAccess = new CacheFileSystemAccessorImpl(TEST_CACHE_PATH);

        unsigned char signature[4] = {0xAC, 0xCE, 0x55, 0xED};
        fileObjs = new std::vector<SamFileMock *>;

        unaligned_buf = (unsigned char *)malloc(TEST_BUFFER_SZ + ALIGNMENT_MASK(_4K));
        src_buffer = (unsigned char *)ALIGN_UP_4K(unaligned_buf);

        SYSTEMUTIL_THR_MutexInit_fake.return_val = SYSTEMUTIL_STATUS_OK;

        memset(src_buffer, 0xFB, _4K * 3);
        memcpy(src_buffer + (_4K - 2), signature, sizeof(signature));
        memcpy(src_buffer + (2 * _4K - 2), signature, sizeof(signature));

        mock().installComparator("XI64", xi64_comparator);
        mock().installCopier("XI64", xi64_copier);
        mock().installComparator("XLONG", xlong_comparator);
        mock().installComparator("XCHAR*", xcharstar_comparator);
    }

    void teardown()
    {
        delete m_fsAccess;

        free(unaligned_buf);
        while (fileObjs->size() > 0)
        {
            SamFileMock *fileObj = fileObjs->back();
            delete fileObj;
            fileObjs->pop_back();
        }
        delete fileObjs;
        mock().checkExpectations();
        mock().clear(); // not needed when using MockSupportPlugin
        mock().removeAllComparatorsAndCopiers();
        f_files.clear();
        porting::vector<porting::string> empty_files;
        f_files.swap(empty_files);
    }



    void expectFileOpen(
            const char * fullPath,
            XI64 * fileSize,
            XLONG flags,
            bool directoryExists,
            porting::string currentMapFileContent,
            porting::string mapFileContentPostWrite)
    {
        static XBOOL is_a_directory = XTRUE;
        static XBOOL is_not_a_directory = XFALSE;

        mock().strictOrder();

        expectMapFileToBeLoaded(currentMapFileContent.length());
        mock()
            .expectOneCall("SAM_IsDir")
            .withOutputParameterReturning("isDir", &is_a_directory, sizeof(is_a_directory))
            .withParameter("client_id", 1)
            .withStringParameter("directory_name", ROOT_PATH)
            .andReturnValue(SAM_OK);

        mock().expectNoCall("SAM_MkDir");

        if (!directoryExists) {
            mock()
                .expectOneCall("SAM_IsDir")
                .withOutputParameterReturning("isDir", &is_not_a_directory, sizeof(is_not_a_directory))
                .withParameter("client_id", 1)
                .withStringParameter("directory_name", GRANDPARENT_PATH)
                .andReturnValue(SAM_OK);

            mock()
                .expectOneCall("SAM_MkDir")
                .withParameter("client_id", 1)
                .withStringParameter("directory_name", GRANDPARENT_PATH)
                .andReturnValue(SAM_OK);

            mock()
                .expectOneCall("SAM_IsDir")
                .withOutputParameterReturning("isDir", &is_not_a_directory, sizeof(is_not_a_directory))
                .withParameter("client_id", 1)
                .withStringParameter("directory_name", PARENT_PATH)
                .andReturnValue(SAM_OK);

            mock()
                .expectOneCall("SAM_MkDir")
                .withParameter("client_id", 1)
                .withStringParameter("directory_name", PARENT_PATH)
                .andReturnValue(SAM_OK);

        } else {

            mock()
                .expectOneCall("SAM_IsDir")
                .withOutputParameterReturning("isDir", &is_a_directory, sizeof(is_a_directory))
                .withParameter("client_id", 1)
                .withStringParameter("directory_name", GRANDPARENT_PATH)
                .andReturnValue(SAM_OK);

            mock()
                .expectOneCall("SAM_IsDir")
                .withOutputParameterReturning("isDir", &is_a_directory, sizeof(is_a_directory))
                .withParameter("client_id", 1)
                .withStringParameter("directory_name", PARENT_PATH)
                .andReturnValue(SAM_OK);

            mock().expectNoCall("SAM_MkDir");

        }

        mock()
            .expectOneCall("SAM_Open")
            .withParameter("client_id", 1)
            .withParameter("samname",fullPath)
            .withParameter("flags", flags)
            .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)fileSize)
            .andReturnValue(SAM_OK);

        expectMapFileToBeWrittenToDisk(mapFileContentPostWrite);
    }

    SamFileMock *prepareMapFile(porting::string fileContent)
    {
        porting::string fileName = TEST_MAP_FILE;

        SamFileMock *fileObj = new SamFileMock(fileName, (XLONG)0);

        memcpy(fileObj->data, fileContent.c_str(), fileContent.length());
        fileObj->fpos  = fileContent.length();
        fileObj->fsize = fileContent.length();

        fileObjs->push_back(fileObj);

        return fileObj;
    }

    void expectMapFileToBeLoaded(uint32_t expectedSizeOfMapFile = 0u)
    {
        static XI64 expectedfileSize;

        porting::string filename = TEST_MAP_FILE;
        SamFileMock *fileObj = NULL;

        for (std::vector<SamFileMock *>::iterator it = fileObjs->begin(); it != fileObjs->end(); ++it) {
            if (!(*it)->filename.compare(filename)) {
                fileObj = *it;
                break;
            }
        }

        if (!fileObj)
        {
            fileObj = new SamFileMock(filename, (XLONG)0);
            fileObjs->push_back(fileObj);
        }

        mock()
            .expectOneCall("SAM_Open")
            .withParameter("client_id", 1)
            .withParameter("samname", TEST_MAP_FILE)
            .withParameter("flags", SAM_MODE_RD_ONLY)
            .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)&expectedfileSize)
            .andReturnValue(SAM_OK);

        mock()
            .expectOneCall("SAM_Read")
            .withParameter("client_id", 1)
            .withParameter("sam_handle", (XLONG)fileObj)
            .withParameter("length_bytes", expectedSizeOfMapFile)
            .ignoreOtherParameters();

        mock()
            .expectOneCall("SAM_Close")
            .withParameter("client_id", 1)
            .withParameter("sam_handle", (XLONG)fileObj);
    }

    void expectMapFileToBeWrittenToDisk(porting::string expectedData)
    {
        static XI64 expectedfileSize;

        porting::string filename = TEST_MAP_FILE;
        SamFileMock *fileObj = NULL;

        for (std::vector<SamFileMock *>::iterator it = fileObjs->begin(); it != fileObjs->end(); ++it) {
            if (!(*it)->filename.compare(filename)) {
                fileObj = *it;
                break;
            }
        }

        if (!fileObj)
        {
            fileObj = new SamFileMock(filename, (XLONG)0);
            fileObjs->push_back(fileObj);
        }

        mock()
            .expectOneCall("SAM_Open")
            .withParameter("client_id", 1)
            .withParameter("samname", TEST_MAP_FILE)
            .withParameter("flags", (SAM_MODE_CREATE | SAM_MODE_WRITE | SAM_MODE_DFS | SAM_MODE_WR_ONLY | SAM_MODE_TRUNCATE))
            .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)&expectedfileSize)
            .andReturnValue(SAM_OK);

        if (expectedData.length() > 0)
        {
            mock()
                .expectOneCall("SAM_Write")
                .withParameter("client_id", 1)
                .withParameter("sam_handle", (XLONG)fileObj)
                .withParameter("length_bytes", expectedData.length())
                .withParameterOfType("XCHAR*", "writebuffer", (const void *)expectedData.c_str());
        }

        mock()
            .expectOneCall("SAM_Close")
            .withParameter("client_id", 1)
            .withParameter("sam_handle", (XLONG)fileObj);

    }

    void expectSeek(
            CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle,
            XI64 * offset)
    {
        // Seek checks the file size
        mock()
            .expectOneCall("SAM_GetSize")
            .withParameter("client_id", 1)
            .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle))
            .andReturnValue(SAM_OK);
        mock()
            .expectOneCall("SAM_Seek")
            .withParameter("client_id", 1)
            .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle))
            .withParameterOfType("XI64", "offset", (const void *)offset)
            .withParameter("seek_mode", SAM_SEEK_MODE_SET)
            .andReturnValue(SAM_OK);
    }

    XLONG SAM_HANDLE(CacheFileSystemAccessor::ACCESSOR_HANDLE accessor) {
        return (((CacheFileSystemAccessorImpl::sam_attr *)accessor)->m_handle);
    }
};

TEST(CacheFileSystemAccessorTest, OpenFileCreateMode)
{
    XI64Comparator xi64_comparator;
    XLONGComparator xlong_comparator;
    mock().installComparator("XI64", xi64_comparator);
    mock().installComparator("XLONG", xlong_comparator);
    XLONG sam_flags_dfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_DFS;
    XLONG sam_flags_vfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_VFS;

    XI64 expectedfileSize;
    XI64SetLong(&expectedfileSize, 0x01234567, 0x89ABCDEF);

    // Expect the filename to be truncated to 8dot3 format
    porting::string mapFilePostWrite1 = "{\"test_f_1.S_1\",\"test_file1.STRtoolong\"}";
    expectMapFileToBeLoaded();
    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", "test_f_1.S_1")
        // This file will be opened in "DFS" mode since the extension does not match "STR" when truncated
        .withParameter("flags", sam_flags_dfs)
        .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)&expectedfileSize)
        .andReturnValue(SAM_OK);
    expectMapFileToBeWrittenToDisk(mapFilePostWrite1);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle1 = m_fsAccess->open("test_file1.STRtoolong", &error);
    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->magic, SAM_FILEOBJ_MAGIC);

    porting::string mapFilePostWrite2 = "{\"test_f_1\",\"test_file2\"}{\"test_f_1.S_1\",\"test_file1.STRtoolong\"}";
    expectMapFileToBeLoaded(mapFilePostWrite1.length());
    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", "test_f_1")
        .withParameter("flags", sam_flags_dfs)
        .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)&expectedfileSize)
        .andReturnValue(SAM_OK);
    expectMapFileToBeWrittenToDisk(mapFilePostWrite2);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle2 = m_fsAccess->open("test_file2", &error);
    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->magic, SAM_FILEOBJ_MAGIC);
    CHECK(fsAccessorHandle1 != fsAccessorHandle2);

    porting::string mapFilePostWrite3 = "{\"test_f_1\",\"test_file2\"}{\"test_f_1.STR\",\"test_file3.STR\"}{\"test_f_1.S_1\",\"test_file1.STRtoolong\"}";
    expectMapFileToBeLoaded(mapFilePostWrite2.length());
    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", "test_f_1.STR")
        .withParameter("flags", sam_flags_vfs)
        .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)&expectedfileSize)
        .andReturnValue(SAM_OK);
    expectMapFileToBeWrittenToDisk(mapFilePostWrite3);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle3 = m_fsAccess->open("test_file3.STR", &error);
    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle3))->magic, SAM_FILEOBJ_MAGIC);
    CHECK(fsAccessorHandle1 != fsAccessorHandle3);

    porting::string mapFilePostWrite4 = "{\"test_f_1\",\"test_file2\"}{\"test_f_1.STR\",\"test_file3.STR\"}{\"test_f_1.S_1\",\"test_file1.STRtoolong\"}{\"test_f_2\",\"test_file4\"}";
    expectMapFileToBeLoaded(mapFilePostWrite3.length());
    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", "test_f_2")
        .withParameter("flags", sam_flags_dfs)
        .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)&expectedfileSize)
        .andReturnValue(SAM_OK);
    expectMapFileToBeWrittenToDisk(mapFilePostWrite4);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle4 = m_fsAccess->open("test_file4", &error);

    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle4))->magic, SAM_FILEOBJ_MAGIC);
    CHECK(fsAccessorHandle1 != fsAccessorHandle4);

    porting::string mapFilePostWrite5 = "{\"new_file\",\"new_file\"}" + mapFilePostWrite4;
    expectMapFileToBeLoaded(mapFilePostWrite4.length());
    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", "new_file")
        .withParameter("flags", sam_flags_dfs)
        .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)&expectedfileSize)
        .andReturnValue(SAM_OK);
    expectMapFileToBeWrittenToDisk(mapFilePostWrite5);

    CacheFileSystemAccessorImpl *fsAccessObj = new CacheFileSystemAccessorImpl(TEST_CACHE_PATH);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle5 = fsAccessObj->open("new_file", &error);

    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle5))->magic, SAM_FILEOBJ_MAGIC);
    CHECK(fsAccessorHandle1 != fsAccessorHandle5);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle5));

    fsAccessObj->close(fsAccessorHandle5);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle3));

    m_fsAccess->close(fsAccessorHandle3);

    expectMapFileToBeLoaded(mapFilePostWrite5.length());
    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", "test_f_1.STR")
        .withParameter("flags", sam_flags_vfs)
        .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)&expectedfileSize)
        .andReturnValue(SAM_OK);
    expectMapFileToBeWrittenToDisk(mapFilePostWrite5);

    fsAccessorHandle3 = m_fsAccess->open("test_file3.STR", &error);
    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle3))->magic, SAM_FILEOBJ_MAGIC);
    CHECK(fsAccessorHandle1 != fsAccessorHandle3);

    expectMapFileToBeLoaded(mapFilePostWrite5.length());
    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", "new_file")
        .withParameter("flags", sam_flags_dfs)
        .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)&expectedfileSize)
        .andReturnValue(SAM_OK);
    expectMapFileToBeWrittenToDisk(mapFilePostWrite5);

    fsAccessorHandle5 = fsAccessObj->open("new_file", &error);

    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle5))->magic, SAM_FILEOBJ_MAGIC);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle5));

    fsAccessObj->close(fsAccessorHandle5);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle3));

    m_fsAccess->close(fsAccessorHandle3);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2));

    m_fsAccess->close(fsAccessorHandle2);


    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1));

    m_fsAccess->close(fsAccessorHandle1);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle4));

    m_fsAccess->close(fsAccessorHandle4);

    delete fsAccessObj;
}

TEST(CacheFileSystemAccessorTest, OpenFileReadOnly)
{
    XLONG sam_flags_vfs = SAM_MODE_RD_ONLY | SAM_MODE_VFS;

    static XBOOL is_a_directory = XTRUE;
    static XBOOL is_not_a_directory = XFALSE;

    mock().strictOrder();

    // Attempt to open a file in a folder that does not exist - expext a failure
    // with no call to the SAM API
    expectMapFileToBeLoaded();
    mock()
        .expectOneCall("SAM_IsDir")
        .withOutputParameterReturning("isDir", &is_not_a_directory, sizeof(is_not_a_directory))
        .withParameter("client_id", 1)
        .withStringParameter("directory_name", "A:\\PathDoesNotExist")
        .andReturnValue(SAM_OK);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle = m_fsAccess->open("A:\\PathDoesNotExist\\FileDoesNotExist.STR", &error, CacheFileSystemAccessor::READ_ONLY);

    mock().checkExpectations();
    POINTERS_EQUAL(NULL, fsAccessorHandle);

    // Attempt to open a file that does not exist in a folder that does exist - expect
    // a call to the SAM API and a failure.
    expectMapFileToBeLoaded();
    mock()
        .expectOneCall("SAM_IsDir")
        .withOutputParameterReturning("isDir", &is_a_directory, sizeof(is_a_directory))
        .withParameter("client_id", 1)
        .withStringParameter("directory_name", "A:\\PathDoesExist")
        .andReturnValue(SAM_OK);

    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", "A:\\PathDoesExist\\FileDo_1.STR")
        .withParameter("flags", sam_flags_vfs)
        .ignoreOtherParameters()
        .andReturnValue(SAM_INVALID_PATH);

    fsAccessorHandle = m_fsAccess->open("A:\\PathDoesExist\\FileDoesNotExist.STR", &error, CacheFileSystemAccessor::READ_ONLY);

    mock().checkExpectations();
    POINTERS_EQUAL(NULL, fsAccessorHandle);

    // Attempt to open a file that does exist - expect a call to the SAM API and success.
    expectMapFileToBeLoaded();
    mock()
        .expectOneCall("SAM_IsDir")
        .withOutputParameterReturning("isDir", &is_a_directory, sizeof(is_a_directory))
        .withParameter("client_id", 1)
        .withStringParameter("directory_name", "A:\\PathDoesExist")
        .andReturnValue(SAM_OK);

    // The FS accessor with truncate this filename to FileDo_1.STR.
    //
    // In real-world usage this shouldn't be an issue though since the only non 8.3 file we
    // expect to open will be licence file.
    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", "A:\\PathDoesExist\\FileDo_1.STR")
        .withParameter("flags", sam_flags_vfs)
        .ignoreOtherParameters()
        .andReturnValue(SAM_OK);

    porting::string expectedData = "{\"A:\\PathDoesExist\\FileDo_1.STR\",\"A:\\PathDoesExist\\FileDoesExist.STR\"}";
    expectMapFileToBeWrittenToDisk(expectedData);
    fsAccessorHandle = m_fsAccess->open("A:\\PathDoesExist\\FileDoesExist.STR", &error, CacheFileSystemAccessor::READ_ONLY);

    mock().checkExpectations();
    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle))->magic, SAM_FILEOBJ_MAGIC);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle));

    m_fsAccess->close(fsAccessorHandle);
}

// Test to validate the file offsets during write
TEST(CacheFileSystemAccessorTest, ValidateFileOffsetWhileWriting)
{
    XI64 expectedfileSize;
    XI64SetLong(&expectedfileSize, 0x01234567, 0x89ABCDEF);
    XLONG sam_flags_vfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_VFS;

    mock().strictOrder();

    porting::string mapFilePostWrite1 = TEST_MAP_ENTRY(PARENT_PATH, FILENAME1);
    expectFileOpen(TEST_FILE_PATH(PARENT_PATH, FILENAME1), &expectedfileSize, sam_flags_vfs, false, "", mapFilePostWrite1);

    porting::string mapFilePostWrite2 = mapFilePostWrite1 + TEST_MAP_ENTRY(PARENT_PATH, FILENAME3);
    expectFileOpen(TEST_FILE_PATH(PARENT_PATH, FILENAME3), &expectedfileSize, sam_flags_vfs, false, mapFilePostWrite1, mapFilePostWrite2);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle1 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME1), &error);
    sam_file_contents[0] = ((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->data;

    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->magic, SAM_FILEOBJ_MAGIC);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle2 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME3), &error);
    sam_file_contents[1] = ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->data;

    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->magic, SAM_FILEOBJ_MAGIC);

    XCHAR *pFileContents = sam_file_contents[0];
    XCHAR *pFileContents1 = sam_file_contents[1];

    uint32_t buffer_sz = _4K + 32, written;
    // Attempt to write less than a block of data without the EOF flag being set.
    // Expect no call to the SAM API to have been made and a size of 0 to be returned.
    written = m_fsAccess->write(fsAccessorHandle1, src_buffer, 1024);
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle1), 0);

    CHECK_EQUAL(0, written);

    mock().checkExpectations();

    unsigned char *buffer = (unsigned char *)malloc(TEST_BUFFER_SZ + ALIGNMENT_MASK(_4K));
    unsigned char *temp_buffer = (unsigned char *)ALIGN_UP_4K(buffer);

    memset(&buffer[0], 0, (TEST_BUFFER_SZ + ALIGNMENT_MASK(_4K)));

    // Attempt to write 4K block of data without the EOF flag being set.
    mock()
        .expectOneCall("SAM_Write")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2))
        .withParameter("writebuffer", temp_buffer)
        .withParameter("length_bytes", (uint32_t)ALIGN_DOWN_4K(buffer_sz))
        .andReturnValue(SAM_OK);

    memset(&temp_buffer[0], 0xCC, _4K+32);
    written = m_fsAccess->write(fsAccessorHandle2, temp_buffer, _4K+32);
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle2), _4K);
    CHECK_EQUAL(_4K, written);
    MEMCMP_EQUAL(pFileContents1, temp_buffer, written);

    // file 1 offset is still 0
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle1), 0);

    mock().checkExpectations();

    // Attempt to write 4K block of data without the EOF flag being set.
    mock()
        .expectOneCall("SAM_Write")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("writebuffer", src_buffer)
        .withParameter("length_bytes", (uint32_t)ALIGN_DOWN_4K(2*_4K+32))
        .andReturnValue(SAM_OK);

    memset(&src_buffer[0], 0xAA, _4K*2+32);
    written = m_fsAccess->write(fsAccessorHandle1, src_buffer, _4K*2+32);
    CHECK_EQUAL(_4K*2, written);
    MEMCMP_EQUAL(pFileContents, src_buffer, written);
    // file 1 offset is still at 8K
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle1), _4K*2);
    // file 2 offset is still at 4K
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle2), _4K);

    mock().checkExpectations();

    // Attempt to write less than a block of data without the EOF flag being set.
    // Expect no call to the SAM API to have been made and a size of 0 to be returned.
    written = m_fsAccess->write(fsAccessorHandle2, temp_buffer, 1024);
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle2), _4K);

    CHECK_EQUAL(0, written);

    mock().checkExpectations();

    free(buffer);

    mock().checkExpectations();

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1));

    m_fsAccess->close(fsAccessorHandle1);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2));

    m_fsAccess->close(fsAccessorHandle2);

    mock().checkExpectations();

}

// Test to validate the file offsets during read
TEST(CacheFileSystemAccessorTest, ValidateFileOffsetWhileReading)
{
    unsigned char *pbuf = src_buffer;
    XI64 expectedfileSize;
    XI64SetLong(&expectedfileSize, 0, 12 * _4K);
    XLONG sam_flags_vfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_VFS;
    unsigned char *buffer = (unsigned char *)malloc(TEST_BUFFER_SZ + ALIGNMENT_MASK(_4K));
    unsigned char *temp_buffer = (unsigned char *)ALIGN_UP_4K(buffer);

    porting::string mapFilePostWrite1 = TEST_MAP_ENTRY(PARENT_PATH, FILENAME1);
    expectFileOpen(TEST_FILE_PATH(PARENT_PATH, FILENAME1), &expectedfileSize, sam_flags_vfs, true, "", mapFilePostWrite1);

    porting::string mapFilePostWrite2 = mapFilePostWrite1 + TEST_MAP_ENTRY(PARENT_PATH, FILENAME3);
    expectFileOpen(TEST_FILE_PATH(PARENT_PATH, FILENAME3), &expectedfileSize, sam_flags_vfs, true, mapFilePostWrite1, mapFilePostWrite2);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle1 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME1), &error);
    sam_file_contents[0] = ((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->data;

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle2 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME3), &error);
    sam_file_contents[1] = ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->data;

    /* clear src_buffer */
    memset(src_buffer, 0, _4K * 3);
    /* restore pbuf */
    pbuf = src_buffer;

    /* clear src_buffer for second file */
    memset(temp_buffer, 0, _4K * 3);

    // Initialize file data
    ((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->fsize = SamFileMockMaxSz ;
    for (int i = 0; i < SamFileMockMaxSz ; i++) {
        ((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->data[i] = (char)i;
    }

     // Initialize file data
    ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->fsize = SamFileMockMaxSz ;
    for (int i = 0; i < SamFileMockMaxSz ; i++) {
        ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->data[i] = 0xAA;
    }

    // Attempt to read into a buffer that is smaller than the alignment constraint
    // Should file without calling the SAM API
    int32_t read = m_fsAccess->read(fsAccessorHandle1, &pbuf, 100, 1000);
    CHECK_EQUAL(-1, read);
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle1), 0);

    mock().checkExpectations();

    // Attempt to read 4K into a buffer and validate the same
    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2))
        .withParameter("readbuffer", temp_buffer)
        .withParameter("length_bytes", _4K)
        .andReturnValue(SAM_OK);

    read = m_fsAccess->read(fsAccessorHandle2, &temp_buffer, _4K, _4K*3);
    CHECK_EQUAL(_4K, read);
    MEMCMP_EQUAL(sam_file_contents[1], temp_buffer, read);
    // file 2 is  at offset 4K after read
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle2), _4K);
    // file 1 is still at offset 0
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle1), 0);

    mock().checkExpectations();

    // Attempt to read 8K for file 1 to a buffer and validate the same
    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("readbuffer", src_buffer)
        .withParameter("length_bytes", _4K*2)
        .andReturnValue(SAM_OK);

    read = m_fsAccess->read(fsAccessorHandle1, &src_buffer, _4K*2, _4K*3);
    CHECK_EQUAL(_4K*2, read);
    MEMCMP_EQUAL(sam_file_contents[0], src_buffer, read);
    // file 1 is at offset _8K after read
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle1), _4K*2);

    // file 2 is still at offset _4K
    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle2), _4K);

    mock().checkExpectations();

    free(buffer);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1));

    m_fsAccess->close(fsAccessorHandle1);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2));

    m_fsAccess->close(fsAccessorHandle2);

}

TEST(CacheFileSystemAccessorTest, WriteFileWithAlignmentConstraints)
{
    unsigned char *pbuf = src_buffer;
    XI64 expectedfileSize, expectedSeekOffset;
    XI64SetLong(&expectedfileSize, 0x01234567, 0x89ABCDEF);
    XLONG sam_flags_vfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_VFS;

    mock().strictOrder();

    porting::string mapFilePostWrite1 = TEST_MAP_ENTRY(PARENT_PATH, FILENAME1);
    expectFileOpen( TEST_FILE_PATH(PARENT_PATH, FILENAME1), &expectedfileSize, sam_flags_vfs, false, "", mapFilePostWrite1);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle1 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME1), &error);
    sam_file_contents[0] = ((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->data;

    XCHAR *pFileContents = sam_file_contents[0];

    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->magic, SAM_FILEOBJ_MAGIC);


    uint32_t buffer_sz = _4K + 32, written;
    // Attempt to write less than a block of data without the EOF flag being set.
    // Expect no call to the SAM API to have been made and a size of 0 to be returned.
    written = m_fsAccess->write(fsAccessorHandle1, src_buffer, 1024);

    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle1), 0);

    CHECK_EQUAL(0, written);

    mock().checkExpectations();


    mock()
        .expectOneCall("SAM_Write")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("writebuffer", pbuf)
        .withParameter("length_bytes", (uint32_t)ALIGN_DOWN_4K(buffer_sz))
        .andReturnValue(SAM_OK);

    written = m_fsAccess->write(fsAccessorHandle1, src_buffer, buffer_sz);

    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle1), (uint64_t)_4K);

    CHECK_EQUAL(_4K, written);

    pbuf += written;
    buffer_sz = _4K;

    mock()
        .expectOneCall("SAM_Write")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("writebuffer", pbuf)
        .withParameter("length_bytes", (uint32_t)ALIGN_DOWN_4K(buffer_sz))
        .andReturnValue(SAM_OK);

    written = m_fsAccess->write(fsAccessorHandle1, pbuf, buffer_sz);

    CHECK_EQUAL(m_fsAccess->tell(fsAccessorHandle1), (uint64_t)_4K * 2);

    CHECK_EQUAL(written, buffer_sz);

    pbuf += written;
    buffer_sz = 32;

    // Write is less than a block in size, so we expect that the write
    // will be done from an internal buffer in the fsAccessor class in
    // order to avoid an out of bounds access in the write buffer
    mock()
        .expectOneCall("SAM_Write")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("length_bytes", (uint32_t)ALIGN_UP_4K(buffer_sz))
        .ignoreOtherParameters()
        .andReturnValue(SAM_OK);

    written = m_fsAccess->write(fsAccessorHandle1, pbuf, buffer_sz, true);

    CHECK_EQUAL(written, buffer_sz);

    // We have now written 3k, so this is where our file pointer should end up
    CHECK_EQUAL((uint64_t)_4K * 3, m_fsAccess->tell(fsAccessorHandle1));

    MEMCMP_EQUAL(pFileContents, src_buffer, _4K * 2 + 32);

    /* now blit over last 32 bytes to test seek back and a rewrite */
    memset(pFileContents + _4K * 2, 0x00, 32);

    XI64SetLong(&expectedSeekOffset, 0x0, 2 * _4K);

    expectSeek(fsAccessorHandle1, &expectedSeekOffset);

    int seek = m_fsAccess->seek(fsAccessorHandle1, _4K + 1, CacheFileSystemAccessor::WRITE_ORIGIN_BEGIN);

    CHECK_EQUAL(0, seek);

    /* repeat end-of-file write after seeking to last 4K boundary */
    buffer_sz = 32;

    //  The write will again come from the internal buffer
    mock()
        .expectOneCall("SAM_Write")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("length_bytes", (uint32_t)ALIGN_UP_4K(buffer_sz))
        .ignoreOtherParameters()
        .andReturnValue(SAM_OK);

    written = m_fsAccess->write(fsAccessorHandle1, pbuf, buffer_sz, true);

    // We have now written 3k, so this is where our file pointer should end up
    CHECK_EQUAL((uint64_t)_4K * 3, m_fsAccess->tell(fsAccessorHandle1));

    CHECK_EQUAL(written, buffer_sz);

    MEMCMP_EQUAL(pFileContents, src_buffer, _4K * 2 + 32);

    // Now seek to after the previous write - we should end up at the start of the
    // next block.
    XI64SetLong(&expectedSeekOffset, 0x0, _4K * 3);

    expectSeek(fsAccessorHandle1, &expectedSeekOffset);

    seek = m_fsAccess->seek(fsAccessorHandle1, _4K * 2 + 32, CacheFileSystemAccessor::WRITE_ORIGIN_BEGIN);
    CHECK_EQUAL(_4K * 3, m_fsAccess->tell(fsAccessorHandle1));

    // Now one more write, this time for EOF condition with a buffer size that
    // is greater than the block size and not an integer multiple of the block
    // size.
    XI64SetLong(&expectedSeekOffset, 0x0, 0x0);

    expectSeek(fsAccessorHandle1, &expectedSeekOffset);

    // Seek back to the start of the file
    seek = m_fsAccess->seek(fsAccessorHandle1, 0, CacheFileSystemAccessor::WRITE_ORIGIN_BEGIN);
    CHECK_EQUAL(0, m_fsAccess->tell(fsAccessorHandle1));

    mock().checkExpectations();

    // [WRITE_ORIGIN_CUR] Attempt to seek beyond file boundaries 
    expectSeek(fsAccessorHandle1, &expectedSeekOffset);

    seek = m_fsAccess->seek(fsAccessorHandle1, -20, CacheFileSystemAccessor::WRITE_ORIGIN_CUR);
    CHECK_EQUAL(0, m_fsAccess->tell(fsAccessorHandle1));

    mock().checkExpectations();

    // [WRITE_ORIGIN_BEGIN] Attempt to seek beyond file boundaries 
    expectSeek(fsAccessorHandle1, &expectedSeekOffset);

    seek = m_fsAccess->seek(fsAccessorHandle1, -20, CacheFileSystemAccessor::WRITE_ORIGIN_BEGIN);
    CHECK_EQUAL(0, m_fsAccess->tell(fsAccessorHandle1));

    mock().checkExpectations();

    // [WRITE_ORIGIN_END] Attempt to seek beyond file boundaries 
    expectSeek(fsAccessorHandle1, &expectedSeekOffset);

    seek = m_fsAccess->seek(fsAccessorHandle1, -400000, CacheFileSystemAccessor::WRITE_ORIGIN_END);
    CHECK_EQUAL(0, m_fsAccess->tell(fsAccessorHandle1));

    mock().checkExpectations();

    // [READ_ORIGIN_CUR] Attempt to seek beyond file boundaries 
    expectSeek(fsAccessorHandle1, &expectedSeekOffset);

    seek = m_fsAccess->seek(fsAccessorHandle1, -20, CacheFileSystemAccessor::READ_ORIGIN_CUR);
    CHECK_EQUAL(0, m_fsAccess->tell(fsAccessorHandle1));

    mock().checkExpectations();

    // [READ_ORIGIN_BEGIN] Attempt to seek beyond file boundaries 
    expectSeek(fsAccessorHandle1, &expectedSeekOffset);

    seek = m_fsAccess->seek(fsAccessorHandle1, -20, CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    CHECK_EQUAL(0, m_fsAccess->tell(fsAccessorHandle1));

    mock().checkExpectations();

    // [READ_ORIGIN_END] Attempt to seek beyond file boundaries 
    expectSeek(fsAccessorHandle1, &expectedSeekOffset);

    seek = m_fsAccess->seek(fsAccessorHandle1, -400000, CacheFileSystemAccessor::READ_ORIGIN_END);
    CHECK_EQUAL(0, m_fsAccess->tell(fsAccessorHandle1));

    mock().checkExpectations();

    buffer_sz = _4K * 2 + 32;

    memset(pFileContents, 0xAA, _4K * 2 + 32);
    pbuf = src_buffer;

    // We expect two write calls, the first being for the main block of
    // data and the second being for the leftovers
    mock()
        .expectOneCall("SAM_Write")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("writebuffer", pbuf)
        .withParameter("length_bytes", (uint32_t)ALIGN_DOWN_4K(buffer_sz))
        .andReturnValue(SAM_OK);


    //  The write will again come from the internal buffer
    mock()
        .expectOneCall("SAM_Write")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("length_bytes", _4K)
        .ignoreOtherParameters()
        .andReturnValue(SAM_OK);

    written = m_fsAccess->write(fsAccessorHandle1, pbuf, buffer_sz, true);
    CHECK_EQUAL(written, buffer_sz);

    MEMCMP_EQUAL(pFileContents, src_buffer, _4K * 2 + 32);


    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1));

    m_fsAccess->close(fsAccessorHandle1);

}

TEST(CacheFileSystemAccessorTest, WriteFileWithoutAlignmentContstraints)
{
    unsigned char *pbuf = src_buffer;
    XI64 expectedfileSize, expectedSeekOffset;
    XI64SetLong(&expectedfileSize, 0x01234567, 0x89ABCDEF);
    XLONG sam_flags_dfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_DFS;

    mock().strictOrder();

    porting::string mapFilePostWrite1 = TEST_MAP_ENTRY(PARENT_PATH, FILENAME2);
    expectFileOpen( TEST_FILE_PATH(PARENT_PATH, FILENAME2), &expectedfileSize, sam_flags_dfs, true, "", mapFilePostWrite1);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle2 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME2), &error);
    sam_file_contents[0] = ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->data;

    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->magic, SAM_FILEOBJ_MAGIC);

    XCHAR *pFileContents = sam_file_contents[0];

    // Write a buffer that is larger than the block size and not an
    // integer multiple of the block size - expect this to succeed with
    // a single write.
    uint32_t buffer_sz = _4K + 32, written;

    mock()
        .expectOneCall("SAM_Write")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2))
        .withParameter("writebuffer", pbuf)
        .withParameter("length_bytes", buffer_sz)
        .andReturnValue(SAM_OK);

    written = m_fsAccess->write(fsAccessorHandle2, src_buffer, buffer_sz);

    CHECK_EQUAL(buffer_sz, written);

    MEMCMP_EQUAL(pFileContents, src_buffer, buffer_sz);

    // Expect tell to give us the offset equal to the number of bytes
    // we have just written.
    CHECK_EQUAL(buffer_sz, m_fsAccess->tell(fsAccessorHandle2));

    // Seek to a point not aligned to a block
    XI64SetLong(&expectedSeekOffset, 0x0, 2 * _4K - 1024);
    expectSeek(fsAccessorHandle2, &expectedSeekOffset);

    // Seek back to the start of the file
    int seek = m_fsAccess->seek(fsAccessorHandle2, 2 * _4K - 1024, CacheFileSystemAccessor::WRITE_ORIGIN_BEGIN);
    CHECK_EQUAL(0, seek);

    // Expect to tell to give us the offset where we've just seeked to
    CHECK_EQUAL(2 * _4K - 1024, m_fsAccess->tell(fsAccessorHandle2));
    // Write some data
    buffer_sz = 3096;
    memset(pFileContents + (2 * _4K - 1024), 0xAA, buffer_sz);

    mock()
        .expectOneCall("SAM_Write")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2))
        .withParameter("writebuffer", pbuf)
        .withParameter("length_bytes", buffer_sz)
        .andReturnValue(SAM_OK);

    written = m_fsAccess->write(fsAccessorHandle2, src_buffer, buffer_sz);

    CHECK_EQUAL(buffer_sz, written);

    MEMCMP_EQUAL((pFileContents + (2 * _4K - 1024)), src_buffer, buffer_sz);


    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2));

    m_fsAccess->close(fsAccessorHandle2);

}

TEST(CacheFileSystemAccessorTest, ReadFileWithAlignmentConstraints)
{
    unsigned char *pbuf = src_buffer;
    XI64 expectedfileSize, expectedSeekOffset;
    XI64SetLong(&expectedfileSize, 0, 12 * _4K);
    XLONG sam_flags_vfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_VFS;


    porting::string mapFilePostWrite1 = TEST_MAP_ENTRY(PARENT_PATH, FILENAME1);
    expectFileOpen(TEST_FILE_PATH(PARENT_PATH, FILENAME1), &expectedfileSize, sam_flags_vfs, true, "", mapFilePostWrite1);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle1 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME1), &error);
    sam_file_contents[0] = ((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->data;

    /* clear src_buffer */
    memset(src_buffer, 0, _4K * 3);
    /* restore pbuf */
    pbuf = src_buffer;


    // Set the file size
    ((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->fsize = SamFileMockMaxSz ;
    for (int i = 0; i < SamFileMockMaxSz ; i++) {
        ((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->data[i] = (char)i;
    }

    // Attempt to read into a buffer that is smaller than the alignment constraint
    // Should file without calling the SAM API
    int32_t read = m_fsAccess->read(fsAccessorHandle1, &pbuf, 100, 1000);
    CHECK_EQUAL(-1, read);
    mock().checkExpectations();

    // Attempt to read more data than possible into a buffer sized according to
    // alignment constraint - should fail without calling SAM API
    read = m_fsAccess->read(fsAccessorHandle1, &pbuf, (_4K * 2) + 2000, _4K);
    CHECK_EQUAL(-1, read);
    mock().checkExpectations();

    // Attempt to read a buffer full of data from an offest position - should succeed,
    // but return less data than was asked for
    XI64SetLong(&expectedSeekOffset, 0, 0);
    expectSeek(fsAccessorHandle1, &expectedSeekOffset);

    int64_t seekPoint = 2000;
    int seek = m_fsAccess->seek(fsAccessorHandle1, seekPoint, CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    CHECK_EQUAL(0, seek);

    // Check that a call to "tell" gives us an offset of 0
    CHECK_EQUAL(0, m_fsAccess->tell(fsAccessorHandle1));

    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("readbuffer", pbuf)
        .withParameter("length_bytes", _4K)
        .andReturnValue(SAM_EOF);

    read = m_fsAccess->read(fsAccessorHandle1, &pbuf, _4K, _4K);
    CHECK_EQUAL(_4K - seekPoint, read);
    CHECK_EQUAL(src_buffer + seekPoint, pbuf);
    MEMCMP_EQUAL((sam_file_contents[0] + seekPoint), pbuf, _4K - seekPoint);
    mock().checkExpectations();

    // Seek to the same offset again
    expectSeek(fsAccessorHandle1, &expectedSeekOffset);
    seek = m_fsAccess->seek(fsAccessorHandle1, seekPoint, CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    CHECK_EQUAL(0, seek);

    // Attempt to read one block of data from our offset point into a buffer of size 3 * 4k
    // Expect success, with the fsAccessor having actually read 4k into the buffer and return
    // a read value less than was requested (so that a subsequent read can start from a
    // block boundary

    // reset pbuf
    memset(src_buffer, 0, _4K * 3);
    pbuf = src_buffer;

    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("readbuffer", pbuf)
        .withParameter("length_bytes", _4K)
        .andReturnValue(SAM_OK);

    read = m_fsAccess->read(fsAccessorHandle1, &pbuf, _4K, TEST_BUFFER_SZ);
    // Check that the buffer pointer has been moved along correctly.
    CHECK_EQUAL(_4K - seekPoint, read);
    CHECK_EQUAL(src_buffer + seekPoint, pbuf);
    MEMCMP_EQUAL((sam_file_contents[0] + seekPoint), pbuf, _4K - seekPoint);
    // Check that a call to "tell" gives us an offset of 1 block.
    CHECK_EQUAL((uint64_t)_4K, m_fsAccess->tell(fsAccessorHandle1));
    mock().checkExpectations();

    // Attempt to read a block that is not an integer multiple of the block
    // alignment.
    // Expect success, with a return value that *is* an integer multiple
    // of block alignment

    // reset pbuf
    memset(src_buffer, 0, _4K * 3);
    pbuf = src_buffer;

    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .withParameter("readbuffer", pbuf)
        .withParameter("length_bytes", _4K * 2)
        .andReturnValue(SAM_OK);

    read = m_fsAccess->read(fsAccessorHandle1, &pbuf, _4K * 2 + 1000, TEST_BUFFER_SZ);
    CHECK_EQUAL(_4K * 2, read);
    // Buffer pointer should not have been changed since we were already block aligned.
    CHECK_EQUAL(src_buffer, pbuf);
    MEMCMP_EQUAL((sam_file_contents[0] + _4K), pbuf, _4K * 2);
    // Check that a call to "tell" gives us an offset of 3 blocks.
    CHECK_EQUAL((uint64_t)_4K * 3, m_fsAccess->tell(fsAccessorHandle1));

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1));

    m_fsAccess->close(fsAccessorHandle1);

}

TEST(CacheFileSystemAccessorTest, ReadFileWithoutAlignmentConstraints)
{
    unsigned char *pbuf = src_buffer;
    XI64 expectedfileSize, expectedSeekOffset;
    XI64SetLong(&expectedfileSize, 0, 12 * _4K);
    XLONG sam_flags_dfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_DFS;

    porting::string mapFilePostWrite1 = TEST_MAP_ENTRY(PARENT_PATH, FILENAME2);
    expectFileOpen(TEST_FILE_PATH(PARENT_PATH, FILENAME2), &expectedfileSize, sam_flags_dfs, true, "", mapFilePostWrite1);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle2 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME2), &error);
    sam_file_contents[0] = ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->data;

    /* clear src_buffer */
    memset(src_buffer, 0, _4K * 3);
    /* restore pbuf */
    pbuf = src_buffer;


    // Set the file size
    ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->fsize = SamFileMockMaxSz ;
    for (int i = 0; i < SamFileMockMaxSz ; i++) {
        ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->data[i] = (char)i;
    }

    // Attempt to read less than a block - should succeed with the
    // number of bytes requested.
    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2))
        .withParameter("readbuffer", pbuf)
        .withParameter("length_bytes", 100)
        .andReturnValue(SAM_OK);

    int32_t read = m_fsAccess->read(fsAccessorHandle2, &pbuf, 100, 1000);
    CHECK_EQUAL(100, read);
    MEMCMP_EQUAL(sam_file_contents[0], pbuf, read);

    // Check the position reported by tell
    CHECK_EQUAL(100, m_fsAccess->tell(fsAccessorHandle2));

    // Seek a little way into the file
    XI64SetLong(&expectedSeekOffset, 0, 2000);
    expectSeek(fsAccessorHandle2, &expectedSeekOffset);

    int64_t seekPoint = 2000;
    int seek = m_fsAccess->seek(fsAccessorHandle2, seekPoint, CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    CHECK_EQUAL(0, seek);

    // Check the position reported by tell
    CHECK_EQUAL(2000, m_fsAccess->tell(fsAccessorHandle2));

    // Attempt to read more than a block but not an integer multiple of
    // blocks - should succeed with the number of bytes requested.
    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2))
        .withParameter("readbuffer", pbuf)
        .withParameter("length_bytes", _4K + 32)
        .andReturnValue(SAM_OK);

    read = m_fsAccess->read(fsAccessorHandle2, &pbuf, _4K + 32, TEST_BUFFER_SZ);
    CHECK_EQUAL(_4K + 32, read);
    MEMCMP_EQUAL((sam_file_contents[0] + 2000), pbuf, read);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2));

    m_fsAccess->close(fsAccessorHandle2);
}

TEST(CacheFileSystemAccessorTest, ReadFailsDueToSamFailure)
{
    unsigned char *pbuf = src_buffer;
    XI64 expectedfileSize, expectedSeekOffset;
    XI64SetLong(&expectedfileSize, 0, 12 * _4K);
    XLONG sam_flags_dfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_DFS;

    porting::string mapFilePostWrite1 = TEST_MAP_ENTRY(PARENT_PATH, FILENAME2);
    expectFileOpen(TEST_FILE_PATH(PARENT_PATH, FILENAME2), &expectedfileSize, sam_flags_dfs, true, "", mapFilePostWrite1);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle2 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME2), &error);
    sam_file_contents[0] = ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->data;

    /* clear src_buffer */
    memset(src_buffer, 0, _4K * 3);
    /* restore pbuf */
    pbuf = src_buffer;


    // Set the file size
    ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->fsize = SamFileMockMaxSz ;
    for (int i = 0; i < SamFileMockMaxSz ; i++) {
        ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->data[i] = (char)i;
    }

    // Attempt to read less than a block - should succeed with the
    // number of bytes requested.
    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2))
        .withParameter("readbuffer", pbuf)
        .withParameter("length_bytes", 100)
        .andReturnValue(SAM_HW_ERROR);

    int32_t read = m_fsAccess->read(fsAccessorHandle2, &pbuf, 100, 1000);
    CHECK_EQUAL(-SAM_HW_ERROR, read);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2));

    m_fsAccess->close(fsAccessorHandle2);
}

TEST(CacheFileSystemAccessorTest, AttemptToReadMoreDataThanExistsInFile)
{
    unsigned char *pbuf = src_buffer;
    XI64 expectedfileSize;
    XI64SetLong(&expectedfileSize, 0, 1024);
    XLONG sam_flags_dfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_DFS;

    porting::string mapFilePostWrite1 = TEST_MAP_ENTRY(PARENT_PATH, FILENAME2);
    expectFileOpen(TEST_FILE_PATH(PARENT_PATH, FILENAME2), &expectedfileSize, sam_flags_dfs, true, "", mapFilePostWrite1);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle2 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME2), &error);
    sam_file_contents[0] = ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->data;

    /* clear src_buffer */
    memset(src_buffer, 0, _4K * 3);
    /* restore pbuf */
    pbuf = src_buffer;

    // Set the file size
    ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->fsize = 1024 ;
    for (int i = 0; i < 1024 ; i++) {
        ((SamFileMock *)SAM_HANDLE(fsAccessorHandle2))->data[i] = (char)i;
    }

    // Attempt to read more data than exists in the file - should succeed with the
    // number of bytes actually read (i.e. the size of the file)
    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2))
        .withParameter("readbuffer", pbuf)
        // The mock will automatically change "length_bytes" to be the remaining data
        // in the file, since we're asking to read beyond the end
        .withParameter("length_bytes", 1024)
        .andReturnValue(SAM_OK);

    int32_t read = m_fsAccess->read(fsAccessorHandle2, &pbuf, 2048, 2048);
    CHECK_EQUAL(1024, read);
    MEMCMP_EQUAL(sam_file_contents[0], pbuf, read);

    // Check the position reported by tell
    CHECK_EQUAL(1024, m_fsAccess->tell(fsAccessorHandle2));



    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2));

    m_fsAccess->close(fsAccessorHandle2);


}

TEST(CacheFileSystemAccessorTest, Truncate)
{
    // Open files with a nominal size (DFS and VFS modes)
    XI64 expectedfileSize;
    XI64SetLong(&expectedfileSize, 0, 12 * _4K);
    XLONG sam_flags_dfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_DFS;
    XLONG sam_flags_vfs = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_VFS;

    porting::string mapFilePostWrite1 = TEST_MAP_ENTRY(PARENT_PATH, FILENAME1);
    expectFileOpen(TEST_FILE_PATH(PARENT_PATH, FILENAME1), &expectedfileSize, sam_flags_vfs, true, "", mapFilePostWrite1);
    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle1 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME1), &error);

    porting::string mapFilePostWrite2 = TEST_MAP_ENTRY(PARENT_PATH, FILENAME2) + mapFilePostWrite1;
    expectFileOpen(TEST_FILE_PATH(PARENT_PATH, FILENAME2), &expectedfileSize, sam_flags_dfs, true, mapFilePostWrite1, mapFilePostWrite2);
    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle2 = m_fsAccess->open(TEST_FILE_PATH(PARENT_PATH, FILENAME2), &error);

    int64_t truncationSize = 4 * _4K + 30;

    XI64 truncatedFileSize = Int64tToXI64(truncationSize);

    // Truncate DFS file - expect the size to be the exact one it
    // was truncated to.
    mock()
        .expectOneCall("SAM_Truncate")
        .withParameter("client_id", 1)
        .withParameterOfType("XI64", "new_size", &truncatedFileSize)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2));

    CHECK_EQUAL(0, m_fsAccess->truncate(fsAccessorHandle2, truncationSize));

    mock()
        .expectOneCall("SAM_GetSize")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2))
        .andReturnValue(SAM_OK);

    CHECK_EQUAL(static_cast<uint64_t>(truncationSize), m_fsAccess->get_size(fsAccessorHandle2));

    // Truncate the VFS file to a non-integer multiple of block
    // size - expect that it will be truncated to the next block.
    mock()
        .expectOneCall("SAM_Truncate")
        .withParameter("client_id", 1)
        .withParameterOfType("XI64", "new_size", &truncatedFileSize)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1));

    CHECK_EQUAL(0, m_fsAccess->truncate(fsAccessorHandle1, truncationSize));

    mock()
        .expectOneCall("SAM_GetSize")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1))
        .andReturnValue(SAM_OK);

    CHECK_EQUAL(static_cast<uint64_t>(ALIGN_UP_4K(truncationSize)), m_fsAccess->get_size(fsAccessorHandle1));

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1));

    m_fsAccess->close(fsAccessorHandle1);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle2));

    m_fsAccess->close(fsAccessorHandle2);
}


TEST(CacheFileSystemAccessorTest, Remove)
{
    expectMapFileToBeLoaded();
    porting::string filename("A:\\file\\to\\be\\removed.ext");
    mock()
        .expectOneCall("SAM_Delete")
        .withParameter("client_id", 1)
        .withParameter("samname", filename.c_str());
    expectMapFileToBeWrittenToDisk("");

    CHECK_TRUE(m_fsAccess->remove(filename));

    porting::string filename2("A:\\file\\with\\a\\reallylongfilename.ext");
    porting::string truncated_filename("A:\\file\\with\\a\\really_1.ext");
    expectMapFileToBeLoaded();
    mock()
        .expectOneCall("SAM_Delete")
        .withParameter("client_id", 1)
        .withParameter("samname", truncated_filename.c_str());
    expectMapFileToBeWrittenToDisk("");
    CHECK_TRUE(m_fsAccess->remove(filename2));

    expectMapFileToBeLoaded();
    mock()
        .expectOneCall("SAM_Delete")
        .withParameter("client_id", 1)
        .withParameter("samname", truncated_filename.c_str())
        .andReturnValue(SAM_NOENT);
    expectMapFileToBeWrittenToDisk("");

    CHECK_FALSE(m_fsAccess->remove(filename2));
}

TEST(CacheFileSystemAccessorTest, ListFiles)
{
    porting::string folder("A:\\Path\\To\\A\\Folder");

    f_files.push_back("file1.ext");
    f_files.push_back("VideoDat.STR");

    // This will be truncated in the file system...
    f_files.push_back("UnfeasiblyLongFileName.data");


    // Expect a call to "SAM_Enumerate" to get the list
    // of files in the folder.
    mock().expectOneCall("SAM_Enumerate")
        .withParameter("client_id", 1)
        .withStringParameter("root_search", folder.c_str())
        .withParameter("match_flags", SAM_MATCH_FILES)
        .withStringParameter("match_pattern", "*")
        .withParameter("maxdepth", 1)
        .withParameter("context", ILLEGAL_CONTEXT);

    // Call the accessor class
    porting::vector<porting::string> files;
    m_fsAccess->list_files(folder, &files);

    f_files.pop_back();
    f_files.push_back("Unfeas_1.d_1");

    // Check that the expected list of files has been received
    CHECK_EQUAL(f_files.size(), files.size());
    for (size_t pos = 0; pos < f_files.size(); pos++) {
        CHECK_EQUAL(f_files.at(pos), files.at(pos));
    }

}

TEST(CacheFileSystemAccessorTest, MapFileLargerThanReadBuffer)
{
    XI64 expectedfileSize;
    XI64SetLong(&expectedfileSize, 0x01234567, 0x89ABCDEF);

    porting::string mapFilePreWrite = "";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_0.ext\",\"A:\\file\\with\\a\\reallylongfilename0.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_1.ext\",\"A:\\file\\with\\a\\reallylongfilename1.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_10.ext\",\"A:\\file\\with\\a\\reallylongfilename10.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_11.ext\",\"A:\\file\\with\\a\\reallylongfilename11.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_12.ext\",\"A:\\file\\with\\a\\reallylongfilename12.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_13.ext\",\"A:\\file\\with\\a\\reallylongfilename13.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_14.ext\",\"A:\\file\\with\\a\\reallylongfilename14.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_15.ext\",\"A:\\file\\with\\a\\reallylongfilename15.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_16.ext\",\"A:\\file\\with\\a\\reallylongfilename16.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_17.ext\",\"A:\\file\\with\\a\\reallylongfilename17.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_18.ext\",\"A:\\file\\with\\a\\reallylongfilename18.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_19.ext\",\"A:\\file\\with\\a\\reallylongfilename19.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_2.ext\",\"A:\\file\\with\\a\\reallylongfilename2.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_3.ext\",\"A:\\file\\with\\a\\reallylongfilename3.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_4.ext\",\"A:\\file\\with\\a\\reallylongfilename4.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_5.ext\",\"A:\\file\\with\\a\\reallylongfilename5.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_6.ext\",\"A:\\file\\with\\a\\reallylongfilename6.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_7.ext\",\"A:\\file\\with\\a\\reallylongfilename7.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_8.ext\",\"A:\\file\\with\\a\\reallylongfilename8.ext\"}";
    mapFilePreWrite += "{\"A:\\file\\with\\a\\really_9.ext\",\"A:\\file\\with\\a\\reallylongfilename9.ext\"}";

    SamFileMock * mapFileHandle = prepareMapFile(mapFilePreWrite);

    /* Expect map file to be loaded.
     *
     * File is larger then read buffer, so expect SAM_Read() to be called twice.
     */
    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", TEST_MAP_FILE)
        .withParameter("flags", SAM_MODE_RD_ONLY)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", (XLONG)mapFileHandle)
        .withParameter("length_bytes", 1024)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("SAM_Read")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", (XLONG)mapFileHandle)
        .withParameter("length_bytes", 436)
        .ignoreOtherParameters();

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", (XLONG)mapFileHandle);

    /* Expect file to be open.
     */
    mock()
        .expectOneCall("SAM_Open")
        .withParameter("client_id", 1)
        .withParameter("samname", "test_f_1.S_1")
        .withParameter("flags", (SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_DFS))
        .withOutputParameterOfTypeReturning("XI64", "pfileSize", (const void *)&expectedfileSize)
        .andReturnValue(SAM_OK);

    /* Expect map file to be written.
     */
    porting::string mapFilePostWrite = mapFilePreWrite + "{\"test_f_1.S_1\",\"test_file1.STRtoolong\"}";
    expectMapFileToBeWrittenToDisk(mapFilePostWrite);

    CacheFileSystemAccessor::ACCESSOR_HANDLE fsAccessorHandle1 = m_fsAccess->open("test_file1.STRtoolong", &error);
    CHECK_EQUAL(((SamFileMock *)SAM_HANDLE(fsAccessorHandle1))->magic, SAM_FILEOBJ_MAGIC);

    mock()
        .expectOneCall("SAM_Close")
        .withParameter("client_id", 1)
        .withParameter("sam_handle", SAM_HANDLE(fsAccessorHandle1));

    m_fsAccess->close(fsAccessorHandle1);
}

}
