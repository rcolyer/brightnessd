/////////////////////////////////////////////////////////////////////
//
// RCnix Library
//
// (c) 2012, Ryan A. Colyer
//
/////////////////////////////////////////////////////////////////////

#ifndef RCNIX_USERTABLE_H
#define RCNIX_USERTABLE_H

#include "../RC/RC.h"
#include <sys/types.h>
#include <pwd.h>
#include <unistd.h>

namespace RCnix {

struct UserEntry {
  RC::RStr name;
  RC::RStr passwd;
  u32 uid;
  u32 gid;
  RC::RStr info;
  RC::RStr homedir;
  RC::RStr shell;
};

class UserTable {
  public:

  UserTable(const RC::RStr filename="/etc/passwd") {
    RC::FileRead fr(filename);
    RC::Data1D<RC::RStr> lines;
    fr.ReadAllLines(lines);

    for (size_t i=0; i<lines.size(); i++) {
      RC::Data1D<RC::RStr> sections = lines[i].Split(':');
      if (sections.size() < 7) {
        continue;
      }
      UserEntry entry;
      entry.name = sections[0];
      entry.passwd = sections[1];
      entry.uid = sections[2].Get_u32();
      entry.gid = sections[3].Get_u32();
      entry.info = sections[4];
      entry.homedir = sections[5];
      entry.shell = sections[6];
      entries.Append(entry);
    }
  }


  const RC::Data1D<UserEntry>& GetAllUsers() const { return entries; }

  bool GetUser(u32 uid, UserEntry &entry) const {
    for (size_t i=0; i<entries.size(); i++) {
      if (entries[i].uid == uid) {
        entry = entries[i];
        return true;
      }
    }
    return false;
  }

  bool GetUser(RC::RStr name, UserEntry &entry) const {
    for (size_t i=0; i<entries.size(); i++) {
      if (entries[i].name == name) {
        entry = entries[i];
        return true;
      }
    }
    return false;
  }

  bool GetName(u32 uid, RC::RStr &name) const {
    for (size_t i=0; i<entries.size(); i++) {
      if (entries[i].uid == uid) {
        name = entries[i].name;
        return true;
      }
    }
    return false;
  }

  bool GetUID(RC::RStr name, u32 &uid) const {
    for (size_t i=0; i<entries.size(); i++) {
      if (entries[i].name == name) {
        uid = entries[i].uid;
        return true;
      }
    }
    return false;
  }


  protected:

  RC::Data1D<UserEntry> entries;
};


struct GroupEntry {
  RC::RStr name;
  RC::RStr passwd;
  u32 gid;
  RC::Data1D<RC::RStr> userlist;
};

class GroupTable {
  public:

  GroupTable(const RC::RStr filename="/etc/group") {
    RC::FileRead fr(filename);
    RC::Data1D<RC::RStr> lines;
    fr.ReadAllLines(lines);

    for (size_t i=0; i<lines.size(); i++) {
      RC::Data1D<RC::RStr> sections = lines[i].Split(':');
      if (sections.size() < 4) {
        continue;
      }
      GroupEntry entry;
      entry.name = sections[0];
      entry.passwd = sections[1];
      entry.gid = sections[2].Get_u32();
      entry.userlist = sections[3].Split(',');
      entries.Append(entry);
    }
  }


  const RC::Data1D<GroupEntry>& GetAllGroups() const { return entries; }

  bool GetGroup(u32 gid, GroupEntry &entry) const {
    for (size_t i=0; i<entries.size(); i++) {
      if (entries[i].gid == gid) {
        entry = entries[i];
        return true;
      }
    }
    return false;
  }

  bool GetGroup(RC::RStr name, GroupEntry &entry) const {
    for (size_t i=0; i<entries.size(); i++) {
      if (entries[i].name == name) {
        entry = entries[i];
        return true;
      }
    }
    return false;
  }

  bool GetName(u32 gid, RC::RStr &name) const {
    for (size_t i=0; i<entries.size(); i++) {
      if (entries[i].gid == gid) {
        name = entries[i].name;
        return true;
      }
    }
    return false;
  }

  bool GetGID(RC::RStr name, u32 &gid) const {
    for (size_t i=0; i<entries.size(); i++) {
      if (entries[i].name == name) {
        gid = entries[i].gid;
        return true;
      }
    }
    return false;
  }


  protected:

  RC::Data1D<GroupEntry> entries;
};

}

#endif

