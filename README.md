# brightnessd

The `brightnessd` daemon is a Linux tool for automatically regulating the
brightness of your computer screen according to a configured daily schedule.
The goal of this program is to reduce evening light exposure on a schedule to
help improve sleep regulation.  An attempt is made at installation to
autodetect the location of the `/sys/class/backlight` file for your system, but
it might require correcting this in the `/etc/brightness.conf` file to the
correct target for your backlight.  This must also have a corresponding value
for the minimum and maximum brightness (which can differ sometimes between
systems), along with the times of day to start and finish dimming and
brightening the display.  The included `getbrightness` and `setbrightness`
commands interoperate with this tool, giving a way to adjust the current
brightness in such a way that `brightnessd` will accept the change, but
gradually restore the brightness to the schedule.

# Compiling and Installing

Use git to clone this repository:

```
git clone https://github.com/rcolyer/brightnessd.git
```

Then run the compilation and installation:

```
cd brightnessd
make
sudo make install
```

The `sudo make install` command will do several things:
 * If it doesn't exist, add a brightness (configurable with the PERMGROUP env
   variable) group and add as its first user the user which owns the
   repository files.
 * Install the `brightnessd` daemon and tools `getbrightness` and
   `setbrightness` to /usr/local/bin (configurable with the BINDIR env
   variable).  This will also set `setbrightness` to be executable as root
   by members of the brightness group.
 * If no config file exists, copy the brightness.conf from the repository to
   /etc (configurable with the ETCDIR env variable).
 * If none exists, setup a crontab entry for root to start brightnessd at
   boot.
 * Terminate and attempt to restart brightnessd.

Note that the first attempt to launch brightnessd might fail if the config
file settings are not yet correct for your system.  See `/etc/brightness.conf`
to adjust these.

Behavior is recorded in `/var/log/brightness.log` (configurable), a log file
which resets each time brightnessd is restarted.

# License

`brightnessd` is licensed under the GPLv3.

