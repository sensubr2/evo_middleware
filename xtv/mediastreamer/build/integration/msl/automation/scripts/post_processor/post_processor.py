# -*- coding: utf-8 -*-
# vim:fileencoding=utf-8

# open issues in github
# http://github.com/tomerfiliba/plumbum/issues/17
# http://github.com/tomerfiliba/plumbum/issues/18

import sys
import os.path
import json
import subprocess
try:
    from subprocess import check_output
except ImportError:
    # taken from http://gist.github.com/1027906
    def check_output(*popenargs, **kwargs):
        r"""Run command with arguments and return its output as a byte string.

        Backported from Python 2.7 as it's implemented as pure python on stdlib.

        >>> check_output(['/usr/bin/python', '--version'])
        Python 2.6.2
        """
        process = subprocess.Popen(stdout=subprocess.PIPE, *popenargs, **kwargs)
        output, unused_err = process.communicate()
        retcode = process.poll()
        if retcode:
            cmd = kwargs.get("args")
            if cmd is None:
                cmd = popenargs[0]
            error = subprocess.CalledProcessError(retcode, cmd)
            error.output = output
            raise error
        return output
            
import textwrap
import logging
from glob import glob
# add the extensions library for importing plumbum
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "ext"))

from plumbum.commands import ProcessExecutionError
from plumbum.cmd import ls, bash
from plumbum.cli import Application, SwitchAttr, switch
from minify_json import json_minify

logger = logging.getLogger("POST_PROC")
logging.basicConfig()

class PostProcessor(Application):
    PROGNAME = "post_processor.py"
    VERSION = "0.1"

    log_path = SwitchAttr(["-l", "--log-path"], argtype = str, mandatory=True,
        help="path to the log directory")
    script_path = SwitchAttr(["-s", "--script-path"], argtype = str,  mandatory=True,
        help="path to the parsers/scripts directory")
    platform = SwitchAttr(["-p", "--platform"], argtype = str,  mandatory=True,
        help="DMS platform name")

    default_config_file = os.path.join(
            os.path.dirname(__file__ ), "parsers_config.json")

    config_file = SwitchAttr(["-c", "--config-file"], argtype = str,
        default=default_config_file,
        help="json file that holds the parser configuration")

    parsers_skip = []
    @switch("--skip", argtype = str)
    def skip(self, input):
        '''
            skipping parser from running, comma separated [i.e. --skip="A, B, C"]
        '''
        self.parsers_skip = [ i.strip() for i in input.split(',') ]

    parsers_add = []
    @switch("--add", argtype = str)
    def add(self, input):
        '''
            running none default parser ,comma separated [i.e. --add="A, B, C"]
        '''
        self.parsers_add = [ i.strip() for i in input.split(',') ]


    def template(self, file_list, cmd):
        '''
           handle the command template
           $1 - $9 - are the log files
           $0 - path to the script directory
        '''
        ret = cmd.replace('$0', self.script_path)
        if ret.count('$') > len(file_list):
            raise Exception("command doesn't have enough inputs")

        for idx, f in enumerate(file_list):
            ret = ret.replace("$%d" % (idx+1), f)
        return ret

    def parse_platforms_filter(self, filter):
        platforms = filter.split(',')
        include = []; exclude = []

        for p in platforms:
            p = p.strip()
            if p.startswith('!'):
                exclude.append(p[1:].strip())
            else:
                include.append(p.strip())

        return include, exclude

    def is_parser_selected(self, parser):

        if not parser['platforms'] == 'ALL':

            include, exclude = self.parse_platforms_filter(parser['platforms'])
            if self.platform not in include or self.platform in exclude:
                return False

        if  parser['name'] in self.parsers_add:
            return True

        if  parser['name'] not in self.parsers_skip and parser['is_default']:
            return True

        return False

    def warp_text(self, text, indent='\t'):
        output = []
        for l in text.splitlines():
            output.append("".join(["%s%s" % (indent,i) for i in textwrap.wrap(l, width=100)]))
        return "\n".join(output)

    def main(self):
        self.output=""

        try:
            input = json.loads(
                json_minify(open(self.config_file).read())
            )
        except IOError:
            ex = sys.exc_info()[1] # compatibility with python 2.5
            logger.fatal(str(ex))
            return 1

        for parser in input['parsers']:
            if not self.is_parser_selected(parser): continue

            logger.info("using %s" % parser['name'])
            # find files in filter
            filter = "%s/%s" % (self.log_path , parser['file_filter'])
            try:
                for log in glob(filter):
                    # execute the cmd, and pass it's output to announce file
                    try:
                        # TODO: really print it to announce file
                        # TODO: make an option for html/xml/json output
                        i = ""

                        # handle a command list
                        if isinstance(parser['cmd'], list):
                            for cmd in parser['cmd']:
                                i += check_output(self.template([log], cmd), shell=True)
                        else:
                            i = check_output(self.template([log], parser['cmd']), shell=True)

                        # if there's output, append it with the parser name and logfile
                        if not i.strip() == "":
                            self.output+= "\n\n-%s- found issue in: %s:\n" % ( parser['name'], os.path.basename(log))
                            # indent in, and make it console friendly
                            self.output+= self.warp_text(i)

                    except subprocess.CalledProcessError:
                        logger.info("command fail, continue")

            except ProcessExecutionError:
                logger.error("no files found")
        print self.output

if __name__ == "__main__":
    PostProcessor.run()
