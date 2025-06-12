#ifndef __DUMMY_CACHEFILESYSTEMACCESSOR_H
#define __DUMMY_CACHEFILESYSTEMACCESSOR_H

#include "abr_wrapper_cache_file_system_accessor.hpp"

namespace AbrWrapper {

    class CacheFileSystemAccessorImpl : public CacheFileSystemAccessor
    {
        public:
             CacheFileSystemAccessorImpl(porting::string pathToCacheFolder);

            ~CacheFileSystemAccessorImpl()
            {
            }

            ACCESSOR_HANDLE open(porting::string filename, int *fs_error, ACCESS_MODE accessMode = RW_CREATE);
            void close(ACCESSOR_HANDLE file);
            int32_t write(ACCESSOR_HANDLE file, unsigned char * buffer, uint32_t size, bool isEOF = false);
            int32_t read(ACCESSOR_HANDLE file, unsigned char ** buffer, uint32_t requestSize, uint32_t bufferSize);
            uint64_t tell(ACCESSOR_HANDLE file);
            int seek(ACCESSOR_HANDLE file, int64_t offset, SEEK_MODE mode);
            uint32_t getAlignmentInBytes(){
                return 4096;
            }
            const char * getPathToCacheFolder() { return NULL; }
            const char * get_separator() { return "\\"; }
            uint64_t get_size(ACCESSOR_HANDLE file);
            int truncate(ACCESSOR_HANDLE file, int64_t offset);
            bool remove(porting::string filename) {return false;}
            void list_files(porting::string folder, porting::vector<porting::string> * files) {}

        private:

    };
}
#endif
