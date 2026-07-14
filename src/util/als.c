#include <mgba-util/als.h>
#include <math.h>

#if defined(__linux__)
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>

static int als_fd = -1;
static bool als_init = false;

bool mALSHasSensor(void) {
	if (als_init) {
		return als_fd >= 0;
	}
	als_init = true;
	als_fd = open("/sys/bus/iio/devices/iio:device0/in_illuminance_raw", O_RDONLY | O_NONBLOCK);
	if (als_fd < 0) {
		als_fd = open("/sys/bus/iio/devices/iio:device1/in_illuminance_raw", O_RDONLY | O_NONBLOCK);
	}
	return als_fd >= 0;
}

int mALSReadLevel(void) {
	if (!mALSHasSensor()) return -1;
	
	char buf[32];
	lseek(als_fd, 0, SEEK_SET);
	int n = read(als_fd, buf, sizeof(buf) - 1);
	if (n > 0) {
		buf[n] = '\0';
		int lux = 0;
		if (sscanf(buf, "%d", &lux) == 1) {
			int level = (int)(cbrtf((float)lux) / 2.0f);
			if (level > 15) level = 15;
			if (level < 0) level = 0;
			return level;
		}
	}
	return 0;
}

#elif defined(__APPLE__)
#include <dlfcn.h>
#include <mach/mach.h>
#include <CoreFoundation/CoreFoundation.h>

#define kIOMasterPortDefault 0
#define kIOReturnSuccess 0

typedef mach_port_t io_object_t;
typedef io_object_t io_registry_entry_t;
typedef io_object_t io_service_t;
typedef io_object_t io_connect_t;

static bool als_init = false;
static bool als_has_sensor = false;
static io_connect_t als_connect = 0;
static void* iokit_handle = NULL;

typedef CFMutableDictionaryRef (*IOServiceMatching_t)(const char*);
typedef io_service_t (*IOServiceGetMatchingService_t)(mach_port_t, CFDictionaryRef);
typedef int (*IOServiceOpen_t)(io_service_t, task_port_t, uint32_t, io_connect_t*);
typedef int (*IOConnectCallScalarMethod_t)(io_connect_t, uint32_t, const uint64_t*, uint32_t, uint64_t*, uint32_t*);
typedef int (*IOObjectRelease_t)(io_object_t);

static IOServiceMatching_t pIOServiceMatching = NULL;
static IOServiceGetMatchingService_t pIOServiceGetMatchingService = NULL;
static IOServiceOpen_t pIOServiceOpen = NULL;
static IOConnectCallScalarMethod_t pIOConnectCallScalarMethod = NULL;
static IOObjectRelease_t pIOObjectRelease = NULL;

bool mALSHasSensor(void) {
	if (als_init) return als_has_sensor;
	als_init = true;
	
	iokit_handle = dlopen("/System/Library/Frameworks/IOKit.framework/IOKit", RTLD_LAZY);
	if (!iokit_handle) return false;
	
	pIOServiceMatching = (IOServiceMatching_t)dlsym(iokit_handle, "IOServiceMatching");
	pIOServiceGetMatchingService = (IOServiceGetMatchingService_t)dlsym(iokit_handle, "IOServiceGetMatchingService");
	pIOServiceOpen = (IOServiceOpen_t)dlsym(iokit_handle, "IOServiceOpen");
	pIOConnectCallScalarMethod = (IOConnectCallScalarMethod_t)dlsym(iokit_handle, "IOConnectCallScalarMethod");
	pIOObjectRelease = (IOObjectRelease_t)dlsym(iokit_handle, "IOObjectRelease");
	
	if (!pIOServiceMatching || !pIOServiceGetMatchingService || !pIOServiceOpen || !pIOConnectCallScalarMethod || !pIOObjectRelease) {
		return false;
	}
	
	io_service_t service = pIOServiceGetMatchingService(kIOMasterPortDefault, pIOServiceMatching("AppleLMUController"));
	if (service) {
		if (pIOServiceOpen(service, mach_task_self(), 0, &als_connect) == kIOReturnSuccess) {
			als_has_sensor = true;
		}
		pIOObjectRelease(service);
	}
	return als_has_sensor;
}

int mALSReadLevel(void) {
	if (!mALSHasSensor()) return -1;
	
	uint32_t outputCount = 2;
	uint64_t values[2] = {0, 0};
	if (pIOConnectCallScalarMethod(als_connect, 0, NULL, 0, values, &outputCount) == kIOReturnSuccess) {
		uint64_t lux = values[0] > values[1] ? values[0] : values[1];
		int level = (int)(cbrtf((float)lux) / 2.0f);
		if (level > 15) level = 15;
		if (level < 0) level = 0;
		return level;
	}
	return 0;
}

#else

bool mALSHasSensor(void) { return false; }
int mALSReadLevel(void) { return -1; }

#endif
