import os
import subprocess

# from SCons import Environment
import SCons.Environment

vars = Variables()
vars.Add("com_port", "Com port for upload", "COM5")

# subprocess.run(["avr-cpp", "hello"])


env = Environment(
    variables=vars,
    tools=["cc", "link"],
    # CC = File('../avr8-gnu-toolchain/bin/avr-gcc'), # 'avr-gcc',
    CC="avr-gcc",
    LINK="avr-gcc",
    OBJ_COPY="avr-objcopy",
    OBJSUFFIX=".o",
    PROGSUFFIX=".hex",
    AVRDUDE="avrdude",
    CPPDEFINES=[
        # '__AVR_ATmega328P__',
        "F_CPU=16000000UL"
    ],
    CPPFLAGS=["-mmcu=atmega328p", "-O1", "-fdiagnostics-color=always"],
    LINKFLAGS=["-mmcu=atmega328p", "-fdiagnostics-color=always"],
)
p = env.Dir(".").srcnode().abspath + "/../avr8-gnu-toolchain/bin/"
# print(p)

# env["ENV"]["PATH"] = []
# env["ENV"]["PATH"].extend(os.environ["PATH"])
# env["ENV"]["PATH"].append(p)

env.Append(ENV={
    'PATH': [
        '../avr8-gnu-toolchain/bin',
        '../avrdude',
        os.environ["PATH"]
    ]
})


# ogSpawn = env["SPAWN"]


# def spawn(sh, escape, cmd, args, env):
#     print(cmd)
#     print(args)
#     # proc = subprocess.Popen(args, env=env, close_fds=True)
#     proc = subprocess.Popen(["sh", "hello"], close_fds=True)
#     return proc.wait()
#     # ogSpawn(sh, escape, cmd, args, env)


# env["SPAWN"] = spawn


sources = env.Glob("source/*.c")


hex = env.Program("main", sources)

elf = env.Command(
    "source/main.elf", hex, "$OBJ_COPY -O ihex -R .eeprom $SOURCE $TARGET"
)


env.Alias("build", elf)


env.Command(
    "upload",
    elf,
    "$AVRDUDE -c arduino -P $com_port -b 115200 -patmega328p -D -U flash:w:${SOURCE}:i",
)

env.Command(
    "upload-nano",
    elf,
    "$AVRDUDE -c arduino -P $com_port -b 57600 -p m328p -D -U flash:w:${SOURCE}:i",
)

env.Command(
    "upload-isp",
    elf,
    "$AVRDUDE -c avrisp -P $com_port -b 19200 -p m328p -D -U flash:w:${SOURCE}:i",
)
env.Command('upload-isp', elf, "$AVRDUDE -c avrisp -P $com_port -b 115200 -p m328p -D -U flash:w:${SOURCE}:i")
