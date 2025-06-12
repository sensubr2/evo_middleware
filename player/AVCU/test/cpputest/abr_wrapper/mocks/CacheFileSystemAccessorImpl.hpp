#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"

#include "abr_wrapper_cache_file_system_accessor.hpp"

namespace AbrWrapper {

    class int64_t_Comparator : public MockNamedValueComparator
    {
        public :
            virtual bool isEqual(const void* object1, const void* object2)
            {
                return ( *((int64_t*)object1) == *((int64_t*)object2) );
            }
            virtual SimpleString valueToString(const void* object)
            {
                return StringFrom(*((int64_t*)object));
            }
    };

    class CacheFileSystemAccessorImpl : public CacheFileSystemAccessor
    {
        public:
            CacheFileSystemAccessorImpl(porting::string pathToCacheFolder);

            ~CacheFileSystemAccessorImpl()
            {
                if (m_currentCacheIndexEntries) {
                    free (m_currentCacheIndexEntries);
                }
            }
            // Open a file
            ACCESSOR_HANDLE open(porting::string filename, int *fs_error, ACCESS_MODE accessMode = RW_CREATE);

            // Close a file
            void close(ACCESSOR_HANDLE file);

            // Write data to a file.
            // The method will check that the supplied pointer satisfies any alignment constraints
            // of the underlying file system
            // The implementation will write the number of bytes up to the number indicated by the
            // "size" parameter that will not violate any alignment constraints.
            // If "size" is not large enough to satisfy alignment constraints the method will not
            // write any bytes (and will return "0").
            // The "isEOF" parameter can be used to indicate that data should be written to
            // file even the supplied "size" parameter does not satisfy alignment constraints - this
            // is intended for use at the end of file.
            // On a failure to write the method will return "-1" as the number of bytes written
            int32_t write(ACCESSOR_HANDLE file, unsigned char * buffer, uint32_t size, bool isEOF = false);

            // Read data from a file
            // The method will check that the supplied pointer satisfies any alignment constraints
            // of the underlying file system.
            // The implementation will read up to "size" bytes of data within alignment constraints
            // of the file system. The return value will reflect the number of bytes actually read.
            // If the current read point (set by a call to "seek") is not on an alignment boundary
            // then "buffer" will be adjusted to indicate the start of the desired data.
            // On a failure to read the method will return "-1" as the number of bytes written
            int32_t read(ACCESSOR_HANDLE file, unsigned char ** buffer, uint32_t requestSize, uint32_t bufferSize);

            // Get the current size of a file
            uint64_t tell(ACCESSOR_HANDLE file);

            // Seek to a point within a file
            // If the "mode" parameter is a "WRITE_" variant the method shall seek to the start of the
            // next alignment block AFTER (i.e. later in the file) the position referenced by "offset",
            // inserting any necessary holes in the file that this would require.
            // If the "mode" parameter is a "READ_" variant the method shall seek to the start of the
            // alignment block BEFORE (i.e. earlier in the file) the position referenced by "offset".
            int seek(ACCESSOR_HANDLE file, int64_t offset, SEEK_MODE mode);

            // Get the alignment constraint of the underlying file system.
            uint32_t getAlignmentInBytes();

            const char * getPathToCacheFolder();

            // Get the separator character used in directory paths in the file system
            const char * get_separator() { return "\\"; }

            // Get the size of file on disk.
            // A separate method is supplied for this as on some file systems seeking to the end
            // of file may introduce a hole in the file and so subsequently the file size will be
            // greater than the amount of valid data in the file.
            uint64_t get_size(ACCESSOR_HANDLE file);

            // Truncate the file to the number of bytes given in "offset".
            int truncate(ACCESSOR_HANDLE file, int64_t offset);

            // Remove a file from the file system.
            // Returns true if sucessful, false in case of failure.
            bool remove(porting::string filename)
            {
                return false;
            }

            // Create a list of files in "folder" in the vector of strings
            // pointed to by "files".
            // This method will replace any existing contents of "files".
            void list_files(porting::string folder, porting::vector<porting::string> * files) {}



            // Form up an index entry for the given URL
            void addExpectedCacheIndexEntry(ACCESSOR_HANDLE file, porting::string url, uint64_t offset, uint32_t size, uint64_t rangeOffset = 0);
            void addCurrentCacheIndexEntry(ACCESSOR_HANDLE file, porting::string url, uint64_t offset, uint32_t size, uint64_t rangeOffset = 0);
            void setFileContents(ACCESSOR_HANDLE file, unsigned char * data, size_t size, bool isDataFile = true);

            void setAlignmentInBytes(uint32_t alignment) { m_alignment = alignment; }

            struct RawIndexEntry {
                    RawIndexEntry(const uint8_t *entry) {memcpy(cacheIndexEntry, entry, 40);}
                    RawIndexEntry(porting::string url, uint64_t offset, uint32_t size, uint64_t rangeOffset = 0ULL) {
                        memcpy(cacheIndexEntry, &offset, sizeof(offset));
                        memcpy(&cacheIndexEntry[8], &size, sizeof(size));
                        memcpy(&cacheIndexEntry[12], &rangeOffset, sizeof(rangeOffset));
                        // append last 16 characters of URL to mock MD5 hash - must ensure that these bytes uniquely identify this entry
                        memcpy(&cacheIndexEntry[20], (uint8_t *)url.substr(url.size() - 16, 16).c_str(), 16);
                    }
                    uint8_t *data() { return cacheIndexEntry; }
                    size_t size() { return sizeof(cacheIndexEntry); }
                    void setCRC(uint32_t crc) { memcpy(&cacheIndexEntry[36], &crc, sizeof(crc)); }
                    uint8_t cacheIndexEntry[40];
            };
            struct RawIndexEntryComparator
            {
                bool operator()(const RawIndexEntry &left, const RawIndexEntry &right) const
                {
                    return (memcmp(left.cacheIndexEntry, right.cacheIndexEntry, 36 /* omit CRC bytes from key */) > 0);
                }
            };

            uint32_t getCRCForEntry(const RawIndexEntry &entry) { return m_crcVals.find(entry) != m_crcVals.end() ? m_crcVals.at(entry) : 0x0; }

            void removeCRCForEntry(RawIndexEntry &entry) { if (m_crcVals.find(entry) != m_crcVals.end()) { m_crcVals.erase(entry); } }

            void setFileHandle(ACCESSOR_HANDLE handle, porting::string filename);

        private:

            typedef struct __fileData {
                uint64_t fileLength;
                uint64_t readOffset;
                uint64_t writeOffset;

                __fileData()
                    : fileLength(0)
                    , readOffset(0)
                    , writeOffset(0)
                { }
            } FILE_DATA;


            uint16_t m_dummyCRC;
            ACCESSOR_HANDLE m_indexFileHandle;
            ACCESSOR_HANDLE m_dataFileHandle;
            int m_crcEntry;
            porting::map<ACCESSOR_HANDLE, FILE_DATA> m_fileData;
            porting::list<RawIndexEntry> m_expectedCacheIndexEntries;
            char * m_currentCacheIndexEntries;
            unsigned char * m_currentDataFile;
            uint32_t m_alignment;
            porting::map<RawIndexEntry, uint32_t, RawIndexEntryComparator> m_crcVals;
            uint32_t m_currentCacheIndexSize;
    };

}
