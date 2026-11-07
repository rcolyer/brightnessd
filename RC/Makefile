LIBBASE := $(shell basename $(PWD))
GCHNAME := $(LIBBASE).h.gch
MAINHEADER := $(LIBBASE).h
CXX?=g++
CXXFLAGS?=-Wall -std=c++11 -rdynamic -O3 -funroll-loops

ALLSOURCE:=
ifneq ("$(wildcard *.h)","")
	ALLSOURCE:=$(ALLSOURCE) *.h
endif
ifneq ("$(wildcard *.cpp)","")
	ALLSOURCE:=$(ALLSOURCE) *.cpp
endif

$(GCHNAME):  $(ALLSOURCE)
	$(CXX) $(CXXFLAGS) $(MAINHEADER)

clean:
	rm -f $(GCHNAME)

force:  clean $(GCHNAME)

