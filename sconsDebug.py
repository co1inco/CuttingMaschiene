#
# SCons debug script.
# By starting this file with a debugger, you can debug the SConscript files.
# The "current directory" should be the directory where the sconstruct file is located
#

import os
import site
import sys

site_packages = site.getsitepackages()

# Get the Python installation directory
python_dir = os.path.dirname(os.path.dirname(os.__file__))
# scons_path = os.path.join(python_dir, 'lib', 'site-packages', 'SCons', '__main__.py')

for s in site_packages:
    scons_path = os.path.join(s, "SCons", "__main__.py")

    if os.path.exists(scons_path):
        break


# Execute SCons

try:
    with open(scons_path) as f:
        exec(f.read(), {"__name__": "__main__"})
except Exception as ex:
    print("=== BUILD FAILED ===")
    print(ex)
except BaseException as ex:
    print("=== BUILD FAILED ===")
    print(ex)
except:
    print("=== BUILD FAILED ===")
