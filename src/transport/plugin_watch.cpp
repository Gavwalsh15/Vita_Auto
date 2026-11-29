#include "transport/plugin_watch.h"

#include <psp2/kernel/threadmgr.h>

#include "logger/vita_log.h"
#include "vita_auto_usb.h"

namespace plugin_watch {
namespace {

constexpr uint32_t PING_INTERVAL_US = 250000;
constexpr int PING_THREAD_PRIORITY = 0x10000100 - 8;
constexpr int PING_THREAD_STACK = 0x1000;

volatile uint32_t g_started = 0;

int pingMain(SceSize, void*)
{
    for (;;) {
        vitaAutoApKeepAlive();
        sceKernelDelayThread(PING_INTERVAL_US);
    }
    return 0;
}

} // namespace

void start()
{
    if (__atomic_exchange_n(&g_started, 1u, __ATOMIC_ACQ_REL) != 0)
        return;
    const SceUID thread = sceKernelCreateThread("vita-auto-plugin-ping", pingMain, PING_THREAD_PRIORITY,
                                                PING_THREAD_STACK, 0, 0, nullptr);
    if (thread < 0 || sceKernelStartThread(thread, 0, nullptr) < 0) {
        vitaLog("plugin: keep-alive thread did not start (0x%08x)", static_cast<unsigned>(thread));
        if (thread >= 0)
            sceKernelDeleteThread(thread);
        __atomic_store_n(&g_started, 0u, __ATOMIC_RELEASE);
    }
}

} // namespace plugin_watch
