/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.framework.parser.XMLParser
 *  File Name           :  XMLParser.java
 *  Author              :  prashanthnh 
 *
 *****************************************************************************
 */
package com.nds.droid.framework.parser;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.util.Stack;

import com.nds.droid.framework.util.TestLog;

public class XMLParser implements Parser {

    private ByteArrayInputStream reader;

    private Stack elements;

    private SimpleElement currentElement;

    private StringBuffer sb = null;

    private static final int[] cdata_start = { '<', '!', '[', 'C', 'D', 'A',
        'T', 'A', '[' };

    private static final int[] cdata_end = { ']', ']', '>' };

    public String currentTag = null;

    // tag types constants

    private static final String CLOSE_TAG = "</";

    private static final String INLINE_CLOSE_TAG = "/>";

    private static final String END_TAG = ">";

    private static final char OPEN_TAG = '<';

    private static final char CLOSE_TAG_CHAR = '>';

    XMLParser() {
    TestLog.fwLog("Entering XMLParser : constructor");
    elements = new Stack();
    currentElement = null;
    }

    public SimpleElement tokenize(ByteArrayInputStream byteStream)
        throws IOException {
    TestLog.fwLog("Entering XMLParser : tokenize");

    String tagName = null;
    String attributeName = null;
    String attributeValue = null;
    int index = 0;
    boolean isTagClosed = false;
    boolean isQuoted = true;

    reader = byteStream;

    // skip xml declaration or DocTypes
    skipPrologs();

    while (true) {
        // read complete one line, including "<" or "<\" and ">" or "/>"
        currentTag = readTag().trim();

        if (currentTag.startsWith(CLOSE_TAG)) { // "</"
        // close tag
        tagName = currentTag.substring(2, currentTag.length() - 1)
            .toLowerCase();

        // no open tag
        if (currentElement == null) {
            throw new IOException("Got close tag '" + tagName
                + "' without open tag.");
        }

        // close tag does not match with open tag
        if (!tagName.equals(currentElement.getTagName())) {
            throw new IOException("Expected close tag for '"
                + currentElement.getTagName() + "' but got '"
                + tagName + "'.");
        }

        if (elements.empty()) {
            // document processing is over
            return currentElement;
        } else {
            // pop up the previous open tag
            currentElement = (SimpleElement) elements.pop();
        }
        } else {
        // open tag or tag with both open and close tags
        index = currentTag.indexOf(" ");
        if (index < 0) {
            // tag with no attributes
            if (currentTag.endsWith(INLINE_CLOSE_TAG)) { // "/>"
            // close tag as well
            tagName = currentTag.substring(1,
                currentTag.length() - 2);
            currentTag = INLINE_CLOSE_TAG; // "/>"
            } else {
            // open tag
            tagName = currentTag.substring(1,
                currentTag.length() - 1);
            currentTag = "";
            }
        } else {
            // tag with attributes
            tagName = currentTag.substring(1, index);
            currentTag = currentTag.substring(index + 1);
        }

        // create new element

        SimpleElement element = new SimpleElement(tagName.toLowerCase());

        isTagClosed = false;
        while (currentTag.length() > 0) {
            // remove the prepend or trailing white spaces
            currentTag = currentTag.trim();

            if (currentTag.equals(INLINE_CLOSE_TAG)) { // "/>"
            // close tag
            isTagClosed = true;
            break;
            } else if (currentTag.equals(END_TAG)) { // ">"
            // open tag
            break;
            }

            index = currentTag.indexOf("=");
            if (index < 0) {
            throw new IOException("Invalid attribute for tag '"
                + tagName + "'.");
            }

            // get attribute name
            attributeName = currentTag.substring(0, index);
            currentTag = currentTag.substring(index + 1);

            // get attribute value
            isQuoted = true;
            if (currentTag.startsWith("\"")) {
            index = currentTag.indexOf('"', 1);
            } else if (currentTag.startsWith("'")) {
            index = currentTag.indexOf('\'', 1);
            } else {
            isQuoted = false;
            index = currentTag.indexOf(' ');
            if (index < 0) {
                index = currentTag.indexOf(CLOSE_TAG_CHAR); // '>'
                if (index < 0) {
                index = currentTag.indexOf('/');
                }
            }
            }

            if (index < 0) {
            throw new IOException("Invalid attribute for tag '"
                + tagName + "'.");
            }

            if (isQuoted) {
            attributeValue = currentTag.substring(1, index);
            } else {
            attributeValue = currentTag.substring(0, index);
            }

            // add attribute to the new element
            element.setAttribute(attributeName, attributeValue);

            currentTag = currentTag.substring(index + 1);
        }

        // read the text between the open and close tag
        if (!isTagClosed) {
            element.setText(readText());
        }

        // add new element as a child element to the current element
        if (currentElement != null) {
            String attribVal = element.getAttribute("enable");

            if (attribVal != "false") {
            currentElement.addChildElement(element);
            }

        }

        if (!isTagClosed) {
            if (currentElement != null) {
            elements.push(currentElement);
            }
            currentElement = element;
        } else if (currentElement == null) {
            // only has one tag in the document
            return element;
        }
        }
    }
    }
    
