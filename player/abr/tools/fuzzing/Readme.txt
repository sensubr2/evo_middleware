Install AFL before using these tools: http://lcamtuf.coredump.cx/afl/.
This will create afl-fuzz and afl-gcc / afl-g++ tools.

Set AFL_HOME environment variable to the location where AFL is installed.
By default this is $HOME/ABR/tools/fuzzing/afl-2.52b/

From the base ABR directory, run tools/fuzzing/scripts/afl-build.sh
This generates instrumented versions of the unittest binary.

Dictionaries can be used in conjunction with the -x option to allow 
the fuzzer to effortlessly explore the grammar of some of the more 
verbose data formats or languages.

Use afl-fuzz to test the binary:
$AFL_HOME/afl-fuzz -i <testcases_dir> -o <results_dir> -x <dictionary_file> -- binary -

Results will be in <results_dir> directory.
<testcases_dir> directory contain the input files that will be used by fuzzer.
