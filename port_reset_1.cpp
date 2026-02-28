#import <IOKit/IOKitLib.h>

// Private symbols from IOAccessoryManager.framework
// Note: These require private headers or manual symbol lookup
typedef int (*IOPortSetActive)(io_service_t service, boolean_t active);

void toggle_m1_port(int port_id, bool active) {
    // 1. Find the service for the specific port
    CFMutableDictionaryRef matching = IOServiceMatching("IOAccessoryPort");
    // You'd filter by the "PortNumber" or "LocationID" property here
    
    io_service_t portService = IOServiceGetMatchingService(kIOMainPortDefault, matching);
    
    if (portService) {
        // 2. Open a connection to the Accessory Manager User Client
        io_connect_t connect;
        IOServiceOpen(portService, mach_task_self(), 0, &connect);
        
        // 3. Call the undocumented 'setActive' selector.
        // On M1 Pro, selectors often change, but 0x1 is frequently 'setPowerState'
        uint64_t input = active ? 1 : 0;
        IOConnectCallScalarMethod(connect, SOME_PRIVATE_SELECTOR, &input, 1, NULL, NULL);
        
        IOServiceClose(connect);
        IOObjectRelease(portService);
    }
}