#!/usr/bin/env python3
#
# Usage: logtompd.py [-h] [-p PREFIX] output [logfile [logfile ...]]
#
# output is a filename which acts as pattern. If set to base.mpd, the resulting mpds are named like this:
#        base.mpd -> base.F<n>.<mpd_index>.<start>-<end>.mpd
#        Where:
#        - Fn is the ordinality of input file in <file1> <file2>... list
#        - <start> is line number where first MPD_NUM_LINES: serialization header line was found
#        - <end> is line number where last MPD: serialization line was found
#        - <mpd_index> is index of the mpd in the file.
#
# PREFIX is a prefix to use while skimming for logs, default is MPD. This makes the script look for lines of
#        the form:
#  .... PREFIX_NUM_LINES:N
#  .... PREFIX:....base64....
#  .. // NN lines
#  .... PREFIX:....base64....
#
# logfile is one or more logfiles to process. If no logfile argument is provided the standard input is used. If '-'
#         is pased as one of the logfile, the standard input used in its place.
#
# For speed its better to pre-filter-out interesting bits. For e.g: using a command like below where mpdlogs.txt becomes
# the clean source. However line numbers placed in out file names would become difficult to use - you'd have to combine
# the line number mentioned to get to line on mpdlogs.txt and user the line number in that line to go to the original
# line.
#
# egrep -n '(MPD_NUM_LINES|MPD:|Dumping blob named)' < mwlogs.txt > mpdlogs.txt

from pathlib import Path

import argparse
import zlib
import base64
import sys
import re
import fileinput

debug=""

def deser(mpd_id, out, data, startline, endline):
    """ De-serialize the MPD from deflated b64 encoded string. """
    global debug
    try:
        debug = data
        if len(data) > 0:
            debug = zlib.decompress(base64.b64decode(data))
            if  ((debug[-1] < 32) and (debug[-1] != 10)) or (debug[-1] > 127): # For consuming old buggy logs
                debug = debug[:-1] # clip the last char if non printable
            mpd = debug.decode('utf-8')
            ofile = out.with_suffix(f'{mpd_id}'+out.suffix)
            print(f"Writing MPD from {startline}-{endline} -> {ofile}.")
            with ofile.open('w') as of:
                of.write(mpd)
        else: # Ignore
            print(f"No data (Two instances of seperator)");
    except Exception as e:
        print(f"Failed to deserialize MPD at {startline}-{endline}: {e.__class__.__name__} {e}")

def dump(logfiles, outname, prefix):
    """ Grok serialized MPDs from log files given in logfiles parameter. Using
    outname as output file template """

    print(f"Using prefix '{prefix}'.")

    mk_mpd_fn = lambda fn,idx,s,e: f".F{fn}.{str(idx).zfill(4)}.{s}-{e}"
    mpd_header_re = re.compile(f'(.*){prefix}'+r'_NUM_LINES:([0-9]+)')
    mpd_re = re.compile(f'(.*){prefix}'+r':([a-zA-Z0-9\+/=]{1,64})')

    out = Path(outname) # Base output filename
    try:
        out.parent.absolute().mkdir()
    except FileExistsError:
        pass
    with fileinput.input(files=logfiles) as loglines:
        b = ""
        mpd_start = 0
        mpd_end = 0

        mpd_seen = 0
        mpd_closed = 0
        in_mpd_burst = False

        logfileno = 0
        lcount = 0
        try:
            for l in loglines:
                line_idx = loglines.filelineno()

                # Between files
                if loglines.isfirstline():
                    if mpd_seen > mpd_closed:
                        deser(mk_mpd_fn(logfileno, mpd_seen, mpd_start, mpd_end), out, b, mpd_start, mpd_end)
                        b = ""
                    logfileno = logfileno + 1
                    mpd_seen = 0
                    mpd_closed = 0
                    in_mpd_burst = False

                # Matches
                m_header = mpd_header_re.match(l)
                m = mpd_re.match(l)

                # New Blob
                if m_header:
                    if (lcount > 0):
                        print(f"New blob found before enough lines ({lcount}) for old one wass seen. More needed for the block {mpd_start}-{mpd_end}. Trying to deserialize anyway.")
                        deser(mk_mpd_fn(logfileno, mpd_seen, mpd_start, mpd_end), out, b, mpd_start, mpd_end)
                    lcount = int(m_header.groups()[-1])
                    if not in_mpd_burst: # First of data lines
                        mpd_seen = mpd_seen + 1
                        in_mpd_burst = True
                        mpd_start = line_idx
                        b = ""

                # "MPD:..."
                if m:
                    if lcount > 0:
                        b = b + m.groups()[-1]
                        lcount = lcount - 1
                        mpd_end = line_idx
                        if lcount == 0:
                            in_mpd_burst = False
                            mpd_closed = mpd_closed + 1
                            deser(mk_mpd_fn(logfileno, mpd_seen, mpd_start, mpd_end), out, b, mpd_start, mpd_end)
                            b = ""
                    else:
                        print(f"Stray lines found, ignoring.")

        except UnicodeDecodeError as e:
            print(f"""
            Unicode decode failed while reading the file '{loglines.filename()}'.

            You could probably fix the file or filter out the strings through the 'strings' command
            and pass it to this program. The MPD will be unaffected. For e.g, like this:

            strings logfile.txt | python3 logtompd.py ....""")

        if mpd_seen > mpd_closed:
            deser(mk_mpd_fn(logfileno, mpd_seen, mpd_start, mpd_end), out, b, mpd_start, mpd_end)

def setup_arguments(parser):
    parser.add_argument("-p", "--prefix",
                        help="Log file carries header like '<prefix>_NUM_LINES:NN' and '<prefix>:...base64 data..' Uses 'MPD' by default", default='MPD')
    parser.add_argument("output", nargs=1,
                        help="Output base file name. Given a path like output/base.mpd, the files would be named output/base.F<n>.<mpd_index>.<start>-<end>.mpd")
    parser.add_argument("logfile", nargs='*', help="One or more log files, would wait on standard input if nothing is given.")

def main():
    global args
    parser = argparse.ArgumentParser()
    setup_arguments(parser)
    try:
        args = parser.parse_args()
        logfiles = [] + args.logfile
        dump(logfiles, args.output[0], args.prefix)
    except Exception as e:
        print(f"{e.__class__.__name__}:", ', '.join([str(a) for a in e.args]))
        traceback.print_tb(e)
        return 1

if __name__ == "__main__":
    sys.exit(main())

