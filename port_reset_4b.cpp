#include <IOKit/IOKitLib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <iostream>

void force_hardware_reset(io_service_t port) {
    io_connect_t connect;
    // Attempt to open a connection to the driver
    kern_return_t kr = IOServiceOpen(port, mach_task_self(), 0, &connect);
    
    if (kr != kIOReturnSuccess) {
        std::cerr << "Could not open UserClient. Check SIP/Entitlements." << std::endl;
        return;
    }

    // Selector 1 is frequently the 'setPowerState' or 'setActive' method
    // This varies by OS version, but is a common 'Private' entry point
    uint64_t input = 0; // 0 = Off
    std::cout << "Sending Power Down command..." << std::endl;
    IOConnectCallScalarMethod(connect, 1, &input, 1, NULL, NULL);
    
    sleep(2);

    input = 1; // 1 = On
    std::cout << "Sending Power Up command..." << std::endl;
    IOConnectCallScalarMethod(connect, 1, &input, 1, NULL, NULL);

    IOServiceClose(connect);
}

int main() {
    CFMutableDictionaryRef matchingDict = IOServiceMatching("IOPort");
    io_iterator_t iter;
    IOServiceGetMatchingServices(kIOMainPortDefault, matchingDict, &iter);

    io_service_t port;
    while ((port = IOIteratorNext(iter))) {
        int foundIndex = -1;
        CFTypeRef ref = IORegistryEntryCreateCFProperty(port, CFSTR("port-index"), kCFAllocatorDefault, 0);
        if (!ref) ref = IORegistryEntryCreateCFProperty(port, CFSTR("PortNumber"), kCFAllocatorDefault, 0);
        
        if (ref) {
            CFNumberGetValue((CFNumberRef)ref, kCFNumberIntType, &foundIndex);
            CFRelease(ref);
            std::cout << "Found port " << foundIndex << std::endl;
        }

        std::cout << "Found a port, attempting UserClient reset..." << std::endl;
        force_hardware_reset(port);
        IOObjectRelease(port);
    }
    IOObjectRelease(iter);
    return 0;
}