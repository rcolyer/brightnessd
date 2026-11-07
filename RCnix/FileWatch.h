/////////////////////////////////////////////////////////////////////
//
// RCnix Library, (c) 2014, Ryan A. Colyer
//
/////////////////////////////////////////////////////////////////////

#ifndef RCNIX_FILEWATCH_H
#define RCNIX_FILEWATCH_H

#include "../RC/Errors.h"
#include "../RC/Data1D.h"
#include "../RC/RStr.h"
#include <sys/inotify.h>

namespace RCnix {

class FileWatch {
  protected:
  int inotify_fd;
  RC::RStr watched_pathname;

  public:

  class Event {
    public:
    u32 mask;
    RC::RStr pathname;
  };


  FileWatch(const RC::RStr& pathname) {
    watched_pathname = pathname;

    inotify_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (inotify_fd == -1) {
      Throw_RC_Type(File, "inotify init error");
    }
    // All the final-change events.
    int watch_fd = inotify_add_watch(inotify_fd, pathname.c_str(), 
        IN_CLOSE_WRITE | IN_DELETE | IN_DELETE_SELF | IN_MOVE_SELF |
        IN_MOVED_FROM | IN_MOVED_TO
      );
    if (watch_fd == -1) {
      Throw_RC_Type(File, "inotify watch error");
    }
  }

  ~FileWatch() {
    close(inotify_fd);
  }

  FileWatch(const FileWatch& other);  // disallowed
  FileWatch& operator=(const FileWatch& other);  // disallowed


  RC::Data1D<Event> Watch(f64 timeout = -1) {
    RC::Data1D<Event> event_list;

    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(inotify_fd, &fds);

    struct timeval tv;
    struct timeval *tvptr = NULL;
    if (timeout >= 0) {
      tvptr = &tv;
      tv.tv_sec = (time_t)(u64)timeout;
      tv.tv_usec = (time_t)(u64)(timeout - (u64)timeout)*1e6;
    }

    int selret = select(inotify_fd+1, &fds, NULL, NULL, tvptr);

    if (selret == -1) {
      if (errno == EINTR) {
        return event_list;
      }
      Throw_RC_Type(File, "inotify select error");
    }

    RC::Data1D<u8> i_event_buf(sizeof(struct inotify_event) + NAME_MAX + 1);

    ssize_t amnt_read;
    while ((amnt_read = read(inotify_fd, i_event_buf.Raw(),
                             i_event_buf.size())) > 0) {
      struct inotify_event i_event;
      i_event_buf.Get(i_event, 0);

      Event event;
      event.mask = i_event.mask;
      if (i_event.len > 0) {
        event.pathname = i_event.name;
      }
      if (event.pathname == "") {
        event.pathname = watched_pathname;
      }
      else {
        event.pathname = watched_pathname + RC::File::divider + event.pathname;
      }
      event_list += event;

      size_t real_ievent_size = sizeof(struct inotify_event) + i_event.len;
      if ((size_t)amnt_read < real_ievent_size) {
        Throw_RC_Type(File, "inotify implementation error");
      }
      i_event_buf.CopyData(0, real_ievent_size, amnt_read - real_ievent_size);
    }
    if (amnt_read == -1 && errno != EAGAIN) {
      Throw_RC_Type(File, "inotify read error");
    }

    return event_list;
  }
};

}

#endif // RCNIX_FILEWATCH_H

