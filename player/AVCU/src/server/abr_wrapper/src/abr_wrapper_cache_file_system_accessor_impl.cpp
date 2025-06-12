
#include "abr_wrapper_cache_file_system_accessor_impl.hpp"
#include "abr_wrapper_utils.hpp"
#include "diag_log.h"

#define AVCU_SAM_CLIENT_ID (1) // requires entry in sam.cfg file in aophysb2_IVP project configuration */
#define SAM_HANDLE(accessor_handle) (((sam_attr *)(accessor_handle))->m_handle)
#define SAM_FLAGS(accessor_handle) (((sam_attr *)(accessor_handle))->m_flags)
#define SAM_FILENAME(accessor_handle) (((sam_attr *)(accessor_handle))->m_name)
#define _4K (1 << 12)
#define ALIGNMENT_MASK(alignment) (alignment - 1)
#define ALIGN_DOWN_4K(val) (val & ~ALIGNMENT_MASK(_4K))
#define ALIGN_UP_4K(val) ALIGN_DOWN_4K((val + ALIGNMENT_MASK(_4K)))
#define LONG_LONG_TO_XI64(longlong, xi64) ((void)XI64SetLong(&xi64, (uint32_t)(longlong >> 32), (uint32_t)(longlong & 0xffffffff)))

namespace AbrWrapper {

        Utils::Lock CacheFileSystemAccessorImpl::CacheFileSystemAccessorImpl::m_fileNameConverterLock;

        CacheFileSystemAccessorImpl::CacheFileSystemAccessorImpl(porting::string pathToCacheFolder)
            : m_pathToCacheFolder(pathToCacheFolder), m_fileNameConverter(pathToCacheFolder)
        {

        }

        class filespec
        {
            public:
                filespec(const porting::string &file_path) : m_path(file_path), m_pos(0) {};

                ~filespec() {};

                porting::string directory() {
                    if (0 == m_pos)
                    {
                        if (porting::string::npos == (m_pos = m_path.find_first_of(":\\/", 0)))
                        {
                            return "";
                        }
                    }
                    if (porting::string::npos != (m_pos = m_path.find_first_not_of(":\\/", m_pos)))
                    {
                        if (porting::string::npos != (m_pos = m_path.find_first_of("\\/", m_pos)))
                        {
                            return m_path.substr(0, m_pos);
                        }
                    }
                    return "";
                }

                porting::string extension() {
                    return ((porting::string::npos != (m_pos = m_path.rfind("."))) ? m_path.substr(m_pos + 1, m_path.length()) : "");
                }

            private:
                const porting::string &m_path;
                size_t m_pos;
        };

        int64_t CacheFileSystemAccessorImpl::XI64ToInt64_t(XI64 & xi64)
        {
            XLONG high;
            XULONG low;
            XI64GetLong(&xi64, &high, &low);
            return ((int64_t)high << 32) | (int64_t)low;
        }

        CacheFileSystemAccessor::ACCESSOR_HANDLE CacheFileSystemAccessorImpl::open(porting::string filename, int *fs_error, ACCESS_MODE accessMode)
        {
            Utils::Lock::ScopedLock lock(m_fileNameConverterLock);

            XI64 unused_fileSize; /* not returned by XTVFS */
            SAM_STATUS error = SAM_OK;

            porting::string filenameIn8Dot3Format = m_fileNameConverter.to8Dot3Format(filename);
            filespec path = filenameIn8Dot3Format;
            porting::string directory;

            DIAG_DECLARE_FUNCTION("open");

            /* starting at the root, check existence of each directory and create where necessary  */
            while (!((directory = path.directory()).empty()))
            {
                XBOOL is_dir;
                if ((SAM_OK == (error = SAM_IsDir(AVCU_SAM_CLIENT_ID, (XCHAR *)directory.c_str(), &is_dir))) || (error == SAM_NOENT))
                {
                    if (!is_dir)
                    {
                        if (accessMode == READ_ONLY)
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("directory does not exist - unable to open file: %s", filenameIn8Dot3Format.c_str()));
                            *fs_error = -error;
                            return NULL;
                        }
                        else
                        {
                            if (SAM_OK != (error = SAM_MkDir(AVCU_SAM_CLIENT_ID, (XCHAR *)directory.c_str())))
                            {
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_MkDir() failed with error %d to create directory: %s", error, (XCHAR *)directory.c_str()));
                                *fs_error = -error;
                                return NULL;
                            }
                            else
                            {
                                DIAG_LOG_INFO(gAvcuSegmentId, ("SAM_MkDir() created directory: %s", (XCHAR *)directory.c_str()));
                            }
                        }
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_IsDir() failed with error %d when checking for directory: %s", error, (XCHAR *)directory.c_str()));
                    *fs_error = -error;
                    return NULL;
                }
            }