    /**
     * Kheni: Droid 2.0
     * Overridden Method to accept two integer skip counts
     * one for suite other for test case
     * based on these skip counts, executable suite list and test case list
     * are prepared in xml parser
     */
    public SimpleElement tokenize(ByteArrayInputStream byteStream, int suiteSkipCount, int tcSkipCount)
        throws IOException {
    TestLog.fwLog("Entering XMLParser : tokenize when reboot");

    String tagName = null;
    String attributeName = null;
    String attributeValue = null;
    int index = 0;
    boolean isTagClosed = false;
    boolean isQuoted = true;
    //flag used when parsing after reboot
    boolean isSuiteSkip = false;

    reader = byteStream;

    // skip xml declaration or DocTypes
    skipPrologs();

    while (true) {
        // read complete one line, including "<" or "<\" and ">" or "/>"
        currentTag = readTag().trim();
            TestLog.fwLog("GK: XMLParser : suiteCnt - " + suiteSkipCount + "tc cnt - " + tcSkipCount);
        if (currentTag.startsWith(CLOSE_TAG)) { // "</"
        // close tag
        tagName = currentTag.substring(2, currentTag.length() - 1)
            .toLowerCase();

        // no open tag
        if (currentElement == null) {
            throw new IOException("Got close tag '" + tagName
                + "' without open tag.");
        }

        // close tag does not match with open tag
        if (!tagName.equals(currentElement.getTagName())) {
            throw new IOException("Expected close tag for '"
                + currentElement.getTagName() + "' but got '"
                + tagName + "'.");
        }

        if (elements.empty()) {
            // document processing is over
            return currentElement;
        } else {
            // pop up the previous open tag
            currentElement = (SimpleElement) elements.pop();
        }
        } else {
        // open tag or tag with both open and close tags
        index = currentTag.indexOf(" ");
        if (index < 0) {
            // tag with no attributes
            if (currentTag.endsWith(INLINE_CLOSE_TAG)) { // "/>"
            // close tag as well
            tagName = currentTag.substring(1,
                currentTag.length() - 2);
            currentTag = INLINE_CLOSE_TAG; // "/>"
            } else {
            // open tag
            tagName = currentTag.substring(1,
                currentTag.length() - 1);
            currentTag = "";
            }
        } else {
            // tag with attributes
            tagName = currentTag.substring(1, index);
            currentTag = currentTag.substring(index + 1);
        }

        // create new element

        SimpleElement element = new SimpleElement(tagName.toLowerCase());

        isTagClosed = false;
        while (currentTag.length() > 0) {
            // remove the prepend or trailing white spaces
            currentTag = currentTag.trim();

            if (currentTag.equals(INLINE_CLOSE_TAG)) { // "/>"
            // close tag
            isTagClosed = true;
            break;
            } else if (currentTag.equals(END_TAG)) { // ">"
            // open tag
            break;
            }

            index = currentTag.indexOf("=");
            if (index < 0) {
            throw new IOException("Invalid attribute for tag '"
                + tagName + "'.");
            }

            // get attribute name
            attributeName = currentTag.substring(0, index);
            currentTag = currentTag.substring(index + 1);

            // get attribute value
            isQuoted = true;
            if (currentTag.startsWith("\"")) {
            index = currentTag.indexOf('"', 1);
            } else if (currentTag.startsWith("'")) {
            index = currentTag.indexOf('\'', 1);
            } else {
            isQuoted = false;
            index = currentTag.indexOf(' ');
            if (index < 0) {
                index = currentTag.indexOf(CLOSE_TAG_CHAR); // '>'
                if (index < 0) {
                index = currentTag.indexOf('/');
                }
            }
            }

            if (index < 0) {
            throw new IOException("Invalid attribute for tag '"
                + tagName + "'.");
            }

            if (isQuoted) {
            attributeValue = currentTag.substring(1, index);
            } else {
            attributeValue = currentTag.substring(0, index);
            }

            // add attribute to the new element
            element.setAttribute(attributeName, attributeValue);

            currentTag = currentTag.substring(index + 1);
        }

        // read the text between the open and close tag
        if (!isTagClosed) {
            element.setText(readText());
        }

        // add new element as a child element to the current element
        if (currentElement != null) {
            String attribVal = element.getAttribute("enable");

            if (attribVal != "false") {
                /*
                 * logic to ingnore suites and test cases when suiteSkipCount
                 * and tcSkipCount are valid and greater than zero
                 */
                if((tcSkipCount == 0) && (suiteSkipCount == 0)) {
                                    TestLog.fwLog("XMLParser : tokenize: suiteCnt, tcSkipCnt are 0 ");
            currentElement.addChildElement(element);
                } else if ((suiteSkipCount > 0) && (isTagClosed == false)) {
                    TestLog.fwLog("XMLParser : tokenize: suiteCnt " + suiteSkipCount);
                    suiteSkipCount--;
                    if(suiteSkipCount == 0) {
                        TestLog.fwLog("XMLParser : tokenize: if suiteSkipCount becomes 0, then enable suiteSkip");  
                        isSuiteSkip = true;
                    }
                } else if( (isTagClosed == false) && (isSuiteSkip) ) {
                    TestLog.fwLog("XMLParser : tokenize: once next suite is acquired, set isSuiteSkip");
                    currentElement.addChildElement(element);
                    isSuiteSkip = false;
                } else if((tcSkipCount > 0) && (suiteSkipCount == 0) && (isTagClosed == true) && (!isSuiteSkip)) {
                    TestLog.fwLog(" XMLParser : tokenize: tcCnt " + tcSkipCount);
                    tcSkipCount--;
                } else if( (suiteSkipCount == 0) && (isTagClosed == false)) {
                    TestLog.fwLog("XMLParser : tokenize: suite cnt 0");
                    currentElement.addChildElement(element);
                }
            }
        }

        if (!isTagClosed) {
            if (currentElement != null) {
            elements.push(currentElement);
            }
            currentElement = element;
        } else if (currentElement == null) {
            // only has one tag in the document
            return element;
        }
        }
    }
    }

