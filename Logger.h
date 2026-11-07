#ifndef LOGGER_H
#define LOGGER_H

#include "RC/RC.h"

class Logger {
  public:
  static Logger& Inst() {
    static Logger inst;
    return inst;
  }

  template<class... Args>
  static void Log(Args&&... args) {
    Inst()(std::forward<Args>(args)...);
  }

  Logger() { }
  Logger(RC::RStr filename) : log_file(filename) { }
  Logger(RC::FileWrite fw) : log_file(fw) { }

  void Set(RC::RStr filename) {
    log_file = RC::FileWrite(filename);
  }

  void Set(RC::FileWrite fw) {
    log_file = fw;
  }

  template<class... Args>
  void operator()(Args&&... args) {
    RC::RStr msg = RC::Time::GetStr("%Y-%m-%d %H-%M-%S") + ": ";
    msg += ParseArgs(std::forward<Args>(args)...) + "\n";
    log_file.Put(msg);
    log_file.Flush();
  }

  protected:
  template<class T>
  RC::RStr ParseElem(T&& t) {
    RC::RStr str;
    std::stringstream ss;
    ss << t;
    str = ss.str();
    return str;
  }

  template<class T>
  RC::RStr ParseArgs(T&& t) {
    return ParseElem(std::forward<T>(t));
  }

  template<class T1, class T2, class... Args>
  RC::RStr ParseArgs(T1&& t1, T2&& t2, Args&&... args) {
    return ParseElem(t1) + ", " +
      ParseArgs(std::forward<T2>(t2), std::forward<Args>(args)...);
  }

  RC::FileWrite log_file;
};

#endif // LOGGER_H

