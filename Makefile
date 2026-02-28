CXX = clang++
C = clang

port_reset: port_reset.c
	$(C) -framework IOKit -framework CoreFoundation -o $@ $<
	codesign --force --sign - --entitlements entitlements.plist --timestamp=none $@
%: %.cpp
	$(CXX) -framework IOKit -framework CoreFoundation -o $@ $<
	codesign --force --sign - --entitlements entitlements.plist --timestamp=none $@