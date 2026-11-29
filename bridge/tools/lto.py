"""PlatformIO post script (platformio.ini: extra_scripts = post:tools/lto.py).

Link-time optimisation for the bridge's own sources (src/, compiled with
-flto=auto through build_src_flags): about 4 kB less flash. The framework's
link flags carry -fno-lto, which would hand the LTO objects to the linker
without the plugin; it is taken out and -flto=auto put in. The framework's
precompiled libraries are plain objects and link as before.
"""
Import("env")  # noqa: F821  (provided by PlatformIO)

flags = [f for f in env["LINKFLAGS"] if f != "-fno-lto"]  # noqa: F821
env.Replace(LINKFLAGS=flags + ["-flto=auto"])  # noqa: F821
