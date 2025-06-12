#include "ABR.h"
#include "PortableObjects.h"

#ifdef WRITE_STREAM_STATISTICS
#include <fstream>
#include "gtest/gtest.h"
#endif

#ifndef STATDUMPER_H
#define STATDUMPER_H

#define STAT_DUMPER_EXTENSION_HTML ".html"
#define STAT_DUMPER_EXTENSION_CSV ".csv"

#if !defined(ABR_NO_STL) && defined(WRITE_STREAM_STATISTICS)
/// define to select stats output type, change STAT_DUMPER_EXTENSION_HTML to STAT_DUMPER_EXTENSION_CSV for csv output
#define STAT_DUMPER_EXTENSION STAT_DUMPER_EXTENSION_HTML
#else
/// define to select stats output type, but output is unavailable without STL support
#define STAT_DUMPER_EXTENSION ".no_output"
#endif

namespace abr {
    namespace test {
        /**
         * Class to log ABR_FEEDBACK_DETAIL statistics 
         * This class contains the main interface, derived classes implement the logging to file
         */
        class StatDumper {
        public:
            StatDumper() : m_testCounter(0), m_inTestCase(0) {}
            virtual ~StatDumper() {}
            /**
             * Insert a new header into the file to mark the start of the test
             */
            void startTestCase() {
                if(m_inTestCase == 0) {
                    ++m_testCounter;
                    if(isOutputAvailable()) {
                        printTestCaseHeader();
                    }
                }
                ++m_inTestCase;
            }
            /**
             * Insert a new footer into the file to mark the end of the test
             */
            void endTestCase() {
                if(--m_inTestCase == 0) {
                    if(isOutputAvailable()) {
                        printTestCaseFooter();
                    }
                }
            }
            /**
             * Dump the stats against the time specified
             * @param[in] time Elapsed time since start of test in milliseconds
             * @param[in] feedback Statistics to log
             */
            void dump(const AbsoluteTimeValue time, const ABR_FEEDBACK_DETAIL &feedback) {
                if(isOutputAvailable()) {
                    printStatistics(time, feedback);
                }

            }
        protected:
            virtual void printTestCaseHeader() {}
            virtual void printTestCaseFooter() {}
            virtual void printStatistics(const AbsoluteTimeValue time, const ABR_FEEDBACK_DETAIL &feedback) {}
            // returns true if the print* functions can be called safely
            virtual bool isOutputAvailable() { return false; }
            ///Counter for each test
            int m_testCounter;
        private:
            /// Counter for nested startTestCase() calls, nested calls are ignored
            int m_inTestCase;
        };

#if !defined(ABR_NO_STL) && defined(WRITE_STREAM_STATISTICS)
        /**
        * Base class to write stats out to a file, just implements opening the output file
        * Explicitly using std rather than porting as this is STL only.
        */
        class StatDumperFile : public StatDumper {
        public:
            StatDumperFile(const char *const fileName) : m_o(fileName) {}
        protected:
            virtual bool isOutputAvailable() { return m_o.is_open(); }

            std::string getTestName() const {
                std::stringstream str;
                const ::testing::TestInfo* const test_info = ::testing::UnitTest::GetInstance()->current_test_info();
                if(test_info != NULL) {
                    str << "" << test_info->test_case_name() << "." << test_info->name();
                } else {
                    str << "Test " << m_testCounter;
                }
                return str.str();
            }
            ///File output
            std::ofstream m_o;
        };

