/////////////////////////////////////////////////////////////////////
//
// RCnix Library
//
// (c) 2012, Ryan A. Colyer
//
/////////////////////////////////////////////////////////////////////

#ifndef RCNIX_TOOLS_H
#define RCNIX_TOOLS_H

#include "../RC/RStr.h"

#include <iostream>
#include <glob.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

namespace RCnix {

class Tools {
  public:

  static void ExitIf(bool condition,
                     const RC::RStr &reason = "", int exit_code = -1) {
    if (condition) {
      if (reason.size() > 0) {
        std::cerr << reason << std::endl;
      }
      exit(exit_code);
    }
  }

  static RC::RStr Error(const RC::RStr &trying_to = "") {
    const size_t errstr_sz = 2048;
    char errstr[errstr_sz] = "";
    // return value ignored.
    RC::UnusedVar(
      strerror_r(errno, errstr, errstr_sz)
    );

    if (trying_to.size() > 0) {
      return (trying_to + ": " + errstr);
    }
    else {
      return RC::RStr(errstr);
    }
  }


  // Fork off as a daemon process, clear the session, and chdir to /.
  // True on success.  error_msg set on failure.
  static bool TryDaemonize(RC::RStr &error_msg) {
    error_msg = "";
    pid_t pid = fork();
    if (pid == -1) {
      error_msg = Error("fork");
      return false;
    }
    if (pid) {
      // Parent
      exit(0);
    }

    if (setsid() == -1) {
      error_msg = Error("setsid");
      return false;
    }

    if (chdir("/") == -1) {
      error_msg = Error("chdir");
      return false;
    }

    int nullfd = open("/dev/null", O_RDWR);
    if (nullfd < 0) {
      error_msg = Error("/dev/null");
      return false;
    }

    if (dup2(nullfd, STDIN_FILENO) < 0 ||
        dup2(nullfd, STDOUT_FILENO) < 0 ||
        dup2(nullfd, STDERR_FILENO) < 0) {
      error_msg = Error("dup2_null");
      close(nullfd);
      return false;
    }

    if (nullfd > STDERR_FILENO) {
      close(nullfd);
    }

    return true;
  }

  // Exits on failure.
  static void Daemonize() {
    RC::RStr error_msg;
    ExitIf( ! Tools::TryDaemonize(error_msg), error_msg );
  }


  /// Returns all glob (wildcard) matches.  Silent on permission errors.
  static RC::Data1D<RC::RStr> Glob(RC::RStr path) {
    glob_t globmatch;
    int res = glob(path.c_str(), 0, NULL, &globmatch);

    RC::Data1D<RC::RStr> matches(globmatch.gl_pathc);
    if (res == 0) {
      for (size_t i=0; i<matches.size(); i++) {
        matches[i] = globmatch.gl_pathv[i];
      }
    }

    return matches;
  }
};


/// Creates a temporary directory with RAII deletion of its contents.
class TempDir {
  RC::RStr name;

  public:
  /// Create a temp directory with the specified prefix.
  /** Throws ErrorMsgFile on error. */
  TempDir(RC::RStr prefix="/tmp/temp_") {
    RC::Data1D<char> pattern(prefix.size()+6+1);
    size_t i = 0;
    for (i=0; i<prefix.size(); i++) {
      pattern[i] = prefix[i];
    }
    for (; i<pattern.size()-1; i++) {
      pattern[i] = 'X';
    }
    pattern[pattern.size()-1] = '\0';

    char* dirname = mkdtemp(pattern.Raw());
    if (dirname == NULL) {
      Throw_RC_Type(File, "Could not create temp directory");
    }

    name = dirname;
  }

  ~TempDir() {
    DeleteDir(name);
  }

  operator RC::RStr() const {
    return name;
  }

  const RC::RStr& Get() const {
    return name;
  }

  private:
  void DeleteDir(RC::RStr dir) {
    try {
      RC::Data1D<RC::RStr> list = RC::File::DirList(dir, true);
      for (size_t i=0; i<list.size(); i++) {
        if ( ! RC::File::Delete(list[i]) ) {
          DeleteDir(list[i]);
        }
      }
    }
    catch (RC::ErrorMsgFile&) { }
    RC::UnusedVar(rmdir(dir.c_str()));
  }
};

}

#endif // RCNIX_TOOLS_H

