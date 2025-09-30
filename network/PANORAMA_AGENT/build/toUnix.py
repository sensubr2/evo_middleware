

# http://docs.python.org/dev/howto/regex.html

import re
import sys
rSpace='[ \t]*'
rNotSpace='[^ \t]*'
def removeChr13(tSTR):
    regex1=re.compile('\r',re.MULTILINE)
    rSTR=regex1.sub(r'',tSTR)
    return rSTR
def removeChr9and32FromEOLine(tSTR):
    regex1=re.compile('\n([ \t]*)([^ \t]+.*)[ \t]+\n',re.MULTILINE)
    rSTR=tSTR
    for i in range(20):
        rSTR=regex1.sub(r'\n\1\2\n',rSTR)
    return rSTR

def readAllStdIn():
    lines=sys.stdin.readlines()
    linesAsStr=""
    for line in lines:
        linesAsStr+=line
    return linesAsStr
def mainTest():
    testText="bla\nbla\t\t \n   bla   \nbla\t          \nbla"
    print "\n\n"
    print repr(testText)
    print repr(removeChr9and32FromEOLine(testText))
def main():
    print removeChr9and32FromEOLine(removeChr13(readAllStdIn())),
    
if __name__ == "__main__":
    main()