#ifndef FILESESSIONOUTPUT_H
#define FILESESSIONOUTPUT_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "SessionOutput.h"

#include <fstream>
#include <string>

/**
 * Output content to a file.
 */
class FileSessionOutput : public SessionOutput {
public:
    /**
     * Construct output for given filename.
     * @param filename The filename to output to.
     */
    explicit FileSessionOutput(const std::string &filename);
    
    /**
     * Write some data to the output file.
     * @param ts Data pointer.
     * @param tsLength Data length.
     */
    virtual void handleData(const char* const ts, const unsigned long tsLength);
private:
    /// Output file.
    std::ofstream m_output;
};

#endif // TESTER_ENABLE_WEB_INTERFACE

#endif

