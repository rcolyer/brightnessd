#ifndef BRIGHTNESS_H
#define BRIGHTNESS_H

#include "RC/RC.h"
#include "RCnix/RCnix.h"
#include <unordered_map>

class ConfigFile {
  RC::RStr filename;
  std::unordered_map<RC::RStr, RC::RStr> conf;

  public:
  ConfigFile(const RC::RStr& filename)
    : filename(filename) {
    RC::FileRead fr(filename);
    RC::Data1D<RC::RStr> lines;
    fr.ReadAllLines(lines);
    for (auto& line: lines) {
      line.Trim();
      if (line.size() < 1 || line[0] == '#') {
        continue;
      }
      auto parts = line.SplitFirst(RC::RStr::Whitespace());
      if (parts.size() != 2) {
        continue;
      }
      auto& key = parts[0];
      auto& val = parts[1];
      val.Trim();
      if (val.size() >= 2 && val[0] == '"' && val[val.size()-1] == '"') {
        val = val.substr(1, val.size()-2);
      }
      conf[key] = val;
    }
  }

  RC::RStr GetStr(RC::RStr key) const {
    try {
      return conf.at(key);
    }
    catch (std::out_of_range) {
      Throw_RC_Type(File, (filename + " does not contain '"+key+"'.").c_str());
    }
  }

  int64_t GetInt(RC::RStr key) const {
    try {
      RC::RStr str = conf.at(key);
      if (str.Is_i64()) {
        return str.Get_i64();
      }
      else {
        Throw_RC_Type(File, (filename + " entry " + key +
            " is not a valid integer.").c_str());
      }
    }
    catch (std::out_of_range) {
      Throw_RC_Type(File, (filename + " does not contain '"+key+"'.").c_str());
    }
  }

  f64 GetFloat(RC::RStr key) const {
    try {
      RC::RStr str = conf.at(key);
      if (str.Is_f64()) {
        return str.Get_f64();
      }
      else {
        Throw_RC_Type(File, (filename + " entry " + key +
            " is not a valid 64-bit float.").c_str());
      }
    }
    catch (std::out_of_range) {
      Throw_RC_Type(File, (filename + " does not contain '"+key+"'.").c_str());
    }
  }

  RC::TimeOfDay GetTime(RC::RStr key) const {
    try {
      RC::RStr str = conf.at(key);
      auto hr_min = str.Split(':');
      if (hr_min.size() != 2 || !hr_min[0].Is_u32() || !hr_min[1].Is_u32()) {
        Throw_RC_Type(File, (filename + " entry " + key +
            " is not a valid hh:mm time of day.").c_str());
      }

      return RC::TimeOfDay{hr_min[0].Get_u32(), hr_min[1].Get_u32()};
    }
    catch (std::out_of_range) {
      Throw_RC_Type(File, (filename + " does not contain '"+key+"'.").c_str());
    }
  }

  RC::RStr GetBrFile() const {
    auto matches = RCnix::Tools::Glob(GetStr("brightness_file"));
    if (matches.size() > 0) {
      return matches[0];
    }
    Throw_RC_Type(File, (filename + " missing brightness_file entry.").c_str());
  }
};


class BrightnessConf {
  public:
  BrightnessConf(RC::RStr conf_file) : file(conf_file) {}
  const ConfigFile file;
  const RC::RStr brightness_file    = file.GetStr("brightness_file");
  const RC::RStr target_file        = file.GetStr("target_file");
  const RC::RStr log_file           = file.GetStr("log_file");
  const RC::RStr nodim_file         = file.GetStr("nodim_file");
  const i32 brightness_min          = file.GetInt("brightness_min");
  const i32 brightness_max          = file.GetInt("brightness_max");
  const RC::TimeOfDay start_dim     = file.GetTime("start_dim");
  const RC::TimeOfDay finish_dim    = file.GetTime("finish_dim");
  const RC::TimeOfDay start_bright  = file.GetTime("start_bright");
  const RC::TimeOfDay finish_bright = file.GetTime("finish_bright");
  const RC::TimeOfDay stop_trying_to_brighten
                                    = file.GetTime("stop_trying_to_brighten");
  const u32 min_sleep_time = 90.0/(brightness_max-brightness_min)*60+0.5;
};


class TargetState {
  public:
  TargetState(RC::RStr target_brightness_file) 
    : target_brightness_file(target_brightness_file) {
  }

  void Set(i32 new_target) {
    target = new_target;
    time_set = RC::TimeOfDay();
    RC::FileWrite fw(target_brightness_file);
    RC::RStr save_str = RC::RStr(target) + " "
                  + RC::RStr(time_set.Hr()).PadLeft(2,'0') + ":"
                  + RC::RStr(time_set.Min()).PadLeft(2,'0') + ":"
                  + RC::RStr(time_set.Sec()).PadLeft(2,'0') + "\n";
    fw.Put(save_str);
  }

  i32 Get() const {
    return target;
  }

  RC::TimeOfDay GetTime() const {
    return time_set;
  }

  void Load() {
    RC::FileRead fr(target_brightness_file);
    RC::RStr saved_data;
    fr.Get(saved_data);
    RC::Data1D<RC::RStr> words = saved_data.SplitWords();
    words[0].Get(target);
    RC::Data1D<RC::RStr> saved_time;
    bool invalid = false;
    if (words.size()>1) {
      saved_time = words[1].Split(':');
      if (saved_time.size() == 3) {
        time_set = RC::TimeOfDay(saved_time[0].Get_u32(),
                             saved_time[1].Get_u32(),
                             saved_time[2].Get_u32());
      }
      else {
        invalid = true;
      }
    }
    else {
      invalid = true;
    }
    if (invalid) {
      Throw_RC_Error((target_brightness_file + " invalid.").c_str());
    }
  }


  protected:
  RC::RStr target_brightness_file;
  RC::TimeOfDay time_set;
  i32 target{10};
};


class Brightness {
  public:
  Brightness(RC::RStr brightness_filename, RC::RStr target_brightness_filename)
    : brightness_filename(brightness_filename),
      target(target_brightness_filename) {
  }

  i32 Get() const {
    RC::FileRead frw(brightness_filename);
    RC::RStr line;
    frw.SetPosition(0);
    frw.ReadLine(line);
    i32 brightness = line.Get_i32();
    return brightness;
  }

  void Set(i32 brightness) {
    target.Set(brightness);

    RC::FileWrite fw(brightness_filename);
    fw.WriteStr(RC::RStr(brightness));
  }

  void Load() {
    try {
      target.Load();
    }
    catch(RC::ErrorMsg& e) {
      target.Set(Get());
    }
  }

  void IncrementTo(i32 maxval) {
    i32 br = target.Get();
    if (br < maxval) {
      Set(br+1);
    }
  }

  void DecrementTo(i32 minval) {
    i32 br = target.Get();
    if (br > minval) {
      Set(br-1);
    }
  }

  TargetState target;

  protected:
  RC::RStr brightness_filename;
};

#endif // BRIGHTNESS_H

