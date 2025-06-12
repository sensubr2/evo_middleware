#!/bin/bash

CHECKSCRIPT=utils/JenkinsScripts/checkForNewlinesAtEndOfFile.sh

RESULT=0

for d in inc src test/ComponentTests test/MockTests test/UnitTests
do
    echo "Checking $d for newlines"
    OUTPUT=$($CHECKSCRIPT $d)
    if [ "x$OUTPUT" != "x" ]; then
        echo "$OUTPUT"
        RESULT=1
    fi
done

if [ $RESULT -ne 0 ]; then
    echo "ERROR: Found file(s) without newline at end"
fi
exit $RESULT
