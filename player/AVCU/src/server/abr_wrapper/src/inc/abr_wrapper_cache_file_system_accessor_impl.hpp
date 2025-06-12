#ifndef __IVPCACHEFILESYSTEMACCESSOR_H__
#define __IVPCACHEFILESYSTEMACCESSOR_H__

#include "abr_wrapper_utils.hpp"
#include "abr_wrapper_cache_file_system_accessor.hpp"
extern "C" {
#include "sam.h"
}


namespace AbrWrapper {

    class CacheFileSystemAccessorImpl : public CacheFileSystemAccessor
    {
    public:
        CacheFileSystemAccessorImpl(porting::string pathToCacheFolder);

        ~CacheFileSystemAccessorImpl() {};

        ACCESSOR_HANDLE open(porting::string filename, int *fs_error, ACCESS_MODE accessMode = RW_CREATE);
        void close(ACCESSOR_HANDLE file);
        int32_t write(ACCESSOR_HANDLE file, unsigned char * buffer, uint32_t size, bool isEOF = false);
        int32_t read(ACCESSOR_HANDLE file, unsigned char ** buffer, uint32_t requestSize, uint32_t bufferSize);
        uint64_t tell(ACCESSOR_HANDLE file);
        int seek(ACCESSOR_HANDLE file, int64_t offset, SEEK_MODE origin);
        uint32_t getAlignmentInBytes();

        const char * getPathToCacheFolder()
        {
            return m_pathToCacheFolder.c_str();
        }

        const char * get_separator() { return "\\"; }

        uint64_t get_size(ACCESSOR_HANDLE file) { return getSize(file); }
        int truncate(ACCESSOR_HANDLE file, int64_t offset);
        bool remove(porting::string filename);
        void list_files(porting::string folder, porting::vector<porting::string> * files);

        porting::vector<porting::string> m_xtvfsFileList;

    private:
        /* Private types.
         */
        class sam_attr {
            public:
                sam_attr(XLONG flags) : m_handle(0), m_flags(flags) {};
                ~sam_attr() {};

                XLONG m_handle;
                XLONG m_flags;
                int64_t m_read_pos;
                int64_t m_write_pos;
                porting::string m_name;
        };

        class XtvfsTo8Dot3FileNameConverter
        {
            public:
                XtvfsTo8Dot3FileNameConverter(porting::string pathToCacheFolder)
                    : m_filePath(pathToCacheFolder + "\\_NameMap.txt")
                {

                }

                porting::string to8Dot3Format(porting::string &originalFilename);

                void removeMapping(porting::string &longFilename);

                void writeMapToFile();

            private:
                porting::map<porting::string, porting::string> m_map;

                porting::string m_filePath;

                void loadMapFromFile();
        };

        class XtvfsTo8Dot3MapDeserializer
        {
            private:
                    porting::map<porting::string, porting::string> &m_mapToUpdate;

                    bool m_isKeyLoaded;

                    porting::string m_key;

                    porting::string m_value;

            public:
                XtvfsTo8Dot3MapDeserializer(porting::map<porting::string, porting::string> &mapToUpdate)
                    : m_mapToUpdate(mapToUpdate), m_isKeyLoaded(false)
                {

                }

                void parseEntries(const char * const buffer, uint32_t n_bytes);
        };

        /* Private methods.
         */
        uint64_t getSize(ACCESSOR_HANDLE file);

        int64_t XI64ToInt64_t(XI64 & xi64);

        /* Private vars.
         */
        static Utils::Lock m_fileNameConverterLock;

        XtvfsTo8Dot3FileNameConverter m_fileNameConverter;

        porting::string m_pathToCacheFolder;

        friend class TEST_GROUP_CppUTestGroupCacheFileSystemAccessorTest;
    };

}
#endif
