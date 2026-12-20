# pyooz
Python bindings to the ooz decompressor. Supports at least x64 and ARM64 thanks to SIMDe.

## CPython 3.15 fork

Clone with `--recurse-submodules`. Build with `uv build --wheel --python 3.15.3`
or `uv build --wheel --python 3.15.3t` in a clean checkout. Regular CPython
uses the existing stable ABI. Free-threaded builds use the interpreter's own ABI.
Use `python -Werror tests/test_ooz.py` with the installed wheel. The extension
releases the GIL around the native decoder; callers must supply valid compressed
blocks and accurate decoded sizes. The decoder isn't a sandbox for untrusted data.

On Linux, `bash tests/sanitize.sh` runs concurrent native tests under GCC's
thread, address/leak and undefined-behavior sanitizers. Supply optional file
stems to compare additional local `.ooz` blocks to known `.bin` outputs.
CI builds artifacts only; it does not publish to PyPI.
