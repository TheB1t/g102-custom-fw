#!/usr/bin/env python3
# Copyright (c) 2026 TheB1t
# SPDX-License-Identifier: MIT

# Builds a plugin from plugin.c or plugin.wasm: WASM, then C with checks from w2c2, then
# native code for the slot in firmware/link.ld.

import argparse
import os
import re
import struct
import subprocess
import sys
import zlib
from glob import glob
from os.path import abspath, dirname, exists, expanduser, isfile, join

ROOT = dirname(dirname(abspath(__file__)))
WORK = join(ROOT, ".pio", "plugin")
W2C2 = join(ROOT, "w2c2", "w2c2")

MAGIC = b"PLUG"
MEMORY = 512            # bytes of WASM memory, with the stack of the plugin
STACK = 128
LOOPS = 1000            # passes of all loops in one tick
NATIVE_STACK = 2048

LINKER_SCRIPT = """
MEMORY
{
    rom (rx)  : ORIGIN = %s, LENGTH = %s
    ram (rwx) : ORIGIN = %s, LENGTH = %s
}
SECTIONS
{
    .text : { KEEP(*(.header)) *(.text*) *(.rodata*) *(.data*) . = ALIGN(4); } > rom
    .bss (NOLOAD) : { *(.bss*) *(COMMON) } > ram
}
"""

WRAPPER = """
#include <stdint.h>
#include <string.h>

#define W2C2_RUNTIME_CHECKS 1
#include "w2c2_base.h"

static uint32_t loops_left;

// w2c2 puts this macro at the start of every loop.
#undef W2C2_LOOP_START
#define W2C2_LOOP_START { if (loops_left-- == 0) trap(trapUnreachable); }

// Static memory in place of the heap.
static wasmMemory     memory;
static uint8_t        memory_data[%(memory)d] __attribute__((aligned(8)));
static wasmTableEntry table_data[8];

static wasmMemory* allocate_memory(void) {
    memory.data = memory_data;
    memory.size = sizeof(memory_data);
    return &memory;
}

static void allocate_table(wasmTable* table, uint32_t size) {
    if (size > sizeof(table_data) / sizeof(table_data[0]))
        trap(trapAllocationFailed);
    table->data = table_data;
    table->size = table->maxSize = size;
}

#define wasmMemoryAllocate(pages, max_pages, shared) allocate_memory()
#define wasmMemoryGrow(memory, delta) UINT32_MAX
#define wasmMemoryFree(memory)
#define wasmTableAllocate(table, size, max_size) allocate_table(table, size)
#define wasmTableFree(table)
#define calloc(count, size) NULL
#define free(pointer)

#include "plugin_wasm.c"

typedef void (*function_t)(void);

static const function_t*   api;
static function_t          trap_function;
static uintptr_t           stack_limit;
static %(prefix)sInstance  instance;

void trap(Trap reason) {
    (void)reason;
    trap_function();
    __builtin_unreachable();
}

// GCC calls it at the start of every function.
__attribute__((no_instrument_function))
void __cyg_profile_func_enter(void* function, void* caller) {
    (void)function;
    (void)caller;
    if ((uintptr_t)__builtin_frame_address(0) < stack_limit)
        trap(trapUnreachable);
}

__attribute__((no_instrument_function))
void __cyg_profile_func_exit(void* function, void* caller) {
    (void)function;
    (void)caller;
}

%(imports)s
__attribute__((no_instrument_function))
static void begin(void) {
    loops_left  = %(loops)d;
    stack_limit = (uintptr_t)__builtin_frame_address(0) - %(stack)d;
}

__attribute__((no_instrument_function))
static void init(const function_t* functions, function_t trap_) {
    api           = functions;
    trap_function = trap_;
    begin();
    memset(memory_data, 0, sizeof(memory_data));
    memset(&instance, 0, sizeof(instance));
    %(prefix)sInstantiate(&instance, NULL);
}

__attribute__((no_instrument_function))
static void tick(void) {
    begin();
    %(tick)s(&instance.common);
}

// See Header in firmware/src/services/plugin.hpp.
__attribute__((section(".header"), used))
static const struct {
    uint32_t magic, api_count, size, crc;
    void     (*init)(const function_t*, function_t);
    void     (*tick)(void);
} header = { 0, %(api_count)d, 0, 0, init, tick };
"""


def run(*args):
    if subprocess.run(args).returncode != 0:
        sys.exit("build_plugin: %s failed" % args[0])


def read(*path):
    with open(join(*path)) as file:
        return file.read()


def write(name, text):
    with open(join(WORK, name), "w") as file:
        file.write(text)


