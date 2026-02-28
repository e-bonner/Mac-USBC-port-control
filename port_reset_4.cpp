#include <IOKit/IOKitLib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <iostream>

void try_reset(io_service_t portService, int index) {
    // Attempt 1: The Liquid Spoof (Physical Cut)
    // We try to set it on the port itself or the parent
    IORegistryEntrySetCFProperty(portService, CFSTR("LiquidDetected"), kCFBooleanTrue);
    
    // Attempt 2: Port Sleep/Wake Toggle (Logical Reset)
    // 0 is often 'Off/Suspended', 1 is 'Active'
    uint32_t offState = 0;
    CFNumberRef val = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &offState);
    IORegistryEntrySetCFProperty(portService, CFSTR("IOPortTransportState"), val);
    CFRelease(val);

    std::cout << "Commands sent to Port " << index << ". Waiting for discharge..." << std::endl;
    sleep(2);

    // Restore
    IORegistryEntrySetCFProperty(portService, CFSTR("LiquidDetected"), kCFBooleanFalse);
    uint32_t onState = 1;
    val = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &onState);
    IORegistryEntrySetCFProperty(portService, CFSTR("IOPortTransportState"), val);
    CFRelease(val);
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

        if (foundIndex == target) {
            found = true;
            try_reset(port, foundIndex);
        }
        IOObjectRelease(port);
    }
    IOObjectRelease(iter);

    if (!found) std::cout << "Still could not find port with index " << target << std::endl;
    return 0;
}