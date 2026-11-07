/////////////////////////////////////////////////////////////////////
//
// RCnix Library
//
// (c) 2012, Ryan A. Colyer
//
/////////////////////////////////////////////////////////////////////

#ifndef RCNIX_PROCESSTABLE_H
#define RCNIX_PROCESSTABLE_H

#include "../RC/RC.h"
#include <sys/types.h>
#include <dirent.h>
#include <map>

namespace RCnix {

class ProcessTable {
  typedef std::map< RC::RStr, RC::Data1D<RC::RStr> > StatusType;

  public:

  static RC::Data1D<u32> GetPIDs() {
    RC::Data1D<u32> processes;

    DIR *dir;

    dir = opendir("/proc");
    if (dir == NULL) {
      Throw_RC_Error("Cannot open proc");
    }

    struct dirent *result;

    while (1) {
      errno = 0;
      result = readdir(dir);

      if (result == NULL) {
        if (errno != 0) {
          Throw_RC_Error("Error reading proc");
        }
        break;
      }

      RC::RStr entry_str(result->d_name);
      if (IsNum(entry_str)) {
        processes += entry_str.Get_u32();
      }
    }

    closedir(dir);

    return processes;
  }


  // Returned value has status.empty() == true if the pid is not found.
  static StatusType GetStatus(u32 pid) {
    StatusType status;

    RC::FileRead fr;
    if (fr.Open("/proc/" + RC::RStr(pid) + "/status")) {

      RC::Data1D<RC::RStr> lines;
      fr.ReadAllLines(lines);
      for (size_t i=0; i<lines.size(); i++) {
        RC::Data1D<RC::RStr> words = lines[i].SplitWords();
        if (words.size() > 1) {
          RC::RStr first_word = words[0];
          words.SetOffset(1);

          status[first_word] = words;
        }
      }
    }

    return status;
  }


  static RC::Data1D<RC::RStr> GetCmdline(u32 pid) {
    RC::Data1D<RC::RStr> cmdline;

    RC::FileRead fr;
    if (fr.Open("/proc/" + RC::RStr(pid) + "/cmdline")) {
      RC::Data1D<char> data;
      fr.ReadAll(data);
      RC::RStr word;
      for (size_t i=0; i<data.size(); i++) {
        if (data[i] != 0) {
          word += data[i];
        }
        else {
          cmdline += word;
          word.clear();
        }
      }
    }

    return cmdline;
  }


  // Returns (u32)(-1) if invalid process.
  static u32 GetProcUID(u32 pid) {
    StatusType status = GetStatus(pid);
    if (status.count("Uid:")) {
      return status["Uid:"][0].Get_u32();
    }
    else {
      return -1;
    }
  }


  static RC::Data1D<u32> GetPidsForUID(u32 uid) {
    RC::Data1D<u32> out_pids;

    RC::Data1D<u32> processes = GetPIDs();

    for (size_t p=0; p<processes.size(); p++) {
      if (GetProcUID(processes[p]) == uid) {
        out_pids += processes[p];
      }
    }

    return out_pids;
  }


  protected:

  static bool IsNum(const RC::RStr &str) {
    for (size_t i=0; i<str.size(); i++) {
      if (str[i] < '0' || str[i] > '9') {
        return false;
      }
    }
    return true;
  }
};

}

#endif
