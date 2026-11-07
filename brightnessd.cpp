#include "brightness.h"
#include "Logger.h"
#include "RC/RC.h"
#include "RCnix/RCnix.h"

RC_USE
RCNIX_USE


void WaitUntilOpenable(RStr filename) {
  FileRW frwtest;

  while (! frwtest.Open(filename)) {
    Time::Sleep(5);
  }

  frwtest.Close();
}


i32 IdealBrightness(const BrightnessConf& conf) {
  TimeOfDay cur;
  i32 target_val = conf.brightness_max;

  if (cur.Between(conf.start_dim, conf.finish_dim)) {
    f32 frac = (conf.finish_dim - cur).AsSeconds() /
               (f32)((conf.finish_dim - conf.start_dim).AsSeconds());
    target_val = frac*(conf.brightness_max - conf.brightness_min) +
                 conf.brightness_min + 1;
  }
  else if (cur.Between(conf.finish_dim, conf.start_bright)) {
    target_val = conf.brightness_min;
  }
  else if (cur.Between(conf.start_bright, conf.finish_bright)) {
    f32 frac = (conf.finish_bright - cur).AsSeconds() /
               (f32)((conf.finish_bright - conf.start_bright).AsSeconds());
    target_val = conf.brightness_max - 1 -
                 (i32)(frac*(conf.brightness_max - conf.brightness_min));
  }

  return target_val;
}


// Aggressively force target brightness until it sticks, to override other
// automatic brightness adjusters like unlockers or power saving modes.
void AggressiveForce(Brightness& bright, const BrightnessConf& conf) {
  while (bright.Get() != bright.target.Get()) {
    Time::Sleep(0.2);
    Logger::Log("Aggressive", "ideal", IdealBrightness(conf), "get",
        bright.Get(), "target", bright.target.Get());
    bright.Set(IdealBrightness(conf));
  };
}


// Go to the correct value for this time if externally altered.
// This usually happens while unlocking.
void MonitorAdjust(Brightness& bright, const BrightnessConf& conf,
    f64 remaining) {
   bright.Load();
   if (bright.Get() != bright.target.Get()) {
     Logger::Log("Monitor set", "ideal", IdealBrightness(conf), "get",
         bright.Get(), "target", bright.target.Get(), "remaining",
         remaining);
     bright.Set(IdealBrightness(conf));
   }
   AggressiveForce(bright, conf);
}


void MonitorSleep(f64 time, Brightness& bright, const BrightnessConf& conf) {
  FileWatch watch(conf.brightness_file);
  Time start;
  f64 remaining = time;
  while (remaining > 0) {
    MonitorAdjust(bright, conf, remaining);
    Data1D<FileWatch::Event> events = watch.Watch(remaining);
    if (events.size() > 0) {
      MonitorAdjust(bright, conf, remaining);
    }
    remaining = time - start.SinceStart();
  }
}

u32 GetMinSleepTime(const BrightnessConf& conf) {
  return 90.0/(conf.brightness_max-conf.brightness_min)*60+0.5;
}

f64 GetResynchTime(TimeOfDay cur, const BrightnessConf& conf) {
  TimeOfDay target(conf.start_dim);
  if (cur.Between(conf.start_dim, conf.start_bright)) {
    target = conf.start_bright;
  }

  u32 diff = (target-cur).AsSeconds();
  u32 divisor = diff / GetMinSleepTime(conf);  // truncate
  if (divisor < 1) { divisor = 1; }
  return diff / (f64)divisor;
}


f64 GetSleepTime(i32 to_go, const BrightnessConf& conf,
                 TimeOfDay cur, TimeOfDay start, TimeOfDay finish) {
  if (to_go < 1) {
    return GetResynchTime(cur, conf);
  }
  u32 sleeptime = GetMinSleepTime(conf);
  if (cur.Between(start, finish)) {
    u32 seconds_to_go = (finish - cur).AsSeconds();
    u32 to_finish_on_time = seconds_to_go / to_go;
    if (to_finish_on_time > sleeptime) {
      sleeptime = to_finish_on_time;
    }
  }

  return sleeptime;
}


enum NeedToRes { STAY, INCREASE, DECREASE };
NeedToRes NeedTo(TimeOfDay cur, const BrightnessConf& conf) {
  if (cur.Between(conf.start_bright, conf.stop_trying_to_brighten)) {
    return INCREASE;
  }
  else if (cur.Between(conf.start_dim, conf.start_bright)) {
    return DECREASE;
  }
  else {
    return STAY;
  }
}


RC_MAIN {
  Tools::Daemonize();

  RC::RStr conf_file = "/etc/brightness.conf";
  if (args.size() > 1) {
    conf_file = args[1];
  }

  BrightnessConf conf(conf_file);

  Logger::Inst().Set(conf.log_file);
  Logger::Log("Launched");
  const RStr nodim_file = conf.nodim_file;

  Brightness bright(conf.brightness_file, conf.target_file);

  WaitUntilOpenable(conf.brightness_file);

  Logger::Log("Initial value", "ideal", IdealBrightness(conf), "get",
            bright.Get(), "target", bright.target.Get());
  bright.Set(IdealBrightness(conf));
  Logger::Log("After initial set", "ideal", IdealBrightness(conf), "get",
            bright.Get(), "target", bright.target.Get());
  AggressiveForce(bright, conf);


  TimeOfDay cur;

  while (1) {
    f64 sleep_time;
    i32 brightdiff;
    switch(NeedTo(cur, conf)) {
      case INCREASE:
        brightdiff = conf.brightness_max - bright.target.Get();
        sleep_time = GetSleepTime(brightdiff, conf, cur,
                                  conf.start_bright, conf.finish_bright);
        break;
      case DECREASE:
        brightdiff = bright.target.Get() - conf.brightness_min;
        sleep_time = GetSleepTime(brightdiff, conf, cur,
                                  conf.start_dim, conf.finish_dim);
        break;
      case STAY:
        sleep_time = GetResynchTime(cur, conf);
        break;
    }

    Logger::Log("Main while", "ideal", IdealBrightness(conf), "get",
        bright.Get(), "target", bright.target.Get(), "sleep_time",
        sleep_time);

    if (File::Exists(nodim_file)) {
      Time::Sleep(sleep_time);
      cur = TimeOfDay();
      continue;
    }
    else {
      MonitorSleep(sleep_time, bright, conf);
    }


    cur = TimeOfDay();

    switch(NeedTo(cur, conf)) {
      case INCREASE:  bright.IncrementTo(conf.brightness_max);  break;
      case DECREASE:  bright.DecrementTo(conf.brightness_min);  break;
      case STAY:  break;
    }
  }

  return 0;
}

