#include <IOKit/IOKitLib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <iostream>

int main(int argc, char* argv[]) {
    // 1. Locate the Accessory Manager
    CFMutableDictionaryRef matchingDict = IOServiceMatching("IOAccessoryManagerUSBC");
    io_service_t service = IOServiceGetMatchingService(kIOMainPortDefault, matchingDict);

    if (!service) {
        std::cerr << "Failed to find IOAccessoryManagerUSBC. Ensure SIP is disabled." << std::endl;
        return 1;
    }

    // 2. Set the "LiquidDetected" property to True
    // This triggers an emergency VBUS shutdown for all ports
    std::cout << "Triggering Liquid Detection Fault..." << std::endl;
    CFBooleanRef faultState = kCFBooleanTrue;
    kern_return_t kr = IORegistryEntrySetCFProperty(service, CFSTR("LiquidDetected"), faultState);

    if (kr != kIOReturnSuccess) {
        std::cerr << "Failed to set property. Error: " << kr << std::endl;
    } else {
        std::cout << "VBUS Gated Off. Waiting 3 seconds..." << std::endl;
        sleep(3);

        // 3. Clear the fault to force a cold re-negotiation
        std::cout << "Clearing fault. Port will now cold-boot..." << std::endl;
        IORegistryEntrySetCFProperty(service, CFSTR("LiquidDetected"), kCFBooleanFalse);
    }

    IOObjectRelease(service);
    return 0;
}