/**
 * Gran Turismo 6 Recompiled — entry point
 *
 * Brings up the ps3recomp virtual machine, loads EMAIN.ELF at its own
 * addresses, registers the lifted function table, and calls the guest's
 * entry point.
 *
 * There is deliberately no import resolver here. Every one of this title's
 * 439 import thunks was lifted as `ps3_hle_call(<nid>, ctx)` (the lifter's
 * --hle-stubs path, fed by scripts/gen_hle_stubs.py reading the ELF's own
 * module descriptors), so imports resolve by NID inside the runtime with
 * nothing to patch at load time.
 */

#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#if defined(_MSC_VER)
#define gt6_bswap32 _byteswap_ulong
#else
#define gt6_bswap32 __builtin_bswap32
#endif

#include "ps3emu/ps3types.h"
#include "ps3emu/error_codes.h"
#include "ps3emu/module.h"

#include "ppu_context.h"
#include "vm.h"
#include "lv2_syscall_table.h"
#include "sys_ppu_thread.h"

#include "elf_loader.h"

/* The lifter's function table, defined in the generated sources. Declared here
 * rather than including generated/ppu_recomp.h: that header defines its own
 * ppu_context, which collides with the runtime's. The two layouts are kept
 * identical by the lifter, and this is the only symbol we need from it. */
extern "C" {
typedef struct { uint64_t addr; void (*func)(ppu_context*); const char* name; } func_entry;
extern const func_entry function_table[];
extern const uint64_t   function_table_count;   /* entries, excluding sentinel */
}

/* Definitions the runtime and the HLE libraries declare extern. */
uint8_t* vm_base = nullptr;
ps3_module_registry g_ps3_module_registry = {};

extern "C" {
void ppu_register_function(uint64_t addr, void (*fn)(ppu_context*));
void ppu_recomp_register(void);           /* installs function_table[] */
void ppu_install_thread_trampoline(void);
void ppu_hle_register_all(void);          /* generated: src/gen/ppu_hle_nids.cpp */
void gt6_hle_overrides(void);             /* src/stubs.cpp: game-specific HLE fixes */
void ppu_sysprx_register(void);
void ppu_fs_register(void);
uint32_t ppu_load_elf(const char* path);   /* ELF -> guest RAM, returns entry OPD */
int  ppu_run(uint32_t entry_opd, uint32_t stack_top);
uint64_t ppu_guest_call(uint32_t opd, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3,
                        uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7);
extern void (*g_ps3_guest_caller)(uint32_t, uint64_t, uint64_t, uint64_t, uint64_t,
                                  uint64_t, uint64_t, uint64_t, uint64_t);
static void gt6_guest_caller(uint32_t opd, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3,
                             uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7)
{ ppu_guest_call(opd, a0, a1, a2, a3, a4, a5, a6, a7); }
extern uint32_t g_ppu_main_stack_addr;
extern uint32_t g_ppu_main_stack_size;
extern int g_sys_process_exit_called;
extern int32_t g_sys_process_exit_code;
void ps3_install_guest_ptr_trap(void);
unsigned int ps3_hle_count(void);
void cellfs_set_root_path(const char* root);
void cellfs_add_path_mapping(const char* ps3_prefix, const char* host_path);
extern const char* ppu_vfs_root;          /* runtime/ppu/ppu_fs.cpp */
void cellGame_init_from_paramsfo(const char* sfo_path);
/* sys_fs.cpp's path-translation root: /dev_bdvd/... is stripped and appended
 * to this. It must be the directory containing PS3_GAME. */
extern char g_sys_fs_root[512];
void vm_write32(uint64_t addr, uint32_t val);   /* big-endian guest store */
uint32_t vm_read32(uint64_t addr);
extern uint32_t ppu_hle_inject_base;      /* HLE-visible GCM window base */
uint32_t ppu_prof_resolve_host(void* ra);  /* host RIP -> guest function addr */
int  ppu_stwcx32(uint64_t ea, uint32_t expected, uint32_t val);
void ps3_indirect_call(ppu_context* ctx);
void ps3_hle_call(unsigned nid, ppu_context* ctx);
uint8_t vm_read8(uint64_t addr);
void ppu_guard_page(uint32_t guest_ea);
void vm_write64(uint64_t a, uint64_t v);
void vm_write8(uint64_t a, uint8_t v);
void vm_write16(uint64_t a, uint16_t v);
uint64_t vm_read64(uint64_t a);
extern const char* g_hle_inflight[64];    /* per-thread: HLE currently executing */
void gt6_spu_register_all(void);         /* generated: src/gen/spu_workloads.c */
void gt6_spu_register_pm_clean(void);    /* WWS job-manager PM, image id 5 */
void gt6_spu_register_jobs(void);        /* 15 runtime SPURS job images, ids 6..20 */
void gt6_start_present_thread(void);     /* src/gt6_present.cpp */
}

/* RSX local memory, as cellGcmGetConfiguration reports it (cellGcmSys.c). */
#define GT6_LOCAL_MEM_BASE 0xC0000000u
#define GT6_LOCAL_MEM_SIZE 0x10000000u

/* This dump's extracted disc tree, relative to the project root. */
#define GT6_GAME_ROOT "PS3-Version/Gran Turismo 6 (USA) (En,Ja,Fr)"
#define GT6_GAME_DIR  GT6_GAME_ROOT "/PS3_GAME"
#define GT6_USRDIR    GT6_GAME_DIR "/USRDIR"

/* GCM control/label page. cellGcmSys keeps put/get/ref and the label slots
 * here, and the RSX pump reads them every frame. */
