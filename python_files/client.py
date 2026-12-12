# Rewriting of the libCSP GS client code in Python

import libcsp_py3 as csp
import threading
import time



MY_SERVER_PORT = 10
MY_SERVER_ADDRESS = 2
MY_CLIENT_ADDRESS = 3


def client_task():
    
    print("Client task started")

    # Add interface
    # Arg order: device, addr, baudrate, mtu, if_name
    error = csp.kiss_init('/dev/ttyUSB0', MY_CLIENT_ADDRESS, 9600, 512, "kiss_device")
    if not error:
        print("KISS interface initialized")
    else:
        print("Failed to initialize KISS interface")
        return

    # Print the list of interfaces (should see kiss_device)
    csp.print_interfaces()

    # Set route to server via interface (node, mask, interface_name, via)
    csp.rtable_set(MY_SERVER_ADDRESS, -1, "kiss_device", csp.CSP_NO_VIA_ADDRESS)
    # Print routing table
    csp.print_routes()

    counter = 'A'

    time.sleep(5)

    # Wait for connections and then process packets on the connection
    while True:

        #Ping the server (node, timeout, size, conn_options)
        try:
            result = csp.ping(MY_SERVER_ADDRESS, 1000, 100, csp.CSP_O_NONE)
            if result:
                print("Ping result: " + str(result) + " ms")
        except csp.Error as e:
            print(e)
            pass

        # Establish connection to server (prio, dest, dport, timeout, opts)
        conn = csp.connect(csp.CSP_PRIO_NORM, MY_SERVER_ADDRESS, MY_SERVER_PORT, 10000, csp.CSP_O_NONE)
        if not conn:
            print("Failed to connect to server")
            continue
        else:
            print("Connected to server")

        # Create packet and populate with data
        data = ("Hello world " + counter).encode('utf-8')
        packet = csp.buffer_get(len(data))
        if not packet:
            print("Failed to get buffer")
            csp.close(conn)
            continue
        csp.packet_set_data(packet, data)  # Packet length is set internally

        # Send the packet to server
        csp.send(conn, packet)
        print("Sent " + counter + " to server")

        # Increment counter
        counter = chr(ord(counter) + 1)  # Update counter

        csp.close(conn)

        time.sleep(3)


def main():

    csp.init(  # Takes 3 args
        "python-server",  # hostname
        "WSL",          # model
        "1.0"           # revision
    )
    print("libCSP initialized")

    # Unlike in C this function starts the router thread automatically, so we don't need to call csp_route_start_task() here.
    csp.route_start_task()

    # Start client thread
    client_thread = threading.Thread(target=client_task, name="client_task", daemon=True)
    client_thread.start()
    client_thread.join() 


if __name__ == "__main__":
    main()




#import serial
# ser = serial.Serial(
#     port='/dev/ttyUSB0',
#     baudrate=115200,
#     bytesize=serial.EIGHTBITS,
#     parity=serial.PARITY_NONE,
#     stopbits=serial.STOPBITS_ONE,
#     timeout=1
# )
#ser.close()