#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "FileSessionOutput.h"

FileSessionOutput::FileSessionOutput(const std::string &filename) : m_output(filename.c_str(), std::ios_base::binary | std::ios_base::trunc) {
}
    
void FileSessionOutput::handleData(const char* const ts, const unsigned long tsLength) {
    m_output.write(ts, tsLength);
}

#endif // TESTER_ENABLE_WEB_INTERFACE

