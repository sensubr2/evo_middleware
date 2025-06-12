#ifndef ABR_WRAPPER_CACHE_FILE_SYSTEM_ACCESSOR_H_
#define ABR_WRAPPER_CACHE_FILE_SYSTEM_ACCESSOR_H_

#include "avcu_common_porting_stl.h"
#include "avcu_mem.h"

using namespace avcu;

namespace AbrWrapper {
    // Forward declaration of a class that will implement the interfaces of the
    // CacheFileSystemAccessor class
    class CacheFileSystemAccessorImpl;

    // File system access class
    // Provides an API to allow the cache manager to
    // read and write files to disk, with virtual methods
    // so that the actual file system being accessed can
    // be swapped out.
    class CacheFileSystemAccessor {
        public :
            typedef void * ACCESSOR_HANDLE;
            typedef enum {
                READ_ORIGIN_BEGIN,
                READ_ORIGIN_CUR,
                READ_ORIGIN_END,
                WRITE_ORIGIN_BEGIN,
                WRITE_ORIGIN_CUR,
                WRITE_ORIGIN_END
            } SEEK_MODE;

            typedef enum {
                READ_ONLY,
                RW_CREATE
            } ACCESS_MODE;

            CacheFileSystemAccessor() {};
            virtual ~CacheFileSystemAccessor() {};

            // Open a file
            // Will return NULL if the file is being opened in READ_ONLY mode and it does not currently
            // exist on disk.
            // If the acecssMode is set to RW_CREATE (the default) then if the file does not exist
            // on disk it will be created.
            virtual ACCESSOR_HANDLE open(porting::string filename, int *error_code, ACCESS_MODE accessMode = RW_CREATE) = 0;

            // Close a file
            virtual void close(ACCESSOR_HANDLE file) = 0;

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
            // On a failure to write the method will return a -ve error code as the number of bytes written
            virtual int32_t write(ACCESSOR_HANDLE file, unsigned char * buffer, uint32_t size, bool isEOF = false) = 0;

            // Read data from a file
            // The method will check that the supplied pointer satisfies any alignment constraints
            // of the underlying file system.
            // The implementation will read up to "requestSize" bytes of data within alignment constraints
            // of the file system into the buffer which is on size "bufferSize".
            // The return value will reflect the number of bytes actually read.
            // If the current read point (set by a call to "seek") is not on an alignment boundary
            // then "buffer" will be adjusted to indicate the start of the desired data.
            // On a failure to read the method will return a -ve error code as the number of bytes written
            virtual int32_t read(ACCESSOR_HANDLE file, unsigned char ** buffer, uint32_t requestSize, uint32_t bufferSize) = 0;

            // Get the current size of a file
            virtual uint64_t tell(ACCESSOR_HANDLE file) = 0;

            // Seek to a point within a file
            // If the "mode" parameter is a "WRITE_" variant the method shall seek to the start of the
            // next alignment block AFTER (i.e. later in the file) the position referenced by "offset",
            // inserting any necessary holes in the file that this would require.
            // If the "mode" parameter is a "READ_" variant the method shall seek to the start of the
            // alignment block BEFORE (i.e. earlier in the file) the position referenced by "offset".
            virtual int seek(ACCESSOR_HANDLE file, int64_t offset, SEEK_MODE mode) = 0;

            // Get the alignment constraint of the underlying file system.
            virtual uint32_t getAlignmentInBytes() = 0;

            // Get path to cache directory
            virtual const char * getPathToCacheFolder() = 0;

            // Get the separator character used in directory paths in the file system
            virtual const char * get_separator() = 0;

            // Get the size of file on disk.
            // A separate method is supplied for this as on some file systems seeking to the end
            // of file may introduce a hole in the file and so subsequently the file size will be
            // greater than the amount of valid data in the file.
            virtual uint64_t get_size(ACCESSOR_HANDLE file) = 0;

            // Truncate the file to the number of bytes given in "offset".
            virtual int truncate(ACCESSOR_HANDLE file, int64_t offset) = 0;

            // Remove a file from the file system.
            // Returns true if sucessful, false in case of failure.
            virtual bool remove(porting::string filename) = 0;

            // Create a list of files in "folder" in the vector of strings
            // pointed to by "files".
            // This method will replace any existing contents of "files".
            virtual void list_files(porting::string folder, porting::vector<porting::string> * files) = 0;

        private:
    };

} // namespace AbrWrapper

#endif
