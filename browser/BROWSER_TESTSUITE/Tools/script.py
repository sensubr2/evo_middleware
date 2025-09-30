#!/usr/bin/env /usr/bin/python

import re
import os
import sys
import shutil
from subprocess import Popen, PIPE

def StartCloningProcess(fs_dir, base_dir):
  git_path = base_dir + '/Tools/git'
  RemoveOldRpo(base_dir + '/evo-brw-test-suite')
  CloneNewRepo(git_path, base_dir)
  tag_name = GetLatestTagName(git_path, base_dir + '/evo-brw-test-suite')
  UpdateRepo(git_path, tag_name)
  WriteTagName(base_dir, tag_name)

def WriteTagName(base_dir, tag_name):
  os.chdir(base_dir)
  file = open("tag_name.txt", "w")
  file.write(tag_name)
  file.close()

def UpdateRepo(git_path, tag_name):
  proc = Popen([git_path + " reset", tag_name, "--hard"], shell=True)
  (out, err) = proc.communicate()

def RemoveOldRpo(dir_name):
  if os.path.exists(dir_name):
    shutil.rmtree(dir_name)
    
def CloneNewRepo(git_path, dir_name):
  print dir_name
  if os.path.dirname(dir_name):
    os.chdir(dir_name)
    p = Popen([git_path + " clone --depth 1 git://nuxepg2.fr.nds.com/CMC_OSS/evo-brw-test-suite.git"], shell=True)
    p.communicate()
    if p.returncode:
      print "Unable to clone directory!!!"
      sys.exit(1)

def GetLatestTagName(git_path, dir_name):
  os.chdir(dir_name)
  proc = Popen([git_path + " for-each-ref --sort=-taggerdate --format '%(refname)' refs/tags"], stdout=PIPE, shell=True)
  (out, err) = proc.communicate()
  out = re.sub('refs/tags/', '', out)
  outList = out.split('\n')
  if not outList:
      print "Invalid Tag name"
      sys.exit(1)  
  return outList[0]

if __name__ == "__main__":
  script_path = os.path.abspath(os.path.dirname(sys.argv[0]))
  print "script_path - " + script_path
  vob_dir = script_path + "/../../../"
  base_dir = script_path + "/../"
  test_name = sys.argv[2]
  fs_dir = sys.argv[1]
  StartCloningProcess(fs_dir, base_dir)
  print "Cloning done."


