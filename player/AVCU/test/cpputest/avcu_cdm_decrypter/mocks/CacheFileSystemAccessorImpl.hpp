#ifndef _MOCK_FS_ACCESSOR_IMPL_HPP_
#define _MOCK_FS_ACCESSOR_IMPL_HPP_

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
            CacheFileSystemAccessorImpl();

            ~CacheFileSystemAccessorImpl()
            {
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

            const char * getPathToCacheFolder() { return ""; }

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
            bool remove(std::string filename);

            // Create a list of files in "folder" in the vector of strings
            // pointed to by "files".
            // This method will replace any existing contents of "files".
            void list_files(porting::string folder, porting::vector<std::string> * files);

            void setFileContents(ACCESSOR_HANDLE file, unsigned char * data, size_t size);
            void setFolderContents(std::vector<std::string> & files);

        private:

            typedef struct __fileData {
                uint64_t fileLength;
                uint64_t readOffset;
                uint64_t writeOffset;
                unsigned char * fileData;

                __fileData()
                    : fileLength(0)
                    , readOffset(0)
                    , writeOffset(0)
                    , fileData(NULL)
                { }

                ~__fileData()
                {
                    if (fileData) {
                        delete[] fileData;
                    }
                }
            } FILE_DATA;

            porting::map<ACCESSOR_HANDLE, FILE_DATA> m_fileData;
            std::vector<std::string> m_fileList;
    };

}

#endif /* _MOCK_FS_ACCESSOR_IMPL_HPP_ */
