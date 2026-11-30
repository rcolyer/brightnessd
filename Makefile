ifeq ($(PREFIX),)
    PREFIX := /usr/local
    ifeq ($(ETCDIR),)
        ETCDIR := /etc
    endif
else
    ifeq ($(ETCDIR),)
        ETC := $(PREFIX)/etc
    endif
endif
ifeq ($(BINDIR),)
    BINDIR := $(PREFIX)/bin
endif
ifeq ($(PERMGROUP),)
    PERMGROUP := brightness
endif

all: brightnessd setbrightness getbrightness

clean:
	rm -f brightnessd setbrightness getbrightness

install: all
	@if ! getent group $(PERMGROUP) >/dev/null; \
	then \
	FIRSTUSER="$$(stat -c '%U' brightnessd.cpp)" ; \
		read -p "Create $(PERMGROUP) group and add $$FIRSTUSER? [Y/n]: " RES; \
		if [ "$$RES" = "" -o "$$RES" = "Y" -o "$$RES" = "y" ]; \
		then \
			groupadd $(PERMGROUP) -U "$$FIRSTUSER"; \
		fi; \
	else \
		echo "Found group: $$(getent group $(PERMGROUP))"; \
	fi
	@if ! [ -e "$(ETCDIR)/brightness.conf" -a "$(RESETCONF)" != "yes" ] ; \
	then \
		cat brightness.conf | while read line ; \
		do \
			if echo $$line | grep -q "^brightness_file "; \
			then \
				echo "brightness_file $$(/bin/ls /sys/class/backlight/*/brightness | head -n 1)"; \
			else \
				echo "$$line"; \
			fi; \
		done >$(ETCDIR)/brightness.conf; \
	fi
	killall brightnessd 2>/dev/null || true
	cp brightnessd setbrightness getbrightness $(BINDIR)
	chown root:$(PERMGROUP) $(BINDIR)/setbrightness
	chmod 4750 $(BINDIR)/setbrightness
	@crontab -l | grep -q brightnessd || \
		echo "$$(crontab -l)\n\n@reboot\t$(BINDIR)/brightnessd\n" | crontab
	@echo "Crontab entry:  $$(crontab -l | grep brightnessd)"
	$(BINDIR)/brightnessd


brightnessd:  brightnessd.cpp brightness.h
	g++ -std=c++11 -rdynamic -O2 -o brightnessd brightnessd.cpp -lrt
	
setbrightness:  setbrightness.cpp brightness.h
	g++ -std=c++11 -rdynamic -O2 -o setbrightness setbrightness.cpp -lrt

getbrightness:  getbrightness.cpp brightness.h
	g++ -std=c++11 -rdynamic -O2 -o getbrightness getbrightness.cpp -lrt

