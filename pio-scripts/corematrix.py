Import("env")

# Match IDF's C61 ISA for the linker driver as well as the compiler.
# Otherwise GCC selects a libm built for hardware floating point.
env.Append(LINKFLAGS=["-march=rv32imac_zicsr_zifencei", "-mabi=ilp32"])