            XLONG samFlags = (accessMode == READ_ONLY) ? SAM_MODE_RD_ONLY : SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR;
            sam_attr *samObj = new sam_attr(samFlags);

            if (samObj)
            {
                if (path.extension() == "STR")
                {
                    samObj->m_flags |= SAM_MODE_VFS; // create file as stream file
                }
                else
                {
                    samObj->m_flags |= SAM_MODE_DFS; // create file as data file
                }

                if (SAM_OK == (error = SAM_Open(AVCU_SAM_CLIENT_ID, (XCHAR *)filenameIn8Dot3Format.c_str(), samObj->m_flags, &unused_fileSize, &samObj->m_handle)))
                {
                    m_fileNameConverter.writeMapToFile();
                    samObj->m_name = filenameIn8Dot3Format; // for debugging/logging purposes retain filename
                    samObj->m_read_pos = samObj->m_write_pos = 0;
                }
                else
                {
                    delete samObj;
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Open() failed with error %d to open SAM file: %s", error, filename.c_str()));
                    samObj = NULL;
                }
            }
            *fs_error = -error;
            return (ACCESSOR_HANDLE)samObj;
        }

        void CacheFileSystemAccessorImpl::close(ACCESSOR_HANDLE file)
        {
            SAM_STATUS error;

            DIAG_DECLARE_FUNCTION("close");

            if (SAM_OK != (error = SAM_Close(AVCU_SAM_CLIENT_ID, SAM_HANDLE(file))))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Close() failed with error %d to close SAM file: %s", error, SAM_FILENAME(file).c_str()));
            }
            else
            {
                delete (sam_attr *)file;
            }
        }

        int32_t CacheFileSystemAccessorImpl::write(ACCESSOR_HANDLE file, unsigned char *buffer, uint32_t size, bool isEOF)
        {
            XLONG write_sz, written, validBytes;
            sam_attr *samObj = (sam_attr *)file;
            SAM_STATUS error;
            int vfs_align = (SAM_FLAGS(file) & SAM_MODE_VFS);
            unsigned char *align_buffer = NULL;
            int32_t retBytesWritten = 0;

            DIAG_DECLARE_FUNCTION("write");

            /* adjust size to whole multiple of 4K */
            /*** only if this is a stream file i.e. in VFS partition */

            if (vfs_align && ((uint64_t)buffer & ALIGNMENT_MASK(_4K)))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Write() unable to write from an unaligned buffer @%p", buffer));
            }
            else
            {
                XCHAR * writePoint = reinterpret_cast<XCHAR *>(buffer);

                write_sz = (XLONG)(vfs_align ? ALIGN_DOWN_4K(size) : size);
                validBytes = write_sz;
                XLONG leftovers = 0;

                if (isEOF)
                {
                    // XTVS always expects aligned buffer for stream file.
                    // allocating aligned buffer.
                    if (NULL == (align_buffer = reinterpret_cast<unsigned char*>(AVCU_MEM_mallocAligned(_4K, _4K))))
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Write() aligned buffer allocation failed for write to SAM file: %s", SAM_FILENAME(file).c_str()));
                        return (retBytesWritten);
                    }
                    // Initialise the internal buffer to a known value in case it helps to spot gaps
                    // in data files (if we have to trawl through them for debug)
                    memset(align_buffer, 0, _4K);
                    // If we're attempting to write less than a 4K block we will need to copy the
                    // data to an internal block in order to prevent out of bounds access from the
                    // supplied buffer pointer.
                    if (size < _4K)
                    {
                        write_sz = _4K;
                        memcpy(align_buffer, buffer, size);
                        writePoint =  reinterpret_cast<XCHAR *>(align_buffer);
                        validBytes = size;
                    }
                    else
                    {
                        leftovers = size - write_sz;
                    }
                }

                int32_t leftToWrite = isEOF ? size : write_sz;
                bool writeError = false;

                while ((leftToWrite > 0) && !writeError)
                {
                    if (SAM_OK == (error = SAM_Write(AVCU_SAM_CLIENT_ID, SAM_HANDLE(file), writePoint, write_sz, &written)))
                    {
                        if (write_sz != written)
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Write() incomplete write - [expected %d, actual %d]", write_sz, written));
                            writeError = true;
                        }
                        else
                        {
                            leftToWrite -= written;
                            samObj->m_write_pos += written;
                            retBytesWritten += validBytes;

                            if (leftToWrite > 0)
                            {
                                // At the end of file we may have some "leftovers" that are smaller than a 4K
                                // block that need to be written.
                                // Copy the leftover amount of data to the internal buffer
                                memcpy(align_buffer, buffer + write_sz, leftovers);
                                writePoint =  reinterpret_cast<XCHAR *>(align_buffer);
                                validBytes = leftovers;
                                // Set the write size
                                write_sz = _4K;
                            }
                        }
                    }
                    else
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Write() failed with error %d to write to SAM file: %s", error, SAM_FILENAME(file).c_str()));
                        /* return a -ve error code */
                        retBytesWritten = -error;
                        writeError = true;
                    }
                }
            }

            if (align_buffer != NULL)
            {
                AVCU_MEM_free(align_buffer);
            }
            return retBytesWritten ;
        }

        uint64_t CacheFileSystemAccessorImpl::tell(ACCESSOR_HANDLE file)
        {
            sam_attr *samObj = (sam_attr*)file;

            DIAG_DECLARE_FUNCTION("tell");
            return (uint64_t) samObj->m_write_pos;
        }

        uint64_t CacheFileSystemAccessorImpl::getSize(ACCESSOR_HANDLE file)
        {
            /* XI64 is a special type and has special needs! */
            XI64 offset_xi64;
            SAM_STATUS error;

            DIAG_DECLARE_FUNCTION("getSize");

            if (SAM_OK == (error = SAM_GetSize(AVCU_SAM_CLIENT_ID, SAM_HANDLE(file), &offset_xi64)))
            {
                return static_cast<uint64_t>(XI64ToInt64_t(offset_xi64));
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_GetSize() failed with error %d to obtain position in SAM file: %s", error, SAM_FILENAME(file).c_str()));
                return -1; // error
            }
        }

        int CacheFileSystemAccessorImpl::seek(ACCESSOR_HANDLE file, int64_t requested_offset, SEEK_MODE origin)
        {
            /* XI64, here we go again - we could add a nice XI64 OO object to seemlessly handle these conversions */
            XI64 offset_xi64, new_offset_xi64;
            sam_attr *samObj = (sam_attr *)file;
            SAM_STATUS error;
            int64_t file_sz = (int64_t)getSize(file);
            int64_t aligned_pos = -1;

            DIAG_DECLARE_FUNCTION("seek");

            if (file_sz >= 0)
            {
                switch (origin)
                {
                    case READ_ORIGIN_BEGIN:
                            if (requested_offset >= 0)
                            {
                                if (requested_offset <= file_sz)
                                {
                                    samObj->m_read_pos = requested_offset;
                                    aligned_pos = SAM_FLAGS(file) & SAM_MODE_VFS ? ALIGN_DOWN_4K(samObj->m_read_pos) : samObj->m_read_pos;
                                    samObj->m_write_pos = aligned_pos;
                                }
                            }
                            else
                            {
                                samObj->m_read_pos =  samObj->m_write_pos = aligned_pos = 0;  // Attempt to seek beyond BOF, seek to the beginning.
                            }
                        break;
                    case READ_ORIGIN_CUR:
                            if ((requested_offset + samObj->m_read_pos) >= 0)
                            {
                                if ((requested_offset + samObj->m_read_pos) <= file_sz)
                                {
                                    samObj->m_read_pos += requested_offset;
                                    aligned_pos = SAM_FLAGS(file) & SAM_MODE_VFS ? ALIGN_DOWN_4K(samObj->m_read_pos) : samObj->m_read_pos;
                                    samObj->m_write_pos = aligned_pos;
                                }
                            }
                            else
                            {
                                samObj->m_read_pos =  samObj->m_write_pos = aligned_pos = 0;  // Attempt to seek beyond BOF, seek to the beginning.
                            }
                        break;
                    case READ_ORIGIN_END:
                            if ((file_sz + requested_offset) >= 0)
                            {
                                if (requested_offset <= 0)
                                {
                                    samObj->m_read_pos = file_sz + requested_offset;
                                    aligned_pos = SAM_FLAGS(file) & SAM_MODE_VFS ? ALIGN_DOWN_4K(samObj->m_read_pos) : samObj->m_read_pos;
                                    samObj->m_write_pos = aligned_pos;
                                }
                            }
                            else
                            {
                                samObj->m_read_pos =  samObj->m_write_pos = aligned_pos = 0;  // Attempt to seek beyond BOF, seek to the beginning.
                            }
                        break;

                    case WRITE_ORIGIN_BEGIN:
                            if (requested_offset >= 0)
                            {
                                samObj->m_write_pos = SAM_FLAGS(file) & SAM_MODE_VFS ? ALIGN_UP_4K(requested_offset) : requested_offset;
                                aligned_pos = samObj->m_write_pos;
                            }
                            else
                            {
                                samObj->m_write_pos = aligned_pos = 0; // Attempt to seek beyond BOF, seek to the beginning.
                            }
                        break;
                    case WRITE_ORIGIN_CUR:
                            if ((samObj->m_write_pos + requested_offset) >= 0)
                            {
                                samObj->m_write_pos += requested_offset;
                                samObj->m_write_pos = SAM_FLAGS(file) & SAM_MODE_VFS ? ALIGN_UP_4K(samObj->m_write_pos) : (samObj->m_write_pos);
                                aligned_pos =  samObj->m_write_pos;
                            }
                            else
                            {
                                samObj->m_write_pos = aligned_pos = 0; // Attempt to seek beyond BOF, seek to the beginning.
                            }
                        break;
                    case WRITE_ORIGIN_END:
                            if ((file_sz + requested_offset) >= 0)
                            {
                                samObj->m_write_pos = file_sz + requested_offset;
                                samObj->m_write_pos = SAM_FLAGS(file) & SAM_MODE_VFS ? ALIGN_UP_4K( samObj->m_write_pos) :  samObj->m_write_pos;
                                aligned_pos =  samObj->m_write_pos;
                            }
                            else
                            {
                                samObj->m_write_pos = aligned_pos = 0; // Attempt to seek beyond BOF, seek to the beginning.
                            }
                        break;

                    default:
                        return -1;
                }

                if (aligned_pos > -1)
                {
                    LONG_LONG_TO_XI64(aligned_pos, offset_xi64);

                    if (SAM_OK == (error = SAM_Seek(AVCU_SAM_CLIENT_ID, SAM_HANDLE(file), &offset_xi64, SAM_SEEK_MODE_SET, &new_offset_xi64)))
                    {
                        int64_t achieved_offset = XI64ToInt64_t(new_offset_xi64);
                        if (achieved_offset == aligned_pos)
                        {
                            return 0;
                        }
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Seek() failed to seek to expected file position - [expected: %llu =, actual: %llu]", aligned_pos, achieved_offset));
                    }
                    else
                    {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Seek() failed with error %d to seek to new position in SAM file: %s", error, SAM_FILENAME(file).c_str()));
                    }
                }
            }
            return -1; // error
        }

        int32_t CacheFileSystemAccessorImpl::read(ACCESSOR_HANDLE file, unsigned char ** buffer, uint32_t requestSize, uint32_t bufferSize)
        {
            XLONG read_sz, read, minRead;
            sam_attr *sam_obj = (sam_attr*)file;
            SAM_STATUS error;
            int vfs_align = (SAM_FLAGS(file) & SAM_MODE_VFS);
            uint32_t block_offset = vfs_align ? sam_obj->m_read_pos & ALIGNMENT_MASK(_4K) /* offset from start of 4K block containing current read position */ : 0;
            int32_t retBytesRead = -1;

            DIAG_DECLARE_FUNCTION("read");

            if (vfs_align && ((uint64_t)*buffer & ALIGNMENT_MASK(_4K)))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Write() unable to read into an unaligned buffer @%p", *buffer));
                return -1;
            }

            // If the client was asking to read more data than the buffer can take we should fail (as this means there is
            // a serious error in the client logic)
            if (requestSize > bufferSize)
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Attempt to read %d bytes into a buffer of size %d!", requestSize, bufferSize));
                return -1;
            }

            // Now sanity checks are done we will noodle the amount of data we read to fit the constraints of the
            // file system and the supplied buffer size.
            read_sz = block_offset + requestSize;

            // Adjust the read size so that we can read an integer number of blocks into the supplied buffer
            if (vfs_align)
            {
                // Our read can't go beyound the requested number of bytes as this would then mean a subsequent read
                // would be from the wrong place.
                // In the special case that we are being asked for less than a block of data (expected to only happen
                // when reading the last data from a fragment) we will align this up to a 4K block with the expectation
                // that there will be a seek call before the next call to read data is made).
                read_sz = (read_sz > _4K) ? ALIGN_DOWN_4K(read_sz) : ALIGN_UP_4K(read_sz);
                minRead = _4K;
            }
            else
            {
                minRead = 1;
            }

            read_sz = porting::min(read_sz, (XLONG)bufferSize);

            if (read_sz >= minRead)
            {
                error = SAM_Read(AVCU_SAM_CLIENT_ID, SAM_HANDLE(file), (XCHAR *)*buffer, read_sz, &read);
                if ((SAM_OK == error) || (error == SAM_EOF))
                {
                    if (read_sz != read)
                    {
                        DIAG_LOG_INFO(gAvcuSegmentId, ("SAM_Read() incomplete read - [expected %d, actual %d]", read_sz, read));
                        read_sz = read;
                    }
                    // Adjust the buffer pointer to match the start of "valid" data in the buffer
                    *buffer += block_offset;
                    // Move our read pointer on to the end of the block we've actually read
                    sam_obj->m_read_pos += read_sz - block_offset;
                    // Make the write pointer match the read pointer
                    sam_obj->m_write_pos = sam_obj->m_read_pos;
                    // Notify the client of the number of "valid" data bytes that were read.
                    retBytesRead = porting::min(static_cast<uint32_t>(read_sz - block_offset), requestSize);
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Read() failed with error %d to read from SAM file: %s", error, SAM_FILENAME(file).c_str()));

                    retBytesRead = -error;
                }
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Attempt to read less than alignment block (%d bytes) - %d bytes - into a buffer of size %d!", _4K, requestSize, bufferSize));
            }

            return retBytesRead;
        }

        uint32_t CacheFileSystemAccessorImpl::getAlignmentInBytes()
        {
            return _4K;
        }


        int CacheFileSystemAccessorImpl::truncate(ACCESSOR_HANDLE file, int64_t offset)
        {
            /* XI64 is a special type and has special needs! */
            XI64 offset_xi64;
            sam_attr *sam_obj = (sam_attr*)file;
            LONG_LONG_TO_XI64(offset, offset_xi64);
            int status = -1;

            DIAG_DECLARE_FUNCTION("truncate");

            SAM_STATUS error;
            if (SAM_OK == (error = SAM_Truncate(AVCU_SAM_CLIENT_ID, SAM_HANDLE(file), &offset_xi64)))
            {
                // We have a new size for the file - if our read or write pointers were in the
                // portion of the file that has been truncated we will move them to the
                // end of the file.
                int64_t newEnd = XI64ToInt64_t(offset_xi64);
                if (sam_obj->m_read_pos > newEnd) {
                    sam_obj->m_read_pos = newEnd;
                }
                if ( sam_obj->m_write_pos > newEnd) {
                    sam_obj->m_write_pos = newEnd;
                }
                status = 0;
            }
            else
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Truncate() failed with error %d to truncate SAM file: %s", error, SAM_FILENAME(file).c_str()));
            }

            return status;
        }

        void CacheFileSystemAccessorImpl::XtvfsTo8Dot3FileNameConverter::writeMapToFile()
        {
            SAM_STATUS error;
            XLONG file_handle;
            XI64 unused; /* not returned by XTVFS */

            DIAG_DECLARE_FUNCTION("writeMapToFile");

            XLONG flags = (SAM_MODE_CREATE | SAM_MODE_WRITE | SAM_MODE_DFS) /* Create the file if it does not exist and set read and write permissions. */
                        | (SAM_MODE_WR_ONLY | SAM_MODE_TRUNCATE);           /* Open the file for write and truncate is upon opening. */


            if (SAM_OK != (error = SAM_Open(AVCU_SAM_CLIENT_ID, (XCHAR *)m_filePath.c_str(), flags, &unused, &file_handle)))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Open() failed with error %d to open SAM file: %s", error, m_filePath.c_str()));
            }
            else
            {
                porting::string serialized_entry;

                /* Convert map to string.
                 */
                for (porting::map<porting::string, porting::string>::iterator it = m_map.begin(); it != m_map.end(); it++)
                {
                    serialized_entry += "{\"" + it->first  + "\",\"" + it->second + "\"}";
                }

                if (!serialized_entry.empty())
                {
                    XLONG n_written = 0;

                    if (SAM_OK == (error = SAM_Write(AVCU_SAM_CLIENT_ID, file_handle, (XCHAR *)serialized_entry.c_str(), (XLONG)serialized_entry.length(), &n_written)))
                    {
                        if (n_written == (XLONG)serialized_entry.length())
                        {
                            DIAG_LOG_INFO(gAvcuSegmentId, ("New entry added to the map file: \"%s\"", serialized_entry.c_str()));
                        }
                        else
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Write() incomplete write - [expected %d, actual %d]", serialized_entry.length(), n_written));
                        }
                    }
                }

                if (SAM_OK != (error = SAM_Close(AVCU_SAM_CLIENT_ID, file_handle)))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Close() failed with error %d to close SAM file: %s", error, m_filePath.c_str()));
                }
            }
        }

        void CacheFileSystemAccessorImpl::XtvfsTo8Dot3FileNameConverter::loadMapFromFile()
        {
            XLONG file_handle;
            SAM_STATUS error;
            XI64 unused_fileSize; /* not returned by XTVFS */

            DIAG_DECLARE_FUNCTION("loadMapFromFile");

            if (SAM_OK != (error = SAM_Open(AVCU_SAM_CLIENT_ID, (XCHAR *)m_filePath.c_str(), SAM_MODE_RD_ONLY, &unused_fileSize, &file_handle)))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Open() failed with error %d to open SAM file: %s", error, m_filePath.c_str()));
            }
            else
            {
                char buffer[1024];
                XLONG n_read = 0;

                m_map.clear();

                CacheFileSystemAccessorImpl::XtvfsTo8Dot3MapDeserializer deserialiser(m_map);

                do
                {
                    if (SAM_OK == (error = SAM_Read(AVCU_SAM_CLIENT_ID, file_handle, (XCHAR *)buffer, sizeof(buffer), &n_read)))
                    {
                        deserialiser.parseEntries(buffer, n_read);
                    }
                } while((error == SAM_OK) && (n_read == sizeof(buffer)));

                if (SAM_OK != (error = SAM_Close(AVCU_SAM_CLIENT_ID, file_handle)))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("SAM_Close() failed with error %d to close SAM file: %s", error, m_filePath.c_str()));
                }
            }
        }

        void CacheFileSystemAccessorImpl::XtvfsTo8Dot3FileNameConverter::removeMapping(porting::string &longFilename)
        {
            for (porting::map<porting::string, porting::string>::iterator it = m_map.begin(); it != m_map.end(); it++) {
                if (it->second == longFilename) {
                    m_map.erase(it);

                    writeMapToFile();

                    break;
                }
            }
        }

        porting::string CacheFileSystemAccessorImpl::XtvfsTo8Dot3FileNameConverter::to8Dot3Format(porting::string &originalFilename)
        {
            porting::string filename = originalFilename;
            loadMapFromFile();

            bool matchFound = false;
            // Do we already have this filename in our map? Do it the slow way since
            // the key is the truncated filename
            for (porting::map<porting::string, porting::string>::iterator it = m_map.begin();
                    (it != m_map.end()) && !matchFound; it++) {
                if (it->second == filename) {
                    filename = it->first;
                    matchFound = true;
                }
            }
            if (!matchFound) {
                // Find the last separator (if it exists)
                size_t lastSep = filename.rfind("\\");
                // Find the extension (if it exists)
                size_t extension = filename.rfind(".");
                // Take a copy of the old filename
                porting::string newExtension = "";
                // Truncate the extension (if required)
                if (extension != porting::string::npos) {
                    // extension is the position (counting from 0) of where the
                    // last '.' is in the filename
                    if (filename.length() - extension > 4) {
                        newExtension.assign(filename.substr(extension, 2));
                        newExtension.append("_1");
                        filename.replace(extension, filename.length(), newExtension);
                    } else {
                        newExtension.assign(filename.substr(extension, 4));
                    }
                } else {
                    extension = filename.length();
                }
                // Truncate the filename (if required)
                if (lastSep == porting::string::npos) {
                    lastSep = 0;
                } else {
                    lastSep++;
                }
                if (extension - lastSep > 8) {
                    porting::string newFilename = filename.substr(lastSep, 6);
                    int trunNum = 1;
                    char trunStr[3];
                    sprintf(trunStr, "_%d", trunNum);
                    filename.replace(lastSep, filename.length(), newFilename + porting::string(trunStr));
                    filename.append(newExtension);
                    while (m_map.find(filename) != m_map.end()) {
                        trunNum++;
                        sprintf(trunStr, "_%d", trunNum);
                        filename.replace(lastSep, filename.length(), newFilename + porting::string(trunStr));
                        filename.append(newExtension);
                    }
                }

                m_map[filename] = originalFilename;
            }

            return filename;
        }

        void CacheFileSystemAccessorImpl::XtvfsTo8Dot3MapDeserializer::parseEntries(const char * const buffer, uint32_t n_bytes)
        {
            for (uint32_t i = 0u; i < n_bytes; i++)
            {
                switch (buffer[i])
                {
                    case '{':
                        m_isKeyLoaded = false;
                        m_key.clear();
                        m_value.clear();
                    break;

                    case '}':
                        m_mapToUpdate[m_key] = m_value;
                    break;

                    case '"':
                         /* No action. Just move to next character. */
                    break;

                    case ',':
                         m_isKeyLoaded = true;
                    break;

                    default:
                        if (!m_isKeyLoaded)
                        {
                            m_key += buffer[i];

                        }
                        else
                        {
                            m_value += buffer[i];
                        }
                }
            }
        }

        bool CacheFileSystemAccessorImpl::remove(porting::string filename)
        {
            Utils::Lock::ScopedLock lock(m_fileNameConverterLock);

            porting::string filenameIn8Dot3Format = m_fileNameConverter.to8Dot3Format(filename);
            bool success = true;

            DIAG_DECLARE_FUNCTION("remove");

            SAM_STATUS error;
            if (SAM_OK != (error = SAM_Delete(AVCU_SAM_CLIENT_ID, (XCHAR*)filenameIn8Dot3Format.c_str())))
            {
                success = false;
                DIAG_LOG_WARN(gAvcuSegmentId, ("SAM_Delete() failed with error %d to delete SAM file: %s", error, filenameIn8Dot3Format.c_str()));
            }

            m_fileNameConverter.removeMapping(filename);

            return success;
        }

