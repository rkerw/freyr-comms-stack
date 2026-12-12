- The files to run are in ```src```
- ```server_and_client.c``` runs both the server and client tasks on the same board
- Run ```server.c``` and ```client.c``` on separate boards to test communication
- Files in ```src``` were modified to from the CSP examples to run on zephyr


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