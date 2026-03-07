import os
# from SCons import Environment
import SCons.Environment


vars = Variables()
vars.Add('com_port', 'Com port for upload', 'COM5')



env = Environment(
    variables=vars,
    tools=[
        'cc',
        'link'
    ],
    CC = 'avr-gcc',
    LINK='avr-gcc',
    OBJ_COPY='avr-objcopy',
    OBJSUFFIX='.o',
    PROGSUFFIX=".hex",
    AVRDUDE="avrdude",
    CPPDEFINES=[
        # '__AVR_ATmega328P__',
        'F_CPU=16000000UL'
    ],
    CPPFLAGS=[
        '-mmcu=atmega328p',
        '-O1',
        '-fdiagnostics-color=always'
    ],
    LINKFLAGS=[
        '-mmcu=atmega328p',
        '-fdiagnostics-color=always'
    ]
)

env.Append(ENV={
    'PATH': [
        '../avr8-gnu-toolchain/bin',
        '../avrdude'
    ]
})


sources = env.Glob("source/*.c")


hex = env.Program('main', sources)

elf = env.Command('source/main.elf', hex, '$OBJ_COPY -O ihex -R .eeprom $SOURCE $TARGET ')

env.Alias('build', elf)


env.Command('upload', elf, "$AVRDUDE -c arduino -P $com_port -b 115200 -patmega328p -D -U flash:w:${SOURCE}:i")

env.Command('upload-nano', elf, "$AVRDUDE -c arduino -P $com_port -b 57600 -p m328p -D -U flash:w:${SOURCE}:i")

env.Command('upload-isp', elf, "$AVRDUDE -c avrisp -P $com_port -b 19200 -p m328p -D -U flash:w:${SOURCE}:i")
# env.Command('upload-isp', elf, "$AVRDUDE -c avrisp -P $com_port -b 115200 -p m328p -D -U flash:w:${SOURCE}:i")