    /**
     * Kheni: Droid 2.0
     * Overridden Method to accept integer sequence skip count
     * based on the skip count sequence list for test case
     * are prepared in xml parser
     */
    public SimpleElement tokenize(ByteArrayInputStream byteStream, int sequenceSkipCount)
        throws IOException {
    TestLog.fwLog("Entering XMLParser : tokenize with sequence skip cnt after reboot : " + sequenceSkipCount);

    String tagName = null;
    String attributeName = null;
    String attributeValue = null;
    int index = 0;
    boolean isTagClosed = false;
    boolean isQuoted = true;

    reader = byteStream;

    // skip xml declaration or DocTypes
    skipPrologs();

    while (true) {
        // read complete one line, including "<" or "<\" and ">" or "/>"
        currentTag = readTag().trim();
        if (currentTag.startsWith(CLOSE_TAG)) { // "</"
        // close tag
        tagName = currentTag.substring(2, currentTag.length() - 1)
            .toLowerCase();

        // no open tag
        if (currentElement == null) {
            throw new IOException("Got close tag '" + tagName
                + "' without open tag.");
        }

        // close tag does not match with open tag
        if (!tagName.equals(currentElement.getTagName())) {
            throw new IOException("Expected close tag for '"
                + currentElement.getTagName() + "' but got '"
                + tagName + "'.");
        }

        if (elements.empty()) {
            // document processing is over
            return currentElement;
        } else {
            // pop up the previous open tag
            currentElement = (SimpleElement) elements.pop();
        }
        } else {
        // open tag or tag with both open and close tags
        index = currentTag.indexOf(" ");
        if (index < 0) {
            // tag with no attributes
            if (currentTag.endsWith(INLINE_CLOSE_TAG)) { // "/>"
            // close tag as well
            tagName = currentTag.substring(1,
                currentTag.length() - 2);
            currentTag = INLINE_CLOSE_TAG; // "/>"
            } else {
            // open tag
            tagName = currentTag.substring(1,
                currentTag.length() - 1);
            currentTag = "";
            }
        } else {
            // tag with attributes
            tagName = currentTag.substring(1, index);
            currentTag = currentTag.substring(index + 1);
        }

        // create new element

        SimpleElement element = new SimpleElement(tagName.toLowerCase());

        isTagClosed = false;
        while (currentTag.length() > 0) {
            // remove the prepend or trailing white spaces
            currentTag = currentTag.trim();

            if (currentTag.equals(INLINE_CLOSE_TAG)) { // "/>"
            // close tag
            isTagClosed = true;
            break;
            } else if (currentTag.equals(END_TAG)) { // ">"
            // open tag
            break;
            }

            index = currentTag.indexOf("=");
            if (index < 0) {
            throw new IOException("Invalid attribute for tag '"
                + tagName + "'.");
            }

            // get attribute name
            attributeName = currentTag.substring(0, index);
            currentTag = currentTag.substring(index + 1);

            // get attribute value
            isQuoted = true;
            if (currentTag.startsWith("\"")) {
            index = currentTag.indexOf('"', 1);
            } else if (currentTag.startsWith("'")) {
            index = currentTag.indexOf('\'', 1);
            } else {
            isQuoted = false;
            index = currentTag.indexOf(' ');
            if (index < 0) {
                index = currentTag.indexOf(CLOSE_TAG_CHAR); // '>'
                if (index < 0) {
                index = currentTag.indexOf('/');
                }
            }
            }

            if (index < 0) {
            throw new IOException("Invalid attribute for tag '"
                + tagName + "'.");
            }

            if (isQuoted) {
            attributeValue = currentTag.substring(1, index);
            } else {
            attributeValue = currentTag.substring(0, index);
            }

            // add attribute to the new element
            element.setAttribute(attributeName, attributeValue);

            currentTag = currentTag.substring(index + 1);
        }

        // read the text between the open and close tag
        if (!isTagClosed) {
            element.setText(readText());
        }

        // add new element as a child element to the current element
        if (currentElement != null) {
            String attribVal = element.getAttribute("enable");

            if (attribVal != "false") {
                String val = element.getAttribute("name");
                TestLog.fwLog("XMLParser : tokenize: val " + val);
                if(val.startsWith("Sequence")) {
                if(sequenceSkipCount > 0) {
                    TestLog.fwLog("XMLParser : tokenize: sequenceSkipCount " + sequenceSkipCount);
                    sequenceSkipCount--;
                } else {
                    TestLog.fwLog("XMLParser : tokenize: addChildElement1 ");
                    currentElement.addChildElement(element);
                }
                } else {
                    TestLog.fwLog("XMLParser : tokenize: addChildElement2 ");
                    currentElement.addChildElement(element);
                }
            }
        }

        if (!isTagClosed) {
            if (currentElement != null) {
            elements.push(currentElement);
            }
            currentElement = element;
        } else if (currentElement == null) {
            // only has one tag in the document
            return element;
        }
        }
    }
    }

