#!/usr/bin/env bash

echo "Provisioning GUI Client"

# ubuntu setup for client GUI demo
apt-get update -y
apt-get install -y python python-sip-dev pyqt4-dev-tools python-qt4-dev python-setuptools qt4-dev-tools git libcurl4-gnutls-dev zlib1g-dev openjdk-7-jre autoconf libtool

easy_install ctypesgen
if [ ! -d /home/vagrant/qcustomplot-python ]; then
  git clone https://github.com/mds5000/qcustomplot-python.git /home/vagrant/qcustomplot-python
  pushd /home/vagrant/qcustomplot-python
    pushd sharedlib/sharedlib-compilation
      qmake
      make
      cp libqcustomplot.so.1.0.0 /usr/local/lib
      ln -s libqcustomplot.so.1.0.0 /usr/local/lib/libqcustomplot.so.1.0
      ln -s libqcustomplot.so.1.0.0 /usr/local/lib/libqcustomplot.so.1
      ln -s libqcustomplot.so.1.0.0 /usr/local/lib/libqcustomplot.so
#      cp libqcustomplot* /usr/local/lib
    popd
    python configure.py
    make
    make install
  popd
  # fix permissions
  chown -R vagrant:vagrant /home/vagrant/qcustomplot-python
fi

BAD_CTYPES_FILE=/usr/local/lib/python2.7/dist-packages/ctypesgen-0.r125-py2.7.egg/ctypesgencore/parser/preprocessor.py
CTYPES_MD5=$( md5sum "$BAD_CTYPES_FILE" | awk '{split($0,a," "); print a[1] }' )
if [ "$CTYPES_MD5" == "e9b3608a41faba2948797aa8b42a6c8c" ]; then
  echo "Detected known bad CTypes file, correcting"
  sed -i 's/cmd += " -U __GNUC__ -dD"/cmd += " -dD"/g' "$BAD_CTYPES_FILE"
else
  if [ "$CTYPES_MD5" != "7a8f220039c337d285626b7ad1898d41" ]; then
    echo "Detected unknown CTypes file, may be broken"
  else
    echo "Detected known good CTypes file"
  fi
fi

# clone git checkout into VM
if [ ! -d /home/vagrant/code/ABR ]; then
  mkdir /home/vagrant/code
  git clone /Host/ABR /home/vagrant/code/ABR
  pushd /home/vagrant/code/ABR
    Resolve_Deps/scripts/resolve_deps.sh
  popd
  
  # copy helper scripts into VM
  cp /vagrant/debugGstreamer.sh /home/vagrant/code/ABR/
  cp /vagrant/debugCore.sh /home/vagrant/code/ABR/
  cp /vagrant/runGstreamer.sh /home/vagrant/code/ABR/
  cp /vagrant/runPlayer.sh /home/vagrant/code/ABR/
  
  # fix permissions
  chown -R vagrant:vagrant /home/vagrant/code
  chown -R vagrant:vagrant /home/vagrant/.ivy2
fi

if [ ! -e /home/vagrant/.git-prompt.sh ]; then
  curl --output /home/vagrant/.git-prompt.sh https://raw.githubusercontent.com/git/git/master/contrib/completion/git-prompt.sh
  chown vagrant:vagrant /home/vagrant/.git-prompt.sh
  chmod u+x /home/vagrant/.git-prompt.sh
  echo 'source ~/.git-prompt.sh' >> /home/vagrant/.bashrc
  echo 'export GIT_PS1_SHOWCOLORHINTS=1' >> /home/vagrant/.bashrc
  echo 'export GIT_PS1_SHOWDIRTYSTATE=1' >> /home/vagrant/.bashrc
  echo 'export PROMPT_COMMAND='\''__git_ps1 "[\u@\h \W]" "\\\$ "'\' >> /home/vagrant/.bashrc
fi

echo "Provisioning GUI Client Complete"
