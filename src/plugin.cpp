#include "app.hpp"

namespace trade {
namespace {
Application<> app;
bool started=false;
DWORD fault() {
    api.log("TradeIn: runtime failure. Disabled for the session.");
    if (app.exchange.busy()) app.review();
    return INFINITE;
}
DWORD step() {
    try {
        if (!started) {
            if (!app.start()) return INFINITE;
            started=true;
        }
        DWORD foreground{};
        GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
        return app.tick(GetTickCount64(),foreground==GetCurrentProcessId());
    } catch (...) {return fault();}
}
DWORD guarded() {
    __try {return step();}
    __except(EXCEPTION_EXECUTE_HANDLER) {return fault();}
}
void run() {
    bool active=true;
    for (;;) {
        const DWORD delay=active ? guarded() : INFINITE;
        if (delay==INFINITE) active=false;
        api.wait(active ? delay : 5000);
    }
}
} // namespace
} // namespace trade

BOOL APIENTRY DllMain(HMODULE self,DWORD why,LPVOID terminating) {
    using namespace trade;
    if (why==DLL_PROCESS_ATTACH) {
        module=self;
        if (!api.bind() || !modhost::sameProvider(api.reg)) return FALSE;
        api.listen(keyboard);
        api.reg(self,run);
    } else if (why==DLL_PROCESS_DETACH && !terminating && api.unreg) {
        api.unlisten(keyboard);
        api.unreg(self);
    }
    return TRUE;
}