def find_gcc():
    core = os.environ.get("PLATFORMIO_CORE_DIR", expanduser("~/.platformio"))
    found = glob(join(core, "packages", "toolchain-gccarmnoneeabi*", "bin", "arm-none-eabi-gcc"))
    return sorted(found)[-1] if found else "arm-none-eabi-gcc"


def find_w2c2():
    tool = join(WORK, "w2c2", "w2c2")
    if not isfile(tool):
        if not exists(join(W2C2, "CMakeLists.txt")):
            sys.exit("build_plugin: run git submodule update --init")
        run("cmake", "-S", W2C2, "-B", dirname(tool), "-DCMAKE_BUILD_TYPE=Release")
        run("cmake", "--build", dirname(tool), "--target", "w2c2")
    return tool


def compile_wasm(source, output):
    run("clang", "--target=wasm32", "-Os", "-Wall", "-Wextra", "-nostdlib",
        "-Wl,--no-entry,--strip-all,--stack-first,-z,stack-size=%d" % STACK,
        "-I", join(ROOT, "plugins"), "-o", output, source)


# Functions that call the firmware through its table.
def make_imports(header):
    api = re.findall(r"F\(\w+, +(\w+),", read(ROOT, "plugins", "mouse.h"))
    count = 0
    code = []
    for result, name, args in re.findall(r"^(\w+) (i5_mouse\d+_\w+)\((.*)\);", header, re.M):
        function = re.sub(r"^i5_mouse\d+_", "", name).replace("X5F", "_")
        if function not in api:
            sys.exit("build_plugin: the mouse has no function %s" % function)

        index = api.index(function)
        count = max(count, index + 1)
        types = args.split(",")[1:]
        code.append("%s %s(wasmModuleInstance* i%s) { return ((%s (*)(%s))api[%d])(%s); }\n" % (
            result, name, "".join(", %s a%d" % (type, n) for n, type in enumerate(types)),
            result, ", ".join(types) or "void", index,
            ", ".join("a%d" % n for n in range(len(types)))))
    return "".join(code), count


def make_wrapper():
    code = read(WORK, "plugin_wasm.c")
    header = read(WORK, "plugin_wasm.h")
    tick = re.search(r'\{\(wasmFunc\)(\w+),\{"tick",', code)
    if not tick:
        sys.exit("build_plugin: the plugin has no tick()")

    imports, api_count = make_imports(header)
    write("wrapper.c", WRAPPER % {
        "memory":    MEMORY,
        "loops":     LOOPS,
        "stack":     NATIVE_STACK,
        "prefix":    re.search(r"^void (\w+)Instantiate\(", header, re.M).group(1),
        "tick":      tick.group(1),
        "imports":   imports,
        "api_count": api_count,
    })


def compile_native(output):
    regions = dict(re.findall(r"^ +(plugin\w*) +\(\w+\) *: ORIGIN = (\w+, LENGTH = \w+)",
                              read(ROOT, "firmware", "link.ld"), re.M))
    slot = regions["plugin"].split(", LENGTH = ")
    ram = regions["plugin_ram"].split(", LENGTH = ")
    write("plugin.ld", LINKER_SCRIPT % (*slot, *ram))

    gcc = find_gcc()
    elf = join(WORK, "plugin.elf")
    run(gcc, "-mcpu=cortex-m0", "-mthumb", "-Os", "-flto", "-w",
        "-ffunction-sections", "-fdata-sections",
        "-finstrument-functions", "-finstrument-functions-exclude-file-list=w2c2_base.h",
        "-I", W2C2, "-I", WORK, join(WORK, "wrapper.c"),
        "-T", join(WORK, "plugin.ld"), "-nostartfiles", "-specs=nano.specs", "-Wl,--gc-sections",
        "-o", elf)
    run(gcc[:-3] + "objcopy", "-O", "binary", elf, output)


# Fills in the size and the checksum.
def finish(output):
    with open(output, "rb") as file:
        code = file.read()
    code = MAGIC + code[4:8] + struct.pack("<II", len(code), zlib.crc32(code[16:])) + code[16:]
    with open(output, "wb") as file:
        file.write(code)
    print("%s: %d bytes" % (output, len(code)))


def main():
    parser = argparse.ArgumentParser(description="Build a plugin for the mouse")
    parser.add_argument("source", help="plugin.c or plugin.wasm")
    parser.add_argument("-o", "--output", default=join(ROOT, ".pio", "plugin.bin"))
    args = parser.parse_args()

    os.makedirs(WORK, exist_ok=True)
    wasm = args.source
    if wasm.endswith(".c"):
        wasm = join(WORK, "plugin.wasm")
        compile_wasm(args.source, wasm)

    run(find_w2c2(), wasm, join(WORK, "plugin_wasm.c"))
    make_wrapper()
    compile_native(args.output)
    finish(args.output)


main()