    public void cleanUp() {
    TestLog.fwLog("Entering XMLParser : cleanUp");

    if (elements != null) {
        elements.removeAllElements();
        elements = null;
    }

    if (currentElement != null) {
        currentElement = null;
    }

    if (reader != null) {
        reader = null;
    }
    }

    /**
     * peek() -
     * 
     * @return
     * @throws IOException
     */
    private int peek() throws IOException {
    int result = 0;

    reader.mark(1);
    result = reader.read();
    reader.reset();

    return result;
    }

    private void peek(int[] buffer) throws IOException {
    int i = 0;

    reader.mark(buffer.length);
    for (i = 0; i < buffer.length; i++) {
        buffer[i] = reader.read();
    }
    reader.reset();
    }

    private void skipWhitespace() throws IOException {
    while (isWhitespace((char) peek())) {
        reader.read();
    }
    }

    private boolean isWhitespace(char ch) {
    /*
     * ' ' blank '\t' tab '\n' new line '\f' form feed '\r' carriage return
     */

    if ((ch == ' ') || (ch == '\t') || (ch == '\n') || (ch == '\f')
        || (ch == '\r')) {
        return true;
    }
    return false;
    }

    private void skipProlog() throws IOException {
    // skip "<?" or "<!"

    reader.skip(2);

    while (true) {
        int next = peek();

        if (next == CLOSE_TAG_CHAR) { // '>'
        reader.read();
        break;
        } else if (next == OPEN_TAG) { // '<'
        // nesting prolog
        skipProlog();
        } else {
        reader.read();
        }
    }
    }