#define GT6_GCM_CTRL_BASE  0x03000000u
#define GT6_GCM_CTRL_SIZE  0x00010000u

/* argv/envp block handed to the guest _start. */
#define GT6_ARGV_BASE      0x00F00000u

/* cellFs prepends its VFS root to a *relative* mapping host path. The mapping
 * table below is written relative to the project root, so passing it through
 * unchanged turned
 *     /dev_bdvd/PS3_GAME/USRDIR/GT.VOL
 * into
 *     <USRDIR>/PS3-Version/.../PS3_GAME/PS3_GAME/USRDIR/GT.VOL
 * -- which is why the absolute GT.VOL open never landed. Resolve every mapping
 * to an absolute host path first; cellFs then uses it verbatim. */
static void gt6_abs_path(char* out, size_t cap, const char* in)
{
#ifdef _WIN32
    char tmp[MAX_PATH];
    DWORD n = GetFullPathNameA(in, MAX_PATH, tmp, nullptr);
    if (n == 0 || n >= MAX_PATH) { snprintf(out, cap, "%s", in); return; }
    snprintf(out, cap, "%s", tmp);
    for (char* p = out; *p; ++p) if (*p == '\\') *p = '/';
#else
    snprintf(out, cap, "%s", in);
#endif
}

static void gt6_add_mapping(const char* ps3_prefix, const char* host)
{
    char abs[512], with_slash[520];
    gt6_abs_path(abs, sizeof abs, host);
    size_t n = strlen(abs);
    snprintf(with_slash, sizeof with_slash, "%s%s", abs,
             (n && abs[n - 1] == '/') ? "" : "/");
    cellfs_add_path_mapping(ps3_prefix, with_slash);
    printf("[GT6] map %-28s -> %s\n", ps3_prefix, with_slash);
}

/* Main thread stack. The runtime hands ppu_thread stacks out of its own
 * region at 0xD0000000; main is created by us, so it needs one too. 1 MB
 * matches what lv2 gives a title's primary thread. */
#define GT6_MAIN_STACK_BASE 0xCFE00000u
#define GT6_MAIN_STACK_SIZE 0x00100000u

static ppu_context g_main_ctx;

/* function_table[] is emitted in ascending address order and
 * sentinel-terminated; function_table_count excludes the sentinel. */
static void (*dispatch_lookup(uint32_t guest_addr))(ppu_context*)
{
    uint64_t lo = 0, hi = function_table_count;
    while (lo < hi) {
        uint64_t mid = lo + (hi - lo) / 2;
        uint32_t a = (uint32_t)function_table[mid].addr;
        if (a == guest_addr) return function_table[mid].func;
        if (a < guest_addr) lo = mid + 1; else hi = mid;
    }
    return nullptr;
}

/* Nearest lifted function at or below `addr`, for turning a saved return
 * address back into func_XXXXXXXX+offset. */
static uint32_t enclosing_func(uint32_t addr)
{
    uint64_t lo = 0, hi = function_table_count, best = 0;
    while (lo < hi) {
        uint64_t mid = lo + (hi - lo) / 2;
        uint32_t a = (uint32_t)function_table[mid].addr;
        if (a <= addr) { best = a; lo = mid + 1; } else hi = mid;
    }
    return (uint32_t)best;
}

#ifdef _WIN32
/* GT6_MAINSTACK=<seconds>: after that long, print the main thread's guest call
 * chain. The lifter's fragment model leaves the ABI back-chain LR slots zero,
 * so walking is useless; scanning the stack for words that land inside a lifted
 * function is not, and a lifted function's name IS its guest address.
 *
 * The runtime has ppu_dump_guest_stack, but it filters to guest < 0x600000 --
 * this title's code runs to 0xBE0AF4, so every address worth seeing here is
 * outside that window. */
#define GT6_CODE_LO 0x00010000u
#define GT6_CODE_HI 0x00F908C4u

static HANDLE g_main_thread;
static uintptr_t g_last_rip;
static void dump_hostmap(void);

/* GT6_GUARD=<watch>:<arm>: spin until the guest word at <arm> becomes
 * non-zero, then write-protect <watch>'s page so the runtime's guard handler
 * reports every writer into it.
 *
 * The store watch (LBP_WW) only sees lifted vm_write8/16/32. A 64-bit `std`,
 * an atomic, or a host-side memset lands invisibly -- and this title has a
 * free-list entry whose fields are zeroed at init and read back as -1 with no
 * store in between, which is exactly that shape. */
static DWORD WINAPI guard_arm(LPVOID spec)
{
    uint32_t watch = 0, arm = 0, want = 0;
    int n = sscanf((const char*)spec, "%x:%x:%x", &watch, &arm, &want);
    if (n < 2 || !watch) return 0;
    for (int i = 0; i < 60000 && arm; i++) {
        uint32_t v = vm_read32(arm);
        if (n >= 3 ? (v == want) : (v != 0)) break;
        Sleep(1);
    }
    fprintf(stderr, "[GT6] arming page guard on 0x%08X ([0x%08X]=0x%08X)\n",
            watch, arm, vm_read32(arm));
    dump_hostmap();
    fflush(stderr);
    ppu_guard_page(watch);
    return 0;
}

/* The page guard reports a writer as a module RVA. Print the RVAs of the
 * runtime entry points a guest store can plausibly come through, so the nearest
 * one below it names the writer without a symbol server. RVAs move between
 * builds, so this has to come from the same run as the guard output. */
