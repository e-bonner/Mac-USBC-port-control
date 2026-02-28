CXX = clang++
C = clang

port_reset: port_reset.c
	$(C) -framework IOKit -framework CoreFoundation -o $@ $<
