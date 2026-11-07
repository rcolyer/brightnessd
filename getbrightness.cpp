#include "brightness.h"
#include "RC/RC.h"

RC_USE

RC_MAIN {
  RC::RStr conf_file = "/etc/brightness.conf";
  if (args.size() > 1) {
    conf_file = args[1];
  }

  BrightnessConf conf(conf_file);

  Brightness bright(conf.brightness_file, conf.target_file);
  cout << bright.Get() << endl;

  return 0;
}

