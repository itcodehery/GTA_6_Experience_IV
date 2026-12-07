#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <exception>

extern "C" {
    int _fltused = 0;

    int __cdecl atexit(void(__cdecl*)()) {
        return 0;
    }

    // x86 MSVC helper: float in xmm0 -> uint32_t in eax (SSE2)
    __declspec(naked) void __cdecl _ftoui3() {
        __asm {
            sub esp, 16
            movss dword ptr [esp], xmm0
            fld dword ptr [esp]
            fnstcw word ptr [esp + 12]
            movzx eax, word ptr [esp + 12]
            or eax, 0C00h
            mov word ptr [esp + 14], ax
            fldcw word ptr [esp + 14]
            fistp qword ptr [esp]
            fldcw word ptr [esp + 12]
            mov eax, dword ptr [esp]
            add esp, 16
            ret
        }
    }

    // x86 MSVC helper: int64_t in edx:ecx -> double in xmm0
    __declspec(naked) void __cdecl _ltod3() {
        __asm {
            sub esp, 8
            mov dword ptr [esp], ecx
            mov dword ptr [esp + 4], edx
            fild qword ptr [esp]
            fstp qword ptr [esp]
            movsd xmm0, qword ptr [esp]
            add esp, 8
            ret
        }
    }
}

void* __cdecl operator new(size_t sz) {
    void* p = std::malloc(sz ? sz : 1);
    return p;
}

void* __cdecl operator new[](size_t sz) {
    return ::operator new(sz);
}

void __cdecl operator delete(void* p) noexcept {
    if (p) std::free(p);
}

void __cdecl operator delete(void* p, size_t) noexcept {
    if (p) std::free(p);
}

void __cdecl operator delete[](void* p) noexcept {
    if (p) std::free(p);
}

void __cdecl operator delete[](void* p, size_t) noexcept {
    if (p) std::free(p);
}

namespace std {
    void (__cdecl* _Raise_handler)(const stdext::exception&) = nullptr;
    [[noreturn]] void __cdecl _Xlength_error(const char*) {
        TerminateProcess(GetCurrentProcess(), 1);
        __assume(0);
    }
    [[noreturn]] void __cdecl _Xout_of_range(const char*) {
        TerminateProcess(GetCurrentProcess(), 1);
        __assume(0);
    }
}
