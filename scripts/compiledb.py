# Copyright (c) 2026 TheB1t
# SPDX-License-Identifier: MIT

Import("env")

# One database per env, otherwise the last env overwrites the others.
# .clangd maps source folders to these paths.
env.Replace(
    COMPILATIONDB_PATH="$PROJECT_DIR/.pio/compiledb/$PIOENV/compile_commands.json",
    COMPILATIONDB_INCLUDE_TOOLCHAIN=True,
)
