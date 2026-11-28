# Rewriting of the libCSP server code in Python

import libcsp_py3 as csp
import threading
import time



MY_SERVER_PORT = 10
MY_SERVER_ADDRESS = 1
MY_CLIENT_ADDRESS = 2


def server_task():
    print("Server task started")

    # Add interface
    # Arg order: device, addr, baudrate, mtu, if_name
    error = csp.kiss_init('/dev/ttyUSB0', MY_SERVER_ADDRESS, 115200, 512, "kiss_device")
    if not error:
        print("KISS interface initialized")
    else:
        print("Failed to initialize KISS interface")
        return

    # Print the list of interfaces (should see kiss_device)
    csp.print_interfaces()

    # Set route to server via interface (node, mask, interface_name, via)
    csp.rtable_set(MY_CLIENT_ADDRESS, -1, "kiss_device", csp.CSP_NO_VIA_ADDRESS)
    # Print routing table
    csp.print_routes()


    # Create socket with no special options
    sock = csp.socket(csp.CSP_SO_NONE)
    if not sock:
        print("Failed to create socket")
        return

    # Bind socket all ports
    try:
        csp.bind(sock, MY_SERVER_PORT)
    except csp.Error as e:
        print(e)
        return

    # Create a backlog of 10 connections
    csp.listen(sock, 10)

    # Wait for connections and then process packets on the connection
    while True:

        time.sleep(5)

        conn = csp.accept(sock, 1000)
        if not conn:
            print("Failed to accept connection in time")
            continue
        if conn:
            print("Accepted connection from client")

        packet = csp.read(conn, 100)
        while packet:
            match csp.conn_dport(conn):
                case p if p ==MY_SERVER_PORT:
                    print("Received packet on server port")
                    print(csp.packet_get_data(packet).decode('utf-8'))
                case _:
                    print("Received packet on unknown port")
                    csp.service_handler(packet)
                    print(csp.packet_get_data(packet).decode('utf-8'))
            packet = csp.read(conn, 100)
            if not packet:
                print("No more packets to read from connection")

        # Close the connection
        csp.close(conn) 

        time.sleep(2)


def main():

    csp.init(  # Takes 3 args
        "python-server",  # hostname
        "WSL",          # model
        "1.0"           # revision
    )
    print("libCSP initialized")

    # Unlike in C this function starts the router thread automatically, so we don't need to call csp_route_start_task() here.
    csp.route_start_task()

    # Start server thread
    server_thread = threading.Thread(target=server_task, name="server_task", daemon=True)
    server_thread.start()
    server_thread.join() 


if __name__ == "__main__":
    main()