static void dump_hostmap(void)
{
    {
        char* mb = (char*)GetModuleHandleA(nullptr);
        struct { const char* n; void* p; } k[] = {
            { "vm_write32",     (void*)&vm_write32     },
            { "vm_read32",      (void*)&vm_read32      },
            { "ppu_stwcx32",    (void*)&ppu_stwcx32    },
            { "ps3_hle_call",   (void*)&ps3_hle_call   },
            { "ps3_indirect",   (void*)&ps3_indirect_call },
            { "ppu_guard_page", (void*)&ppu_guard_page },
            { "vm_write8",      (void*)&vm_write8      },
            { "vm_write16",     (void*)&vm_write16     },
            { "vm_write64",     (void*)&vm_write64     },
            { "vm_read64",      (void*)&vm_read64      },
            { "ppu_register_fn",(void*)&ppu_register_function },
        };
        for (auto& e : k)
            fprintf(stderr, "[hostmap] %-14s rva=0x%llX\n", e.n,
                    (unsigned long long)((char*)e.p - mb));
    }
    fflush(stderr);
}

static DWORD WINAPI main_stack_dump(LPVOID secs)
{
  for (;;) {
    Sleep((DWORD)(intptr_t)secs * 1000);

    /* Where is the main thread actually executing? ctx->lr only names the last
     * `bl` the lifted code took, and a function reached by a tail branch, or
     * looping without calling anything, never updates it. Suspending the thread
     * and mapping its RIP back through the function table names the guest
     * function it is *in*. */
    uint32_t live = 0;
    char hoststack[1400]; hoststack[0] = 0;
    if (g_main_thread) {
        CONTEXT hc; hc.ContextFlags = CONTEXT_FULL;
        if (SuspendThread(g_main_thread) != (DWORD)-1) {
            if (GetThreadContext(g_main_thread, &hc)) {
                live = ppu_prof_resolve_host((void*)hc.Rip);
                g_last_rip = (uintptr_t)hc.Rip;

                /* Walk the host stack with the Win64 unwinder and map each
                 * frame back to its guest function. A frame that resolves to
                 * func_00000000 is runtime/library code, and its position in
                 * the chain says which lifted function called into it. */
                int p = 0;
                for (int f = 0; f < 24 && hc.Rip && p < 1250; f++) {
                    uint32_t g = ppu_prof_resolve_host((void*)hc.Rip);
                    p += snprintf(hoststack + p, sizeof(hoststack) - p,
                                  g ? "  func_%08X" : "  <host:%08X>",
                                  g ? g : (unsigned)(hc.Rip & 0xFFFFFFFF));
                    DWORD64 imgBase = 0;
                    PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(hc.Rip, &imgBase, nullptr);
                    if (!rf) break;                 /* leaf / no unwind data */
                    PVOID hd = nullptr; DWORD64 est = 0;
                    RtlVirtualUnwind(UNW_FLAG_NHANDLER, imgBase, hc.Rip, rf,
                                     &hc, &hd, &est, nullptr);
                }
            }
            ResumeThread(g_main_thread);
        }
    }

    uint32_t sp = (uint32_t)g_main_ctx.gpr[1];
    fprintf(stderr, "[mainstack] in=func_%08X sp=0x%08X lr=0x%08X ctr=0x%08X r3=0x%08X r31=0x%08X\n",
            live, sp, (uint32_t)g_main_ctx.lr, (uint32_t)g_main_ctx.ctr,
            (uint32_t)g_main_ctx.gpr[3], (uint32_t)g_main_ctx.gpr[31]);
    fprintf(stderr, "[mainstack] in_hle=%s rip=%p\n",
            g_hle_inflight[0] ? g_hle_inflight[0] : "-", (void*)g_last_rip);
    {
        static int once = 0;
        if (!once++)
            fprintf(stderr, "[hostmap] stwcx32=%p indirect=%p hle_call=%p "
                            "read32=%p write32=%p\n",
                    (void*)&ppu_stwcx32, (void*)&ps3_indirect_call,
                    (void*)&ps3_hle_call, (void*)&vm_read32, (void*)&vm_write32);
    }
    fprintf(stderr, "[mainregs]");
    for (int r = 0; r < 32; r++)
        fprintf(stderr, " r%d=%08X", r, (uint32_t)g_main_ctx.gpr[r]);
    fprintf(stderr, "\n[mainregs] [r9]=%08X [r26]=%08X\n",
            vm_read32((uint32_t)g_main_ctx.gpr[9]),
            vm_read32((uint32_t)g_main_ctx.gpr[26]));

    /* GT6_PEEK=addr[,addr...]: eight guest words at each address, then eight
     * more at whatever the first word points to. One level of indirection is
     * enough to read a pointer slot and the object behind it in one go. */
    if (const char* peek = getenv("GT6_PEEK")) {
        char buf[512];
        strncpy(buf, peek, sizeof buf - 1); buf[sizeof buf - 1] = 0;
        for (char* tok = strtok(buf, ","); tok; tok = strtok(nullptr, ",")) {
            uint32_t a = (uint32_t)strtoul(tok, nullptr, 0);
            for (int level = 0; level < 2 && a; level++) {
                fprintf(stderr, "[peek] %08X:", a);
                for (int k = 0; k < 8; k++)
                    fprintf(stderr, " %08X", vm_read32(a + (uint32_t)k * 4));
                /* The same words straight out of the mapping, bypassing
                 * vm_read32 and its instrumentation. If these two lines
                 * disagree, the accessor is lying — and the guest reads the
                 * same lie. */
                fprintf(stderr, "\n[peek] %08X raw:", a);
                for (int k = 0; k < 8; k++) {
                    uint32_t w;
                    memcpy(&w, vm_base + a + (uint32_t)k * 4, 4);
                    fprintf(stderr, " %08X", gt6_bswap32(w));
                }
                fputc('\n', stderr);
                a = vm_read32(a);
            }
        }
    }
    fprintf(stderr, "[hostchain]%s\n", hoststack);

    uint32_t last = 0;
    int shown = 0;
    for (int i = 0; i < 2048 && shown < 10; i++) {
        uint32_t w = vm_read32(sp + (uint32_t)i * 4);
        if (w < GT6_CODE_LO || w >= GT6_CODE_HI || w == last) continue;
        uint32_t f = enclosing_func(w);
        if (!f || w - f == 0 || w - f >= 0x4000) continue;   /* not a return site */
        fprintf(stderr, "   func_%08X+0x%-5X\n", f, w - f);
        last = w;
        shown++;
    }
    fflush(stderr);
  }
}

