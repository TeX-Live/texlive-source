WebAssembly "shim" to compile luatex and luahbtex with wasi-sdk
and wasmtime with target=wasm32-wasip1.

Since wasi_libc is not POSIX,
to avoid modifying either the source code or the
autotools files, a library,
libwasi_compat.a, containing the replacements is precompiled.

This has some limitations: in particular, it is not possible to start external processes or use sockets (neither in TeX nor in Lua).

The bash script do-wasi-build.txt is an example of how to compile wasm executables, assuming build=x86_64-linux-gnu;
the do-wasi-lualatex-ini.txt and do-wasi-lualatex.txt scripts demonstrate how to compile tex source.



The wasmtime project also features an AOT compiler, for example:

###
outfile="$(basename "$1" .wasm).cwasm"

/media/storage/opt/wasi/wasmtime-v50.0.1-x86_64-linux/wasmtime compile \
-C compiler=cranelift \
-O opt-level=2 \
-O memory-reservation=4294967296 -O memory-guard-size=4294967296 \
-O pooling-allocator=y \
-o ${outfile} "$1"
###


transcompile luahbtex.wasm -> luahbtex.cwasm .


The project should still be considered experimental.

References:
https://github.com/WebAssembly/wasi-sdk
https://github.com/bytecodealliance/wasmtime
