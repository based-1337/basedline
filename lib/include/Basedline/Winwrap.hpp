#pragma once

#ifdef __WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#undef WIN32_LEAN_AND_MEAN

// bruh
#undef STRICT
#undef DELETE

#ifndef CONSOLE_READ_NOREMOVE
#define CONSOLE_READ_NOREMOVE   0x0001
#endif

#ifndef CONSOLE_READ_NOWAIT
#define CONSOLE_READ_NOWAIT     0x0002
#endif

typedef BOOL (WINAPI *PReadConsoleInputExW) (
	HANDLE hConsoleInput,
	PINPUT_RECORD lpBuffer,
	DWORD nLength,
	LPDWORD lpNumberOfEventsRead,
	USHORT wFlags
);

static HMODULE GetKernel32 () {
	static HMODULE hKernel32 = nullptr;
	if (!hKernel32)
		hKernel32 = GetModuleHandle ("kernel32.dll");
	return hKernel32;
}

static PReadConsoleInputExW GetPReadConsoleInputExW () {
	static PReadConsoleInputExW p = nullptr;
	if (!p) {
		HMODULE hKernel32 = GetKernel32();
		if (!hKernel32) return nullptr;
		p = (PReadConsoleInputExW) GetProcAddress (hKernel32, "ReadConsoleInputExW");
	}
	return p;
}

#endif
