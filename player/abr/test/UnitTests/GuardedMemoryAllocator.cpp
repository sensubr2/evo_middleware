#include "AbrCommon.h"

#ifdef WIN32
#include <Windows.h>
#else
#include <sys/mman.h>
#endif

#include "GuardedMemoryAllocator.h"

namespace abr {

    int getPageSize() {
#ifdef WIN32
        SYSTEM_INFO si;
        ::GetSystemInfo(&si);
        return si.dwPageSize;
#else
        return sysconf(_SC_PAGE_SIZE);
#endif
        // if no pagesize is known then skip
        return -1;
    }

    void* allocatePageAligned(int length) {
#ifdef WIN32
        return ::VirtualAlloc(NULL, length, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
#else
        return mmap(NULL, length, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
#endif
        return NULL;
    }

    void freePageAligned(void* ptr, int length) {
#ifdef WIN32
        ::VirtualFree(ptr, 0, MEM_RELEASE);
#else
        munmap(ptr, length);
#endif
    }

    void removePageAccess(void* ptr, int length) {
#ifdef WIN32
        DWORD oldProtect;
        ::VirtualProtect(ptr, length, PAGE_NOACCESS, &oldProtect);
#else
        mprotect(ptr, length, PROT_NONE);
#endif
    }

    GuardedBuffer::GuardedBuffer(size_t length) : m_buffer(NULL), m_bufferLength(0), m_pageBuffer(NULL), m_pageBufferLength(0) {
        const int pageSize = getPageSize();
        if(pageSize > 0) {
            const int numPages = (length / pageSize) + ((length % pageSize > 0) ? 1 : 0);
            const size_t allocSize = pageSize * (numPages + 1);
            m_pageBuffer = allocatePageAligned(allocSize);
            if(m_pageBuffer != NULL) {
                m_pageBufferLength = allocSize;

                memset(m_pageBuffer, 0xCD, allocSize);
                unsigned char* lastPage = static_cast<unsigned char*>(m_pageBuffer) + pageSize * numPages;
                removePageAccess(lastPage, pageSize);

                m_buffer = lastPage - length;
                m_bufferLength = length;
            }
        }

        if(m_buffer == NULL) {
            m_buffer = new unsigned char[length];
            m_bufferLength = length;
        }
    }
    GuardedBuffer::~GuardedBuffer() {
        if(m_pageBuffer == NULL) {
            delete [] m_buffer;
        } else {
            freePageAligned(m_pageBuffer, m_pageBufferLength);
        }
        m_buffer = NULL;
    }

}; // namespace abr