// A less nice way of having a callback executed from a C method, with some externing and some
// global locks to make sure don't have multiple callbacks going at the same time.

        CacheFileSystemAccessorImpl * f_callback_instance;
        Utils::Lock f_callback_mutex;

        extern "C" {
            int XtvfsFileEnumerationCallback(char * path, xtvfsStatusObject* pstat)
            {
                f_callback_instance->m_xtvfsFileList.push_back(path);
                return 0;
            }
        }


        void CacheFileSystemAccessorImpl::list_files(porting::string folder, porting::vector<porting::string> * files)
        {
            DIAG_DECLARE_FUNCTION("list_files");

            SAM_STATUS error;
            m_xtvfsFileList.clear();

            // Take the lock for accessing the callback method
            Utils::Lock::ScopedLock lock(f_callback_mutex);

            f_callback_instance = this;

            if (SAM_OK != (error = SAM_Enumerate(AVCU_SAM_CLIENT_ID, (XCHAR*)folder.c_str(), SAM_MATCH_FILES, (XCHAR*)"*", 1, ILLEGAL_CONTEXT, XtvfsFileEnumerationCallback)))
            {
                DIAG_LOG_WARN(gAvcuSegmentId, ("SAM_Enumerate() failed with error %d to list SAM files in folder: %s", error, folder.c_str()));
            }

            files->swap(m_xtvfsFileList);
        }

}






