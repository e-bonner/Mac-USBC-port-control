#include <IOKit/IOKitLib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>

const unsigned int offTime = 10;

kern_return_t reset_port(io_service_t port) {
    io_connect_t connect;
    // Attempt to open a connection to the driver
    kern_return_t kr = IOServiceOpen(port, mach_task_self(), 0, &connect);
    
    if (kr != kIOReturnSuccess) {
        fprintf(stderr, "Could not open UserClient. Check SIP/Entitlements. Error: %d\n", kr);
        return kr;
    }

    // Selector 1 is frequently the 'setPowerState' or 'setActive' method
    // This varies by OS version, but is a common 'Private' entry point
    uint64_t input = 0; // 0 = Off
    printf("Disabling port...\n");
    IOConnectCallScalarMethod(connect, 1, &input, 1, NULL, NULL);
    
    sleep(offTime);
    
    input = 2; // This somehow switchees the PD controller from disabled to standard mode
    printf("Enabling port...\n");
    IOConnectCallScalarMethod(connect, 1, &input, 1, NULL, NULL);

    IOServiceClose(connect);
    return kIOReturnSuccess;
}

/* Search for the specified USB-C port number and set portPtr if found.
 * Return values:
 *     0 - success
 *     1 - not found
 *     2 - port inactive
 */
int find_port(int target, io_service_t *portPtr) {
    CFMutableDictionaryRef matchingDict = IOServiceMatching("IOPort");
    io_iterator_t iter;
    IOServiceGetMatchingServices(kIOMainPortDefault, matchingDict, &iter);

    io_service_t port;
    int status = 1;
    while (status == 1 && (port = IOIteratorNext(iter))) {
        CFTypeRef ref = IORegistryEntryCreateCFProperty(port, CFSTR("PortTypeDescription"), kCFAllocatorDefault, 0);
        if (ref) {
            CFComparisonResult result = CFStringCompare((CFStringRef)ref, CFSTR("USB-C"), 0);
            CFRelease(ref);
            if (result != kCFCompareEqualTo) {
                continue;
            }
        } else {
            continue;
        }

        // Check various possible keys for the index
        ref = IORegistryEntryCreateCFProperty(port, CFSTR("port-index"), kCFAllocatorDefault, 0);
        if (!ref) ref = IORegistryEntryCreateCFProperty(port, CFSTR("PortNumber"), kCFAllocatorDefault, 0);
        if (ref) {
            int portIndex = -1;
            CFNumberGetValue((CFNumberRef)ref, kCFNumberIntType, &portIndex);
            CFRelease(ref);
            if (portIndex == target) {
                status = 0;
            } else {
                continue;
            }
        }

        ref = IORegistryEntryCreateCFProperty(port, CFSTR("ConnectionActive"), kCFAllocatorDefault, 0);
        if (ref) {
            Boolean active = CFBooleanGetValue((CFBooleanRef)ref);
            CFRelease(ref);
            if (!active) {
                status = 2;
            }
        } else {
            fprintf(stderr, "Failed to check port active status, continuing anyway\n");
        }
    }
    IOObjectRelease(iter);
    if (status == 0) {
        *portPtr = port;
    }
    return status;
}

/* Exit Codes:
 *     0 - Success
 *     1 - Invalid arguments (missing or invalid port number)
 *     2 - Port inactive
 *     3 - Failure to connect to driver
 */
int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: sudo %s <index 0-2>\n", argv[0]);
        return 1;
    }
    int target = atoi(argv[1]);

    io_service_t port;
    int portStatus = find_port(target, &port);
    switch (portStatus) {
        kern_return_t kr;
        case 0:
            kr = reset_port(port);
            IOObjectRelease(port);
            if (kr == kIOReturnSuccess) {
                return 0;
            } else {
                return 3;
            }
            break;
        case 1:
            fprintf(stderr, "Port number %d not found\n", target);
            return 1;
        case 2:
            fprintf(stderr, "Port number %d inactive\n", target);
            return 2;

    }
}