/* GT6_THREADSTACK=<seconds>[:tid,tid...]: the GT6_MAINSTACK view (host chain
 * plus guest return sites) for spawned PPU threads, every running one or only
 * the listed tids. GT6_THREADS names a blocked thread's last HLE call; this
 * names the guest functions that led to it.
 *
 * While the thread is suspended this only unwinds and reads its guest stack
 * through vm_base directly (vm_read32 is instrumented), bounded to the
 * thread's own stack; printing waits until it runs again. */
static DWORD WINAPI thread_stack_dump(LPVOID spec_arg)
{
    const char* spec = (const char*)spec_arg;
    int secs = atoi(spec);
    if (secs < 1) secs = 1;
    bool only[PPU_THREAD_MAX] = {};
    bool all = true;
    if (const char* list = strchr(spec, ':')) {
        all = false;
        for (const char* p = list + 1; *p;) {
            char* end;
            long tid = strtol(p, &end, 0);
            if (end == p) break;
            if (tid >= 0 && tid < PPU_THREAD_MAX) only[tid] = true;
            p = (*end == ',') ? end + 1 : end;
        }
    }

    for (;;) {
        Sleep((DWORD)secs * 1000);
        for (int i = 0; i < PPU_THREAD_MAX; i++) {
            ppu_thread_info* t = &g_ppu_threads[i];
            if ((t->state != PPU_THREAD_STATE_RUNNING &&
                 t->state != PPU_THREAD_STATE_DETACHED) || !t->host_thread)
                continue;
            if (!all && !only[i]) continue;

            DWORD64 rips[32];
            int nrip = 0;
            uint32_t sites[12], funcs[12];
            int nsite = 0;

            if (SuspendThread(t->host_thread) == (DWORD)-1) continue;
            CONTEXT hc; hc.ContextFlags = CONTEXT_FULL;
            if (GetThreadContext(t->host_thread, &hc)) {
                while (nrip < 32 && hc.Rip) {
                    rips[nrip++] = hc.Rip;
                    DWORD64 img = 0;
                    PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(hc.Rip, &img, nullptr);
                    if (!rf) break;
                    PVOID hd = nullptr; DWORD64 est = 0;
                    RtlVirtualUnwind(UNW_FLAG_NHANDLER, img, hc.Rip, rf, &hc, &hd, &est, nullptr);
                }
            }
            const uint32_t sp = (uint32_t)t->ctx.gpr[1];
            const uint32_t scan = sp & ~3u;
            const uint32_t stack_end = t->stack_addr + t->stack_size;
            uint32_t last = 0;
            for (uint32_t a = scan; a >= t->stack_addr && a + 4 <= stack_end &&
                                    a - scan < 0x2000 && nsite < 12; a += 4) {
                uint32_t w;
                memcpy(&w, vm_base + a, 4);
                w = gt6_bswap32(w);
                if (w < GT6_CODE_LO || w >= GT6_CODE_HI || w == last) continue;
                uint32_t f = enclosing_func(w);
                if (!f || w == f || w - f >= 0x4000) continue;   /* not a return site */
                sites[nsite] = w;
                funcs[nsite] = f;
                nsite++;
                last = w;
            }
            ResumeThread(t->host_thread);

            fprintf(stderr, "[tstack] tid=%d name=\"%s\" hle=%s sp=0x%08X lr=0x%08X r3=0x%08X\n",
                    i, t->name, (i < 64 && g_hle_inflight[i]) ? g_hle_inflight[i] : "-",
                    sp, (uint32_t)t->ctx.lr, (uint32_t)t->ctx.gpr[3]);
            fprintf(stderr, "[tstack]   host:");
            for (int k = 0; k < nrip; k++) {
                uint32_t g = ppu_prof_resolve_host((void*)rips[k]);
                if (g) fprintf(stderr, " func_%08X", g);
            }
            fprintf(stderr, "\n[tstack]   guest:");
            for (int k = 0; k < nsite; k++)
                fprintf(stderr, " func_%08X+0x%X", funcs[k], sites[k] - funcs[k]);
            fputc('\n', stderr);
        }
        fflush(stderr);
    }
}
#endif

#ifdef _WIN32
/* Commit guest pages on first touch, the way ps3recomp's own boot harness
 * does. A title with its own main() does not get that for free, and any guest
 * access to a page nothing had explicitly committed kills the process instead
 * of just working. Commits are logged -- a page the guest touches that nothing
 * allocated is still worth knowing about; this makes it survivable, not
 * invisible. GT6_NO_FAULT_COMMIT=1 lets the fault stand. */
