# Rewriting of the libCSP server code in Python

import libcsp_py3 as csp
import threading



MY_SERVER_PORT = 10
MY_SERVER_ADDRESS = 0
MY_CLIENT_ADDRESS = 0


def log(message):
    print(f"[{threading.current_thread().name}] {message}", flush=True)

def server_task():
    log("Server task started")

    # Create socket with no special options
    sock = csp.socket(csp.CSP_SO_NONE)
    if not sock:
        log("Failed to create socket")
        return

    # Bind socket all ports
    try:
        csp.bind(sock, MY_SERVER_PORT)
    except csp.Error as e:
        log(e)
        return

    # Create a backlog of 10 connections
    csp.listen(sock, 10)

    # Wait for connections and then process packets on the connection
    while True:

        conn = csp.accept(sock, 10000)
        if not conn:
            log("Failed to accept connection in time")
            continue
        else:
            log("Accepted connection")

        packet = csp.read(conn, 100)
        while packet:
            match csp.conn_dport(conn):
                case p if p ==MY_SERVER_PORT:
                    log("Received packet on server port")
                    log(csp.packet_get_data(packet).decode('utf-8'))
                case _:
                    log("Received packet on unknown port")
                    csp.service_handler(conn, packet);
                    #log(csp.packet_get_data(packet).decode('utf-8'))
            packet = csp.read(conn, 100)

        # Create packet and populate with data
        data = ("Received").encode('utf-8')
        packet = csp.buffer_get(len(data))
        if not packet:
            log("Failed to get buffer")
            csp.close(conn)
            continue
        csp.packet_set_data(packet, data)  # Packet length is set internally
    
        # Send response to client
        csp.send(conn, packet)

        # Close the connection
        csp.close(conn) 

def client_task():
    log("Client task started")

    counter = 'A'

    # Wait for connections and then process packets on the connection
    while True:

        # Ping the server (node, timeout, size, conn_options)
        try:
            result = csp.ping(MY_SERVER_ADDRESS, 1000, 100, csp.CSP_O_NONE)
            if result:
                log(result)
        except csp.Error as e:
            log(e)

        # Establish connection to server (prio, dest, dport, timeout, opts)
        conn = csp.connect(csp.CSP_PRIO_NORM, MY_SERVER_ADDRESS, MY_SERVER_PORT, 1000, csp.CSP_O_NONE)
        if not conn:
            log("Failed to connect to server")
            continue

        # Create packet and populate with data
        data = ("Hello world " + counter).encode('utf-8')
        packet = csp.buffer_get(len(data))
        if not packet:
            log("Failed to get buffer")
            csp.close(conn)
            continue
        csp.packet_set_data(packet, data)  # Packet length is set internally
        counter = chr(ord(counter) + 1)  # Update counter

        # Send the packet to server
        csp.send(conn, packet)

        packet = csp.read(conn, 1000)
        while packet:
            print("Received packet on unknown port")
            print(csp.packet_get_data(packet).decode('utf-8'))

        csp.close(conn) 





def main():

    csp.init(  # Takes 3 args
        "python-server",  # hostname
        "WSL",          # model
        "1.0"           # revision
    )
    print("libCSP initialized")

    # Unlike in C this function starts the router thread automatically, so we don't need to call csp_route_start_task() here.
    csp.route_start_task()

    # Print interfaces
    csp.print_interfaces()

    # Start server thread
    server_thread = threading.Thread(target=server_task, name="server_task", daemon=True)
    server_thread.start()
    client_thread = threading.Thread(target=client_task, name="client_task", daemon=True)
    client_thread.start()

    client_thread.join()


if __name__ == "__main__":
    main()