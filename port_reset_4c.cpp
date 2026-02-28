#include <IOKit/IOKitLib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <iostream>
// #include <IOKit/pwr_mgt/IOPM.h>

void try_reset(io_service_t port, int index) {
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
    
    sleep(10);
    
    input = 2; // 1 = On
    std::cout << "Sending Power Up command..." << std::endl;
    IOConnectCallScalarMethod(connect, 1, &input, 1, NULL, NULL);

    IOServiceClose(connect);
}

void wake_port(io_service_t portService) {
    // 1. Try a 'Power Tickle' - this tells the kernel the device is needed
    // This often forces a re-evaluation of the power state
    IORegistryEntrySetCFProperty(portService, CFSTR("IOPortTransportState"), kCFBooleanTrue);
    
    // 2. Direct Power Management call
    // This is the standard 'Wake' call for IOKit objects
    // IOPMSoftRetain(portService); 
    
    // 3. Force a re-probe by calling the 'Matching' update
    // This tells the kernel to look for new hardware on this nub
    // IOServiceTerminate(portService, kIOServiceRequired); 
    // Note: On Apple Silicon, Terminate on an HPM nub often triggers a hardware re-init
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: sudo ./port_reset <index 0-2>" << std::endl;
        return 1;
    }
    int target = std::stoi(argv[1]);

    // Match 'IOPort' instead of 'IOAccessoryPort'
    CFMutableDictionaryRef matchingDict = IOServiceMatching("IOPort");
    io_iterator_t iter;
    IOServiceGetMatchingServices(kIOMainPortDefault, matchingDict, &iter);

    io_service_t port;
    bool found = false;
    while ((port = IOIteratorNext(iter))) {
        int foundIndex = -1;
        // Check various possible keys for the index
        CFTypeRef ref = IORegistryEntryCreateCFProperty(port, CFSTR("port-index"), kCFAllocatorDefault, 0);
        if (!ref) ref = IORegistryEntryCreateCFProperty(port, CFSTR("PortNumber"), kCFAllocatorDefault, 0);
        
        if (ref) {
            CFNumberGetValue((CFNumberRef)ref, kCFNumberIntType, &foundIndex);
            CFRelease(ref);
        }

        ref = IORegistryEntryCreateCFProperty(port, CFSTR("PortTypeDescription"), kCFAllocatorDefault, 0);
        if (ref) {
            char usbCStr[] = "USB-C";
            CFStringRef usbCCFStr = CFStringCreateWithCStringNoCopy(kCFAllocatorDefault, usbCStr, kCFStringEncodingASCII, kCFAllocatorNull);
            CFComparisonResult result = CFStringCompare((CFStringRef)ref, CFSTR("USB-C"), 0);
            CFRelease(ref);
            if (result != kCFCompareEqualTo) {
                continue;
            }
        } else {
            continue;
        }

        ref = IORegistryEntryCreateCFProperty(port, CFSTR("ConnectionActive"), kCFAllocatorDefault, 0);
        if (ref) {
            Boolean active = CFBooleanGetValue((CFBooleanRef)ref);
            CFRelease(ref);
            if (!active) {
                std::cerr << "No connection active on port " << target << std::endl;
            }
        } else {
            continue;
        }

        if (foundIndex == target) {
            found = true;
            try_reset(port, foundIndex);
            // wake_port(port);
        }
        IOObjectRelease(port);
    }
    IOObjectRelease(iter);

    if (!found) std::cout << "Still could not find port with index " << target << std::endl;
    return 0;
}