static LONG CALLBACK fault_commit(EXCEPTION_POINTERS* ep)
{
    const EXCEPTION_RECORD* er = ep->ExceptionRecord;
    if (er->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || er->NumberParameters < 2)
        return EXCEPTION_CONTINUE_SEARCH;
    uintptr_t at = (uintptr_t)er->ExceptionInformation[1];
    if (!vm_base || at < (uintptr_t)vm_base || at >= (uintptr_t)vm_base + 0x100000000ull)
        return EXCEPTION_CONTINUE_SEARCH;
    void* page = (void*)(at & ~(uintptr_t)0xFFFF);
    if (!VirtualAlloc(page, 0x10000, MEM_COMMIT, PAGE_READWRITE))
        return EXCEPTION_CONTINUE_SEARCH;
    static LONG n = 0;
    if (InterlockedIncrement(&n) <= 24)
        fprintf(stderr, "[GT6] faulted in guest page 0x%08X (%s) -- committed\n",
                (uint32_t)((uintptr_t)page - (uintptr_t)vm_base),
                er->ExceptionInformation[0] == 1 ? "write" : "read");
    return EXCEPTION_CONTINUE_EXECUTION;
}

static LONG CALLBACK report_crash(EXCEPTION_POINTERS* ep)
{
    const EXCEPTION_RECORD* er = ep->ExceptionRecord;
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2) {
        const char* how = er->ExceptionInformation[0] == 0 ? "read"
                        : er->ExceptionInformation[0] == 1 ? "write" : "execute";
        uintptr_t at = (uintptr_t)er->ExceptionInformation[1];
        fprintf(stderr, "\n[GT6] ACCESS VIOLATION: %s at host 0x%llX", how,
                (unsigned long long)at);
        if (vm_base && at >= (uintptr_t)vm_base && at < (uintptr_t)vm_base + 0x100000000ull)
            fprintf(stderr, " = GUEST 0x%08X", (uint32_t)(at - (uintptr_t)vm_base));
        fprintf(stderr, " (thread %lu)\n", GetCurrentThreadId());
    }
    {
        const DWORD host_tid = GetCurrentThreadId();
        uint32_t guest_fn = ppu_prof_resolve_host(er->ExceptionAddress);
        char* image_base = (char*)GetModuleHandleA(nullptr);
        fprintf(stderr, "[GT6] thread=%lu rip=%p rva=0x%llX guest_fn=0x%08X\n",
                (unsigned long)host_tid, er->ExceptionAddress,
                (unsigned long long)((char*)er->ExceptionAddress - image_base),
                guest_fn);
        int found = 0;
        for (int i = 0; i < PPU_THREAD_MAX; i++) {
            const ppu_thread_info* t = &g_ppu_threads[i];
            if (t->state == PPU_THREAD_STATE_FREE || t->host_tid != host_tid)
                continue;
            found = 1;
            fprintf(stderr,
                    "[GT6] crash is PPU tid=%d name=\"%s\" entry=0x%08llX "
                    "prof_pc=0x%08X hle=%s\n",
                    i, t->name, (unsigned long long)t->entry_addr, t->prof_pc,
                    (i < 64 && g_hle_inflight[i]) ? g_hle_inflight[i] : "-");
        }
        {
            void* frames[24];
            USHORT nf = RtlCaptureStackBackTrace(0, 24, frames, nullptr);
            fprintf(stderr, "[GT6] host stack:");
            for (USHORT f = 0; f < nf; f++)
                fprintf(stderr, " %llX",
                        (unsigned long long)((char*)frames[f] - image_base));
            fputc('\n', stderr);
            if (ep->ContextRecord) {
                uint64_t* sp = (uint64_t*)ep->ContextRecord->Rsp;
                fprintf(stderr, "[GT6] rsp=%p scan:",
                        (void*)ep->ContextRecord->Rsp);
                for (int i = 0; i < 64 && sp; i++) {
                    uint64_t w = sp[i];
                    if (w >= (uint64_t)image_base &&
                        w < (uint64_t)image_base + 0x10000000ull)
                        fprintf(stderr, " %llX",
                                (unsigned long long)(w - (uint64_t)image_base));
                }
                fputc('\n', stderr);
            }
        }
        if (!found) {
            fprintf(stderr, "[GT6] crash is NOT a PPU thread (present/SPU/host)\n");
            for (int i = 0; i < PPU_THREAD_MAX; i++) {
                const ppu_thread_info* t = &g_ppu_threads[i];
                if (t->state == PPU_THREAD_STATE_FREE) continue;
                fprintf(stderr, "[GT6]   ppu tid=%d %-9s entry=0x%08llX "
                        "prof_pc=0x%08X hle=%s\n", i,
                        t->state == PPU_THREAD_STATE_RUNNING ? "RUNNING" : "OTHER",
                        (unsigned long long)t->entry_addr, t->prof_pc,
                        (i < 64 && g_hle_inflight[i]) ? g_hle_inflight[i] : "-");
            }
        }
    }
    fprintf(stderr, "[GT6]   r1(SP)=0x%08X r2(TOC)=0x%08X r3=0x%08X LR=0x%08X CTR=0x%08X\n",
            (uint32_t)g_main_ctx.gpr[1], (uint32_t)g_main_ctx.gpr[2],
            (uint32_t)g_main_ctx.gpr[3], (uint32_t)g_main_ctx.lr,
            (uint32_t)g_main_ctx.ctr);
    fflush(stderr);
    fflush(stdout);
    /* Diagnostic containment: a fault in one guest worker (GT6's SPU event
     * handler) currently takes the whole process down. Keep the window and the
     * remaining PPU threads alive so the next stage is observable. Off by
     * default; the real fix must remove the fault. */
    if (getenv("GT6_CRASH_THREAD_EXIT")) {
        fprintf(stderr, "[GT6] GT6_CRASH_THREAD_EXIT: ending only this host thread\n");
        fflush(stderr);
        fflush(stdout);
        ExitThread(0xDEADBEEFu);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

static void setup_argv(const char* argv0)
{
    /* PS3 _start ABI: r3 = argc, r4 = argv, r5 = envp. A PS3 title derives its
     * content directory from argv[0], so passing none leaves it with no data
     * path at all. /app_home is the prefix ppu_fs.cpp strips before appending
     * the rest to the VFS root. */
    vm_commit(GT6_ARGV_BASE, 0x10000u);
    memset(vm_base + GT6_ARGV_BASE, 0, 0x10000u);

    /* argv is an array of 64-bit pointers, not 32-bit.
     *
     * The guest CRT's first act (func_00010368) is
     *
     *     r10 = argv + 4;  r28 = argv;
     *     do { r0 = [r10]; [r28] = r0; r10 += 8; r28 += 4; } while (++i < argc);
     *
     * -- read at stride 8, write at stride 4, i.e. compact an array of 64-bit
     * pointers into 32-bit ones by keeping each low half. It does the same to
     * envp immediately after. Writing 32-bit entries here made it read every
     * other slot: argv[0] came out as our argv[1] and the rest as NULL, so the
     * title had never seen a single argument -- including its own path. */
    uint32_t str_ea = GT6_ARGV_BASE + 0x100;
    strcpy((char*)(vm_base + str_ea), argv0);
    vm_write64(GT6_ARGV_BASE + 0, str_ea);   /* argv[0] */

    /* GT6 is configured by its command line, and it is not optional.
     *
     * func_00013C98(name, buf, len) fetches a setting, and it is a plain argv
     * scan: strlen(name), then for each argv[i] check argv[i][strlen(name)]
     * == '=', i.e. tokens of the form name=value. Its first act is
     *
     *     if (argc <= 1) return 0;
     *
     * so with only argv[0] every setting comes back missing. The filesystem
     * setup (func_00014B58) asks for `boot_from` first and returns immediately
     * when it is absent -- which is why no file device is ever constructed, why
     * PDIPFS is never mounted, and why the application script cannot be found.
     *
     * The accepted values sit next to the key in .rodata:
     *     0x00E98350 "boot_from"   0x00E98360 "bdvd"
     *                              0x00E98368 "gamedata"
     *                              0x00E98378 "hddgame"
     * and the path it builds from there is "/dev_bdvd/PS3_GAME/USRDIR" + "/" +
     * "PDIPFS", which is exactly what cellFs serves. GT6_ARGS overrides the
     * whole list (space-separated) for experimenting with the other two. */
    const char* extra = getenv("GT6_ARGS");
    /* GT6 opens the absolute path /dev_bdvd/PS3_GAME/USRDIR/GT.VOL directly
     * (the string is in EMAIN.elf), so no boot_from token is required. Keep
     * argv to just argv[0] unless the caller overrides it. */
    if (!extra) extra = "";

    char args[512];
    strncpy(args, extra, sizeof args - 1);
    args[sizeof args - 1] = '\0';

    uint32_t argc_out = 1;
    uint32_t next_str = str_ea + 0x80;
    for (char* tok = strtok(args, " \t"); tok && argc_out < 30;
         tok = strtok(nullptr, " \t")) {
        strcpy((char*)(vm_base + next_str), tok);
        vm_write64(GT6_ARGV_BASE + argc_out * 8, next_str);
        next_str += (uint32_t)strlen(tok) + 1;
        next_str = (next_str + 15) & ~15u;
        argc_out++;
    }
    vm_write64(GT6_ARGV_BASE + argc_out * 8, 0);   /* argv[argc] = NULL */

    uint32_t envp_ea = GT6_ARGV_BASE + 0x600;
    vm_write64(envp_ea, 0);                   /* envp[0] = NULL, also 64-bit */

    g_main_ctx.gpr[3] = argc_out;
    g_main_ctx.gpr[4] = GT6_ARGV_BASE;
    g_main_ctx.gpr[5] = envp_ea;
    printf("[GT6] argv[0] = \"%s\" (argc=%u", argv0, argc_out);
    for (uint32_t i = 1; i < argc_out; i++)
        printf(", \"%s\"", (const char*)(vm_base + vm_read32(GT6_ARGV_BASE + i * 8)));
    printf(")\n");
}

#ifdef _WIN32
/* Double-clicking gt6\build\gt6.exe leaves the process CWD at gt6\build, so
 * every relative game path (work/bin/EMAIN.elf, the VFS root, work/gt6_hdd0)
 * misses. Walk up from the executable until a directory contains
 * work/bin/EMAIN.elf, and use that as the project root. */
static void gt6_set_project_cwd(void)
{
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    for (char* p = path + n; p > path; --p)
        if (*p == '\\' || *p == '/') { *p = 0; break; }
    for (int up = 0; up < 5; ++up) {
        char probe[MAX_PATH], cwd[MAX_PATH];
        snprintf(probe, sizeof probe, "%s\\work\\bin\\EMAIN.elf", path);
        if (GetFileAttributesA(probe) != INVALID_FILE_ATTRIBUTES &&
            GetCurrentDirectoryA(MAX_PATH, cwd)) {
            SetCurrentDirectoryA(path);
            printf("[GT6] project root: %s\n", path);
            return;
        }
        char* slash = strrchr(path, '\\');
        if (!slash) slash = strrchr(path, '/');
        if (!slash) return;
        *slash = 0;
    }
}
#endif

int main(int argc, char* argv[])
{
#ifdef _WIN32
    gt6_set_project_cwd();
    /* GT6's audio/event pump legitimately calls the same handler thousands of
     * times while it waits for SPU work. The runtime's default 2000-call
     * stuck guard aborts the process before the first flips; raise it for this
     * title unless the caller chose a stricter value. */
    if (!getenv("PPU_STUCKMAX")) _putenv_s("PPU_STUCKMAX", "1000000");
    /* The D3D12 backend now presents the guest draw stream. Do not copy guest
     * display buffer 0 over the backbuffer by default: that would hide a real
     * frame. GT6_GUEST_FB_FORCE=1 restores the old diagnostic fallback. */
    if (getenv("GT6_GUEST_FB_FORCE") && !getenv("GCM_GUEST_FB"))
        _putenv_s("GCM_GUEST_FB", "0,1280,720,6144");
    /* Double-click runs are quiet: the runtime logs thousands of lines on the
     * console once the SPU job chains start. Keep them in work/gt6.log unless
     * the caller asked for verbose output or an explicit console. */
    if (!getenv("PS3_VERBOSE") && !getenv("GT6_CONSOLE")) {
        if (freopen("work/gt6.log", "w", stdout))
            freopen("work/gt6.log", "a", stderr);
    }
#endif
    /* Buffer both streams. Unbuffered stdio issues a write per conversion, so
     * with several guest threads logging at once lines interleave mid-token and
     * a message that IS in the log reads as absent to grep. The crash filter
     * flushes, so a fault still shows the tail. */
    static char out_buf[1 << 16], err_buf[1 << 16];
    setvbuf(stdout, out_buf, _IOFBF, sizeof out_buf);
    setvbuf(stderr, err_buf, _IOFBF, sizeof err_buf);

    printf("=== Gran Turismo 6 Recompiled ===\n");
    printf("Built with ps3recomp | %llu lifted functions\n\n",
           (unsigned long long)function_table_count);

#ifdef _WIN32
    ps3_install_guest_ptr_trap();
    if (!getenv("GT6_NO_FAULT_COMMIT"))
        AddVectoredExceptionHandler(1, fault_commit);
    SetUnhandledExceptionFilter(report_crash);
#endif

    /* Move the HLE-visible GCM window (labels, control register, and the 16 KB
     * of offset tables) off this title's heap. BCUS98296 maps 174 MB at
     * 0x20000000 -- the runtime's default base -- and publishing the offset
     * tables there overwrote the CRT allocator's size-class pool, which wedged
     * the main thread in a livelock for the whole boot. 0x03000000 is free
     * here, and main() commits it below. Must be set before any guest code. */
    ppu_hle_inject_base = GT6_GCM_CTRL_BASE;

    if (int32_t rc = vm_init()) {
        fprintf(stderr, "[GT6] ERROR: VM init failed (0x%08X)\n", (unsigned)rc);
        return EXIT_FAILURE;
    }
    printf("[GT6] VM initialised (base=%p)\n", (void*)vm_base);

    vm_commit(0, 0x10000);                                   /* null-page guard  */
    vm_commit(GT6_GCM_CTRL_BASE, GT6_GCM_CTRL_SIZE);
    memset(vm_base + GT6_GCM_CTRL_BASE, 0, GT6_GCM_CTRL_SIZE);
    vm_commit(GT6_LOCAL_MEM_BASE, GT6_LOCAL_MEM_SIZE);     /* RSX local memory */
    printf("[GT6] GCM control page + %u MB RSX local memory committed\n",
           GT6_LOCAL_MEM_SIZE / (1024 * 1024));

    /* This dump is a disc title (PARAM.SFO CATEGORY=DG): the executable and
     * GT.VOL live under PS3_GAME/USRDIR. Keep the game directory and its
     * USRDIR separate so absolute /dev_bdvd paths and unqualified relative
     * opens (GT.VOL) both resolve. */
    {
        const char* vfs = getenv("PS3_VFS_ROOT");
        if (!vfs || !*vfs) vfs = GT6_USRDIR;
        char vfs_abs[512];
        gt6_abs_path(vfs_abs, sizeof vfs_abs, vfs);
        cellfs_set_root_path(vfs_abs);
        /* sys_fs strips /dev_bdvd/ and appends to its own root. Point it at
         * the directory containing PS3_GAME, not at USRDIR. */
        {
            static char root_for_runtime[512];
            gt6_abs_path(root_for_runtime, sizeof root_for_runtime, GT6_GAME_ROOT);
            snprintf(g_sys_fs_root, sizeof g_sys_fs_root, "%s", root_for_runtime);
            ppu_vfs_root = root_for_runtime;   /* ppu_fs/cellGame mount root */
        }
        gt6_add_mapping("/dev_bdvd/PS3_GAME/",       GT6_GAME_DIR);
        gt6_add_mapping("/dev_bdvd/",                GT6_GAME_ROOT);
        gt6_add_mapping("/dev_hdd0/game/BCUS98296/", "work/gt6_hdd0/game/BCUS98296");
        gt6_add_mapping("/app_home/",                "work/gt6_app_home");
        gt6_add_mapping("/dev_hdd0/",                "work/gt6_hdd0");
        gt6_add_mapping("/dev_hdd1/",                "work/gt6_hdd1");
        gt6_add_mapping("/dev_usb000/",              "work/gt6_usb");
        /* Update overlays, once a PDIPFS dump is present. */
        gt6_add_mapping("PDIPFS/",                   "work/gt6_pdipfs");

        /* ppu_fs.cpp and cellFs.c both implement /dev_hdd0, but ppu_fs strips
         * the mount and appends to ppu_vfs_root while cellFs uses its mapping
         * table. Point both at work/gt6_hdd0 so a temp file created through one
         * is visible to rename/stat through the other. */
        {
            static char hdd0_abs[512], hdd1_abs[512];
            gt6_abs_path(hdd0_abs, sizeof hdd0_abs, "work/gt6_hdd0");
            gt6_abs_path(hdd1_abs, sizeof hdd1_abs, "work/gt6_hdd1");
            _putenv_s("PS3_HDD0_ROOT", hdd0_abs);
            _putenv_s("PS3_HDD1_ROOT", hdd1_abs);
        }
        printf("[GT6] cellFs root=\"%s\" (disc -> %s/)\n", vfs_abs,
               GT6_GAME_DIR);

        /* Give cellGame the real ids. Without this the HLE answers every
         * cellGame/cellDiscGame query with its built-in fallback, and this
         * title's boot was being told its id is "BLES00000" when PARAM.SFO
         * says BCUS98296 -- which matters the moment anything builds a path
         * from it (/dev_hdd0/game/<id>/...). */
        {
            cellGame_init_from_paramsfo(GT6_GAME_DIR "/PARAM.SFO");
        }
    }

    lv2_register_all_syscalls(&g_lv2_syscalls);

    const char* elf_path = argc > 1 ? argv[1] : "work/bin/EMAIN.elf";
    printf("[GT6] Loading ELF: %s\n", elf_path);
    uint32_t entry_opd = ppu_load_elf(elf_path);
    if (!entry_opd) {
        fprintf(stderr, "[GT6] ERROR: failed to load %s\n", elf_path);
        vm_shutdown();
        return EXIT_FAILURE;
    }

    ppu_hle_register_all();
    gt6_hle_overrides();
    ppu_sysprx_register();
    ppu_fs_register();
    printf("[HLE] ps3recomp NID registry: %u handlers\n", ps3_hle_count());

    ppu_recomp_register();
    ppu_install_thread_trampoline();
    gt6_spu_register_all();   /* after the ELF load: fingerprints the loaded image */
    gt6_spu_register_pm_clean();  /* raw WWS PM at 0x013FFE00 (image id 5) */
    gt6_spu_register_jobs();      /* SPURS job binaries captured from the running title */

    /* Give the main thread an actual stack. ppu_run reserves the entry ABI
     * frame and argv strings below this top. */
    {
        const uint32_t stack_size = GT6_MAIN_STACK_SIZE;
        const uint32_t stack_base = GT6_MAIN_STACK_BASE;
        vm_commit(stack_base, stack_size);
        memset(vm_base + stack_base, 0, stack_size);
        uint32_t sp = (stack_base + stack_size - 0x200) & ~0xFu;
        vm_write64(sp, 0);
        g_ppu_main_stack_addr = stack_base;
        g_ppu_main_stack_size = stack_size;
        printf("[GT6] main stack 0x%08X..0x%08X, top=0x%08X\n",
               stack_base, stack_base + stack_size, sp);
    }
    /* ps3recomp's ppu_run builds the PS3 _start ABI from PS3_BOOT_PATH and
     * PS3_ARGV. The title's disc/hdd branch keys off the /dev_bdvd prefix. */
    {
        const char* argv0 = getenv("PS3_ARGV0");
        if (!argv0 || !*argv0) argv0 = "/dev_bdvd/PS3_GAME/USRDIR/EMAIN.SELF";
        _putenv_s("PS3_BOOT_PATH", argv0);
        if (const char* extra = getenv("GT6_ARGS")) {
            /* GT6_ARGS is space-separated; ppu_run wants semicolon-separated. */
            static char buf[1024];
            snprintf(buf, sizeof buf, "%s", extra);
            for (char* p = buf; *p; p++) if (*p == ' ' || *p == '\t') *p = ';';
            _putenv_s("PS3_ARGV", buf);
        }
    }

#ifdef _WIN32
    if (getenv("GT6_HOSTMAP")) dump_hostmap();

    if (const char* secs = getenv("GT6_MAINSTACK")) {
        DuplicateHandle(GetCurrentProcess(), GetCurrentThread(),
                        GetCurrentProcess(), &g_main_thread,
                        THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, 0);
        CreateThread(nullptr, 0, main_stack_dump,
                     (LPVOID)(intptr_t)atoi(secs), 0, nullptr);
    }
    if (const char* spec = getenv("GT6_THREADSTACK"))
        CreateThread(nullptr, 0, thread_stack_dump, (LPVOID)spec, 0, nullptr);
#endif

#ifdef _WIN32
    if (char* g = getenv("GT6_GUARD"))
        CreateThread(nullptr, 0, guard_arm, g, 0, nullptr);
#endif

    /* HLE -> guest callbacks (cellSaveData funcStat/funcFile, sysutil, trophy) all go
     * through g_ps3_guest_caller. Without it every such call fails with
     * ERR_FAILURE before the game's callback is even entered. */
    g_ps3_guest_caller = gt6_guest_caller;

    gt6_start_present_thread();

    const uint32_t stack_top = GT6_MAIN_STACK_BASE + GT6_MAIN_STACK_SIZE - 0x200;
    printf("[GT6] Executing entry OPD 0x%08X (stack top 0x%08X)...\n\n",
           entry_opd, stack_top);
    fflush(stdout);

    int rc = ppu_run(entry_opd, stack_top);

    printf("\n[GT6] ppu_run returned %d%s\n", rc,
           g_sys_process_exit_called ? " (guest called sys_process_exit)" : "");

    vm_shutdown();
    return g_sys_process_exit_called ? (int)g_sys_process_exit_code : rc;
}
