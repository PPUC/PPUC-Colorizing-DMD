// A VPX plugin that does nothing: the plugin store's test installs and loads it. The entry points
// are the ones of the plugin SDK's MsgPlugin.h, for the id "StoreTest".

#include <cstdint>

#ifdef _WIN32
#define STORE_TEST_EXPORT extern "C" __declspec(dllexport)
#else
#define STORE_TEST_EXPORT extern "C" __attribute__((visibility("default")))
#endif

STORE_TEST_EXPORT void StoreTestPluginLoad(uint32_t endpoint, const void* api);
STORE_TEST_EXPORT void StoreTestPluginUnload();

void StoreTestPluginLoad(uint32_t, const void*) {}
void StoreTestPluginUnload() {}
