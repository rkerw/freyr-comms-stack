## 1. Initialize serial device in WSL

IN PWSH:

# A. (In PWSH) Install usbipd
winget install --interactive --exact dorssel.usbipd-win

# B. (In PWSH) Check usb devices
usbipd list

# C. (In PWSH) Bind serial port to WSL
usbipd bind --busid BUSID
usbipd attach --wsl --busid BUSID

D. (In WSL) List USB devices:
lsusb

E. (In WSL) Find serial device
ls /dev/ttyUSB* /dev/ttyACM* 2>/dev/null



## 2. Install Python bindings for libCSP

# A. Create and start a python venv in your project folder
py -m venv .venv
source .venv/bin/activate

# B. Compile the Python bindings from the libCSP folder

python_install_dir=$(python -c 'import os, sys, sysconfig; print(os.path.relpath(sysconfig.get_path("platlib"), sys.prefix))')

cmake -G Ninja -B builddir \
    -DCSP_ENABLE_PYTHON3_BINDINGS=ON \
    -DCSP_USE_RTABLE=ON \
    -DCMAKE_INSTALL_PREFIX="$VIRTUAL_ENV" \
    -DCSP_PYTHON3_INSTALL_DIR="$python_install_dir" \
    '-DCMAKE_INSTALL_RPATH=$ORIGIN/../..'
	
	
# C. Build them

cmake --build builddir

# D. Install them into the venv

mkdir -p "$VIRTUAL_ENV/lib/python3.10/site-packages"
cp builddir/libcsp_py3.*.so    "$VIRTUAL_ENV/lib/python3.10/site-packages/"

# E. Now they can be imported
import libcsp_py3 as csp

# F. Install the USB-USART bridge drivers from here:
silabs.com/software-and-tools/usb-to-uart-bridge-vcp-drivers




