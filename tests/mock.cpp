#define FAKE_HOOK
#include "mock.hpp"

// Offline export shim only. The test binary loads the unmodified ASI.
namespace {
void* host{};
void* fiber{};
void (*entry)(){};
HMODULE owner{};
DWORD delay{};
Dispatch dispatcher{};
Logger logger{};
Cell missing{}, native{}, args[32]{};
unsigned version{};
int argc{};
void* image{};

KeyListener keys{};
WORD pad{};
unsigned mask{};
VOID WINAPI run(void*) { entry(); SwitchToFiber(host); }
}

API void scriptRegister(HMODULE dll, void (*fn)()) { owner=dll; entry=fn; }
API void scriptUnregister(HMODULE dll) {
    if (dll == owner) { owner=nullptr; entry=nullptr; }
}
API void scriptWait(DWORD ms) { delay=ms; SwitchToFiber(host); }
API void logLine(const char* line) { logger(line,false); }

API unsigned getGameVersion() { return version; }
API BOOL nativeExists(Cell id) { return id && id != missing; }
API void nativeInit(Cell id) { native=id; argc=0; }
API void nativePush64(Cell cell) { if (argc<32) args[argc++]=cell; }
API Cell* nativeCall() { return dispatcher(native,args,argc); }

API void setMock(Dispatch call, Logger log, unsigned build, Cell unavailable) {
    host=IsThreadAFiber() ? GetCurrentFiber() : ConvertThreadToFiber(nullptr);
    dispatcher=call;
    logger=log;
    version=build;
    missing=unavailable;
}
API DWORD advanceFiber() {
    if (!host || !entry) return INFINITE;
    if (!fiber) fiber=CreateFiber(0,run,nullptr);
    if (!fiber) return INFINITE;
    delay=INFINITE;
    SwitchToFiber(fiber);
    return delay;
}
API bool stopped() {
    if (fiber) DeleteFiber(fiber);
    fiber=nullptr;
    return !entry && !owner && !keys;
}
API void setView(void* address) {image=address;}
API void setKey(DWORD key,BOOL released) {keys(key,1,0,FALSE,FALSE,FALSE,released);}
API void setPad(WORD buttons) {pad=buttons;}
API unsigned blocked() {const auto was=mask;mask=0;return was;}
API void* getGameBase() {return image;}
API BOOL gameInView() {return TRUE;}
API void drawText(const char*,float,float,float,unsigned,int) {}
API void keyboardHandlerRegister(KeyListener k) {keys=k;}
API void keyboardHandlerUnregister(KeyListener k) {if (keys==k) keys=nullptr;}
API void blockGameInput(unsigned bits) {mask=bits;}
API BOOL getPadState(WORD* state) {*state=pad;return TRUE;}
