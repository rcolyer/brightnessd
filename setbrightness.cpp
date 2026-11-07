#include "brightness.h"
#include "RC/RC.h"

RC_USE

RC_MAIN {
  if (args.size() != 2) {
    cout << args[0] << " <brightness> [brightness.conf]\n";
    cout << args[0] << " +<brightness_increase> [brightness.conf]\n";
    cout << args[0] << " -<brightness_decrease> [brightness.conf]\n";
    return -1;
  }
  const RStr& set = args[1];

  RC::RStr conf_file = "/etc/brightness.conf";
  if (args.size() > 2) {
    conf_file = args[2];
  }

  BrightnessConf conf(conf_file);

  Brightness bright(conf.brightness_file, conf.target_file);

  i32 old_bright = bright.Get();
  i32 brightness = set.Get_i32();

  if (set[0] == '+' || set[0] == '-') {
    brightness = old_bright + brightness;
  }

  if (brightness < conf.brightness_min) {
    brightness = conf.brightness_min;
  }
  else if (brightness > conf.brightness_max) {
    brightness = conf.brightness_max;
  }

  bright.Set(brightness);

  return 0;
}