        /// Class to write stats out to a file in HTML format, using http://dygraphs.com Javascript library for graphing results
        class StatDumperHtml : public StatDumperFile {
            static const unsigned long maxBitrate = 10000000; // Max graphed bitrate is 10 Mb/s
        public:
            StatDumperHtml(const char *const fileName, const char* const title) : StatDumperFile(fileName) {
                if(m_o.is_open()) {
                    m_o << "<!DOCTYPE html>\n"
                        << "<html>\n"
                        << "<head>\n"
                        << "<title>" << title << "</title>\n"
                        << "<script type='text/javascript'\n"
                        << "  src='http://dygraphs.com/1.0.0/dygraph-combined.js'></script>\n"
                        << "<script type='text/javascript'>\n"
                        << " function make_graph(data, divName, title) {\n"
                        << "  if(data.length > 1) {\n"
                        << "   g = new Dygraph(\n"
                        << "     // containing div\n"
                        << "     document.getElementById(divName),\n"
                        << "     // array data\n"
                        << "     data,\n"
                        << "     {\n"
                        << "       labels: [ 'Time', 'Observed Transfer Rate', 'Advertised Content Rate', 'Observed Content Rate', 'Buffer Duration' ],\n"
                        << "       title: title,\n"
                        << "       'Buffer Duration': {\n"
                        << "         axis: {}\n"
                        << "       },\n"
                        << "       labelsKMB: true,\n"
                        << "       xlabel: 'Time (s)',\n"
                        << "       ylabel: 'Bitrate (bps)',\n"
                        << "       y2label: 'Buffer (s)',\n"
                        << "       yAxisLabelWidth: 60,\n"
                        << "       drawPoints: true,\n"
                        << "       pointSize: 3,\n"
                        << "       highlightCircleSize: 4.5,\n"
                        << "     });\n"
                        << "   }\n"
                        << " }\n"
                        << "</script>\n"
                        << "</head>\n"
                        << "<body>\n"
                        << "<noscript>Javascript is disabled or not supported, graphs are unavailable!</noscript>" << std::endl;
                }
            }
            ~StatDumperHtml() {
                if(m_o.is_open()) {
                    m_o << "</body>\n"
                        << "</html>" << std::endl;
                }
            }

        protected:
            virtual void printTestCaseHeader() {
                m_o << "<div id='graphdiv" << m_testCounter << "' style='width:100%;'></div>\n"
                    << "<script type='text/javascript'>\n"
                    << " make_graph( [" << std::endl;
            }
            virtual void printTestCaseFooter() {
                m_o << " ], 'graphdiv" << m_testCounter << "',\n"
                    << " '" << getTestName() << "');\n"
                    << "</script>\n"
                    << "<noscript>Graph for "<< getTestName() << "</noscript>\n"
                    << "<br/>" << std::endl;
            }
            static unsigned long cappedBitrate(unsigned long bitrate) {
                return (bitrate > maxBitrate ? maxBitrate : bitrate);
            }
            virtual void printStatistics(const AbsoluteTimeValue time, const ABR_FEEDBACK_DETAIL &feedback) {
                // Outputs time in seconds, converts milliseconds to floating-point seconds
                // Caps max bitrate to prevent graph scaling issues
                m_o << "  [ "
                    << time/1000.0 << ", " 
                    << cappedBitrate(feedback._observedBitrate) << ", " 
                    << cappedBitrate(feedback._downloadedChunkBitrate) << ", " 
                    << cappedBitrate(feedback._downloadedChunkObservedBitrate) << ", " 
                    << feedback._bufferDuration/1000.0
                    << "],"
                    << std::endl;
            }
        };

        /// Class to write stats out to a file in CSV format.
        class StatDumperCSV : public StatDumperFile {
        public:
            StatDumperCSV(const char *const fileName) : StatDumperFile(fileName) {
            }
        protected:
            /**
            * Insert a new header into the file to mark the start of the test
            */
            virtual void printTestCaseHeader() {
                m_o << getTestName() << std::endl;
                m_o << "Time, Observed Transfer Rate, Advertised Content Rate, Observed Content Rate, Buffer Duration" << std::endl;
            }
            /**
            * Dump the stats against the time specified
            */
            virtual void printStatistics(const AbsoluteTimeValue time, const ABR_FEEDBACK_DETAIL &feedback) {
                m_o << time << ", " 
                    << feedback._observedBitrate << ", " 
                    << feedback._downloadedChunkBitrate << ", " 
                    << feedback._downloadedChunkObservedBitrate << ", " 
                    << feedback._bufferDuration 
                    << std::endl;
            }
        };
#endif
        /// creates a StatDumper based on the filename you give
        porting::auto_ptr<StatDumper> createStatDumper(const char* const filename, const char* const title) {
            porting::auto_ptr<StatDumper> sd(new StatDumper());
#if !defined(ABR_NO_STL) && defined(WRITE_STREAM_STATISTICS)
            if(strstr(filename, STAT_DUMPER_EXTENSION_CSV) != NULL) {
                sd.reset(new StatDumperCSV(filename));
            } else if(strstr(filename, STAT_DUMPER_EXTENSION_HTML) != NULL) {
                sd.reset(new StatDumperHtml(filename, title));
            } else {
                // MISRA requirement to terminate if-else-if with an unconditional else
            }
#endif
            return sd;
        }
    }
}
#endif //STATDUMPER_H
