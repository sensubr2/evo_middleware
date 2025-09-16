The tool is based upon mtrace see http://man7.org/linux/man-pages/man3/mtrace.3.html

How the tool works ?
"	Override standard uClibc calls for malloc, calloc, realloc and free
"	Add trace prints in format that is in-line with mtrace tool
"	Post process with trace_malloc.py script to generate report on heap usage

What does trace_malloc.py do and why is it required ?
evo_mtrace.so don't do any run time processing it works more like a logger
for heap allocation and de-allocation calls. This is done to reduce
computational overhead. trace_malloc.py use standard mtrace tool to analyses
if there are any memory leaks. If yes, it uses addr2line tool to present
stack information in human readable format.


What is the overhead in using this tool ?
"	At run time each allocation involves a file write of about 95 bytes (we are
trying to optimize this with buffered writes, work in progress)


Are there any compile time changes required ?
"	Yes, in platform.mk gcc compiler option -fasynchronous-unwind-tables is
required to be added to get stack trace
"	Also in evolution stack, we mostly use pooled malloc's, this tool cannot
track it. Some modification will be required to replace pooled mallocs to
system mallocs (see sample attached)


Run Commands - STB
==================
export MALLOC_TRACE=./mtrace_mips.log
LD_PRELOAD=./evo_mtrace.so ./mor_epg_MEGACABLE

This will generate mtrace_mips.log

Run commands - report
=====================
python mtrace.py mor_epg_MEGACABLE mtrace_mips.log >> results.log

