## Current Zephyr server app (`freyr/`)

The application has one public entry point:
`freyr_libcsp_start_server()`, declared in `freyr/include/freyr_libcsp.h`.
`freyr/src/main.c` calls it. The function returns `CSP_ERR_NONE` on successful
startup or an error code if CSP, link, route, or server setup fails.

### Layer responsibilities

| Layer | Location | Owns | Keep out of this layer |
|---|---|---|---|
| Application entry | `freyr/src/main.c` | Zephyr `main()` and the call to the public API | CSP configuration, link setup, socket handling |
| Public API / composition | `freyr/include/freyr_libcsp.h`, `freyr/src/api/` | The single public function and startup order | Hardware-specific driver code |
| CSP runtime | `freyr/src/csp/` | `csp_init()`, node/route configuration, and the router worker | UART or radio driver setup, server request behavior |
| Link adapter | `freyr/src/link/` | Creating and registering a CSP interface for one medium | CSP routing, server sockets, application payload handling |
| Server service | `freyr/src/server/` | CSP sockets, accepting connections, and handling requests | Device-tree aliases, UART settings, radio setup |
| Board configuration | `freyr/app.overlay`, `freyr/boards/`, `freyr/prj.conf` | Device-tree hardware, pins, and Zephyr driver options | Server or CSP application logic |

`freyr/src/api/freyr_libcsp.c` composes the layers in this order:

1. Initialize CSP.
2. Initialize the selected link adapter and obtain its `csp_iface_t`.
3. Add the route that uses that interface.
4. Bind/listen on server sockets.
5. Start the CSP router worker.

The link contract is in `freyr/src/link/link.h`. Its implementation must set
`*out_iface` to a registered interface and return `CSP_ERR_NONE` on success. On
failure it returns a nonzero error. It must not add routes or create server
sockets; those belong to the CSP runtime and server layers, respectively.

### Adding a wireless link

1. Add a new adapter under `freyr/src/link/`, implementing the same
   `freyr_link_init()` contract. It should configure the radio, create/register
   the CSP interface, and return that interface. Keep radio-specific framing,
   driver calls, and settings in this adapter.
2. Add any required Zephyr driver options, device-tree nodes, pins, or board
   configuration in `freyr/prj.conf` or the appropriate overlay. These hardware
   configuration changes are expected; server and CSP runtime code should not
   need changes for a link-only replacement.
3. In `freyr/CMakeLists.txt`, replace `src/link/uart_kiss.c` with the new adapter
   source. Compile exactly one implementation of `freyr_link_init()`.
4. Build and verify interface registration, route setup, and client/server
   communication on the hardware.

For a link-only change, `freyr/src/api/`, `freyr/src/csp/`, and
`freyr/src/server/` should remain unchanged. If a new medium requires changing
those layers, keep the new behavior behind the link contract where possible.

The older examples and notes below refer to earlier source layouts.


https://docs.zephyrproject.org/latest/develop/manifest/external/libcsp.html



Oct 17th:
- server_and_client.c working (base CSP example with Zephyr logs and tasks)
- client pings server and then kills itself
- server does not respond but logs receipt
- yay

next week:
- split code into separate files (client, server, main)
- test on same samv71
- potentially split into 2 mains, client and server then run on 2 sams
- this is to debug uart

future:
- once running on 2 sams and interfaces debugged, work on getting samv71 to work with PC DONE