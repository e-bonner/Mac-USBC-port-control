#include <IOKit/IOKitLib.h>
#include <iostream>

// The 4-character code for Hard Reset
#define HRES_COMMAND 0x48524553 // 'HRES' in hex

int main() {
    // 1. Match the Hot Plug Manager devices
    CFMutableDictionaryRef matchingDict = IOServiceMatching("AppleHPMDevice");
    io_iterator_t iter;
    IOServiceGetMatchingServices(kIOMainPortDefault, matchingDict, &iter);

    io_service_t hpmDevice;
    int portCount = 0;

    while ((hpmDevice = IOIteratorNext(iter))) {
        std::cout << "Targeting HPM Device (Port " << portCount << ")..." << std::endl;

        io_connect_t connect;
        kern_return_t kr = IOServiceOpen(hpmDevice, mach_task_self(), 0, &connect);
        
        if (kr == kIOReturnSuccess) {
            // Selector 4 or 5 is often the 'SendCommand' method in AppleHPM
            // We send 'HRES' to trigger a physical power cycle
            uint64_t input[1] = { HRES_COMMAND };
            
            std::cout << "Sending 'HRES' (Hard Reset) command..." << std::endl;
            kr = IOConnectCallScalarMethod(connect, 4, input, 1, NULL, NULL);
            
            if (kr != kIOReturnSuccess) {
                // If selector 4 fails, try 5 (varies by macOS version)
                kr = IOConnectCallScalarMethod(connect, 5, input, 1, NULL, NULL);
            }

            if (kr == kIOReturnSuccess) {
                std::cout << "Command accepted. Port should power cycle now." << std::endl;
            } else {
                std::cerr << "Command rejected. Error: " << std::hex << kr << std::endl;
            }

            IOServiceClose(connect);
        } else {
            std::cerr << "Could not open HPM UserClient. Error: " << std::hex << kr << std::endl;
        }

        IOObjectRelease(hpmDevice);
        portCount++;
    }

    IOObjectRelease(iter);
    return 0;
}