#include <IOKit/IOKitLib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <iostream>
#include <string>

void reset_specific_port(int target_port) {
    // 1. Match the individual Port nubs
    CFMutableDictionaryRef matchingDict = IOServiceMatching("IOAccessoryPort");
    io_iterator_t iter;
    
    if (IOServiceGetMatchingServices(kIOMainPortDefault, matchingDict, &iter) != kIOReturnSuccess) {
        std::cerr << "Could not find any IOAccessoryPort services." << std::endl;
        return;
    }

    io_service_t portService;
    bool found = false;

    while ((portService = IOIteratorNext(iter))) {
        CFTypeRef portNumRef = IORegistryEntryCreateCFProperty(portService, CFSTR("PortNumber"), kCFAllocatorDefault, 0);
        
        if (portNumRef && CFGetTypeID(portNumRef) == CFNumberGetTypeID()) {
            int portNum;
            CFNumberGetValue((CFNumberRef)portNumRef, kCFNumberIntType, &portNum);
            
            if (portNum == target_port) {
                found = true;
                std::cout << "Found Port " << portNum << ". Triggering isolated reset..." << std::endl;

                // Toggle LiquidDetected on the specific port nub
                IORegistryEntrySetCFProperty(portService, CFSTR("LiquidDetected"), kCFBooleanTrue);
                
                // Allow time for the PD controller to discharge the line
                sleep(2); 

                IORegistryEntrySetCFProperty(portService, CFSTR("LiquidDetected"), kCFBooleanFalse);
                std::cout << "Reset command sent to Port " << portNum << "." << std::endl;
            }
            CFRelease(portNumRef);
        }
        IOObjectRelease(portService);
        if (found) break;
    }
    IOObjectRelease(iter);

    if (!found) {
        std::cerr << "Port index " << target_port << " not found." << std::endl;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: sudo ./port_reset <port_index (0, 1, or 2)>" << std::endl;
        return 1;
    }
    int index = std::stoi(argv[1]);
    reset_specific_port(index);
    return 0;
}