/////////////////////////////////////////////////////////////////////
//
// RCnix Library
//
// (c) 2012, Ryan A. Colyer
//
/////////////////////////////////////////////////////////////////////

#ifndef RCNIX_PIPE_H
#define RCNIX_PIPE_H

#include "../RC/File.h"
#include "../RC/RStr.h"
#include "Tools.h"

#include <stdio.h>

namespace RCnix {

class PipeTo : public RC::FileWrite {
  public:

  PipeTo(const RC::RStr& command)
    : FileWrite(popen(command.c_str(), "w"), false) {
  }

  ~PipeTo() {
    Close();
  }

  void Close() {
    FILE* loc_fp = Raw();
    RC::FileWrite::Close();
    if (loc_fp != NULL) {
      pclose(loc_fp);
    }
  }
};

class PipeFrom : public RC::FileRead {
  public:

  PipeFrom(const RC::RStr& command)
    : FileRead(popen(command.c_str(), "r"), false) {
  }

  ~PipeFrom() {
    Close();
  }

  void Close() {
    FILE* loc_fp = Raw();
    RC::FileRead::Close();
    if (loc_fp != NULL) {
      pclose(loc_fp);
    }
  }
};

class PipeToFrom {
  public:

  PipeToFrom(const RC::RStr& command, bool grab_stderr = false) {
    int pipeto[2];
    int pipefrom[2];
    if (pipe(pipeto) == -1 || pipe(pipefrom) == -1) {
      Throw_RC_Error(Tools::Error("pipe").c_str());
    }

    pid_t cpid = fork();
    if (cpid == -1) {
      Throw_RC_Error(Tools::Error("fork").c_str());
    }

    if (cpid == 0) {
      // Child
      dup2(pipeto[0], STDIN_FILENO);
      close(pipeto[1]);
      dup2(pipefrom[1], STDOUT_FILENO);
      close(pipefrom[0]);
      if (grab_stderr) {
        dup2(pipefrom[1], STDERR_FILENO);
      }
      RC::UnusedVar(system(command.c_str()));
      _exit(0);
    }
    else {
      infd = pipefrom[0];
      close(pipefrom[1]);
      outfd = pipeto[1];
      close(pipeto[0]);
      FILE* infp = fdopen(infd, "r");
      FILE* outfp = fdopen(outfd, "w");
      fr.Open(infp, false);
      fw.Open(outfp, false);
    }
  }

  ~PipeToFrom() {
    Close();
  }

  void CloseWrite() {
    fw.Close();
    if (outfd >= 0) {
      close(outfd);
      outfd = -1;
    }
  }

  void CloseRead() {
    fr.Close();
    if (infd >= 0) {
      close(infd);
      infd = -1;
    }
  }

  void Close() {
    CloseRead();
    CloseWrite();
  }

  template<class T>
  void Put(const T& data) { fw.Put(data); }
  template<class T>
  void Put(const T& data, bool b) { fw.Put(data, b); }

  template<class T>
  bool Get(T& data) { return fr.Get(data); }
  template<class T>
  bool Get(T& data, bool b) { return fr.Get(data, b); }

  protected:
  int infd, outfd;
  RC::FileRead fr;
  RC::FileWrite fw;
};

}

#endif // RCNIX_PIPE_H

