#include "abr_wrapper_dummy_cache_file_system_accessor.hpp"
#include "avcu_common.h"

using namespace avcu;

static int accessorHandle;

namespace AbrWrapper {
    CacheFileSystemAccessorImpl::CacheFileSystemAccessorImpl(porting::string pathToCacheFolder) {};

    CacheFileSystemAccessor::ACCESSOR_HANDLE CacheFileSystemAccessorImpl::open(porting::string filename, int *fs_error, ACCESS_MODE accessMode)
    {
        DIAG_DECLARE_FUNCTION("CacheFileSystemAccessor::open");

        DIAG_LOG_WARN(gAvcuSegmentId, ("DUMMY implementation - will do nothing useful!"));
        *fs_error = 0;
        return (ACCESSOR_HANDLE) &accessorHandle;
    }

    void CacheFileSystemAccessorImpl::close(ACCESSOR_HANDLE file)
    {
        DIAG_DECLARE_FUNCTION("CacheFileSystemAccessor::close");

        DIAG_LOG_WARN(gAvcuSegmentId, ("DUMMY implementation - will do nothing useful!"));
    }

    int32_t CacheFileSystemAccessorImpl::write(ACCESSOR_HANDLE file, unsigned char * buffer, uint32_t size, bool isEOF)
    {
        DIAG_DECLARE_FUNCTION("CacheFileSystemAccessor::write");

        DIAG_LOG_WARN(gAvcuSegmentId, ("DUMMY implementation - will do nothing useful!"));

        return -1;
    }

    uint64_t CacheFileSystemAccessorImpl::tell(ACCESSOR_HANDLE file)
    {
        DIAG_DECLARE_FUNCTION("CacheFileSystemAccessor::tell");

        DIAG_LOG_WARN(gAvcuSegmentId, ("DUMMY implementation - will do nothing useful!"));

        return 0;
    }

    int CacheFileSystemAccessorImpl::seek(ACCESSOR_HANDLE file, int64_t offset, SEEK_MODE origin)
    {
        DIAG_DECLARE_FUNCTION("CacheFileSystemAccessor::seek");

        DIAG_LOG_WARN(gAvcuSegmentId, ("DUMMY implementation - will do nothing useful!"));

        return 0;
    }

    int32_t CacheFileSystemAccessorImpl::read(ACCESSOR_HANDLE file, unsigned char ** buffer, uint32_t requestSize, uint32_t bufferSize)
    {
        DIAG_DECLARE_FUNCTION("CacheFileSystemAccessor::read");

        DIAG_LOG_WARN(gAvcuSegmentId, ("DUMMY implementation - will do nothing useful!"));

        return -1;
    }

    uint64_t CacheFileSystemAccessorImpl::get_size(ACCESSOR_HANDLE file)
    {
        DIAG_DECLARE_FUNCTION("CacheFileSystemAccessor::get_size");

        DIAG_LOG_WARN(gAvcuSegmentId, ("DUMMY implementation - will do nothing useful!"));

        return -1;
    }

    int CacheFileSystemAccessorImpl::truncate(ACCESSOR_HANDLE file, int64_t offset)
    {
        DIAG_DECLARE_FUNCTION("CacheFileSystemAccessor::truncate");

        DIAG_LOG_WARN(gAvcuSegmentId, ("DUMMY implementation - will do nothing useful!"));

        return -1;
    }
}


