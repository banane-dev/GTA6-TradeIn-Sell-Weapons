#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>

#ifdef FAKE_HOOK
#define API extern "C" __declspec(dllexport)
#else
#define API extern "C" __declspec(dllimport)
#endif
using Cell = std::uint64_t;
using Dispatch = Cell*(*)(Cell,const Cell*,int);
using Logger = void(*)(const char*,bool);
using KeyListener = void(*)(DWORD,WORD,BYTE,BOOL,BOOL,BOOL,BOOL);
API void setView(void* address);
API void setPad(WORD buttons);
API void setKey(DWORD key,BOOL released);
API unsigned blocked();
API void setMock(Dispatch call, Logger log, unsigned build, Cell unavailable);
API DWORD advanceFiber();
API bool stopped();
