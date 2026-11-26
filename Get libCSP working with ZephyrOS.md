# 1. Install ZephyrOS with this:
https://docs.zephyrproject.org/latest/develop/manifest/external/libcsp.html

# 2. Enable libCSP with this:
NOTE: Ensure you note which branch of libCSP you're installing from compared to the one built for the python bindings
https://docs.zephyrproject.org/latest/develop/manifest/external/libcsp.html

# 3. Install the project folder into the Zephyr directory

# 4. Create and enable the venv
py -m venv .venv

# 5. Build with this:
west build -p always -b sam_v71_xult/samv71q21 freyr

# 6. Flash the SAM with this:
west flash

# 7. (If Windows) use Device Manager to check which COM port the SAM is connected to, then use PuTTY to connect to it (Serial, 115200)