    private void skipPrologs() throws IOException {
    TestLog.fwLog("Entering XMLParser : skipProlog");

    while (true) {
        try {
        skipWhitespace();

        int[] next = new int[2];
        peek(next);

        if (next[0] != OPEN_TAG) { // '<'
            throw new IOException("Expected '<' but got '"
                + (char) next[0] + "'.");
        }

        if ((next[1] == '?') || (next[1] == '!') || (next[1] == '-')) {
            skipProlog();
        } else {
            break;
        }
        } catch (IOException e) {
        TestLog.fwLog("Error in XML Prologs [comments not in proper]");
        throw new IOException("Error in XML comments " + e.getMessage());
        }

    }
    }

    /**
     * ConfigFileParser :: readTag() - reads the tag
     * 
     * @return
     * @throws IOException
     */
    private String readTag() throws IOException {
    TestLog.fwLog("Entering XMLParser : readTag");

    sb = new StringBuffer();
    int next = 0;

    skipWhitespace();

    next = peek();
    if (next != OPEN_TAG) { // '<'
        throw new IOException("Expected < but got " + (char) next);
    }

    sb.append((char) reader.read());
    while (peek() != CLOSE_TAG_CHAR) { // '>'
        sb.append((char) reader.read());
    }

    sb.append((char) reader.read());

    return sb.toString();
    }

    /**
     * ConfigFileParser :: readTest() - method to read the text between (open &
     * close) tags. eg: <name>NDS</name> where "NDS" is the text.
     * 
     * @return
     * @throws IOException
     */
    private String readText() throws IOException {

    TestLog.fwLog("Entering XMLParser : readText");
    StringBuffer sb = new StringBuffer();

    int[] next = new int[cdata_start.length];
    peek(next);
    if (compareIntArrays(next, cdata_start) == true) {
        // CDATA
        reader.skip(next.length);

        int[] buffer = new int[cdata_end.length];
        while (true) {
        peek(buffer);

        if (compareIntArrays(buffer, cdata_end) == true) {
            reader.skip(buffer.length);
            break;
        } else {
            sb.append((char) reader.read());
        }
        }
    } else {
        while (peek() != OPEN_TAG) { // '<'
        sb.append((char) reader.read());
        }
    }

    return sb.toString();
    }

    /**
     * Utility method to compare two int arrays
     * 
     * @param a1
     *            - array1
     * @param a2
     *            - array2
     * @return - true : if both arrays contents are same. - false : otherwise
     */
    private boolean compareIntArrays(int[] a1, int[] a2) {
    TestLog.fwLog("Entering XMLParser : compareIntArrays");
    if (a1.length != a2.length) {
        return false;
    }

    for (int i = 0; i < a1.length; i++) {
        if (a1[i] != a2[i]) {
        return false;
        }
    }

    return true;
    }
}
