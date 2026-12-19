# libCSP GS client in Python

import libcsp_py3 as csp
import threading
import time

import random  # Simulate TLE



MY_SERVER_PORT = 10  # Port for receiving commands from GS
MY_SERVER_ADDRESS = 2
MY_CLIENT_ADDRESS = 3


def ping_freyr():
    #Ping the server (node, timeout, size, conn_options)
    try:
        result = csp.ping(MY_SERVER_ADDRESS, 10000, 100, csp.CSP_O_NONE)
        if result:
            print("Ping result: " + str(result) + " ms")
            return True
    except csp.Error as e:
        print(e)
    return False


def send_tle_message():
    conn = rdp_connect()
    if not conn:
        return
    tle_message = random.randbytes(69)
    packet = pack_data(b'TLE' + tle_message, False)
    if not packet:
        csp.close(conn)
        return
    csp.send(conn, packet)
    print("Sent TLE message to server")
    resp = receive_response(conn)
    if resp:
        print("Received response from server: " + csp.packet_get_data(resp).decode('utf-8'))
    csp.close(conn)


def request_logs():
    conn = rdp_connect()
    if not conn:
        return
    packet = pack_data("GET_TELEMETRY", True)
    if not packet:
        csp.close(conn)
        return
    csp.send(conn, packet)
    print("Sent request to server")
    resp = receive_response(conn)
    if resp:
        print("Received response from server: " + csp.packet_get_data(resp).decode('utf-8'))


def get_payload():
    conn = rdp_connect()
    if not conn:
        return
    packet = pack_data("GET_PAYLOAD", True)
    if not packet:
        csp.close(conn)
        return
    csp.send(conn, packet)
    print("Sent payload request to server")
    resp = receive_response(conn)
    if resp:
        print("Received response from server: " + csp.packet_get_data(resp).decode('utf-8'))


def send_string():
    conn = rdp_connect()
    if not conn:
        return
    # Create packet and populate with data
    packet = pack_data(input("Enter message: "), True)
    if not packet:
        csp.close(conn)
        return
    # Send the packet to server
    csp.send(conn, packet)
    print("Sent message to server")
    csp.close(conn)  # No response


def init_interface():
    # Add interface
    # Arg order: device, addr, baudrate, mtu, if_name
    error = csp.kiss_init('/dev/ttyUSB0', MY_CLIENT_ADDRESS, 9600, 512, "kiss_device")
    if not error:
        print("KISS interface initialized")
    else:
        print("Failed to initialize KISS interface")
        return False

    # Print the list of interfaces (should see kiss_device)
    csp.print_interfaces()

    # Set route to server via interface (node, mask, interface_name, via)
    csp.rtable_set(MY_SERVER_ADDRESS, -1, "kiss_device", csp.CSP_NO_VIA_ADDRESS)
    # Print routing table
    csp.print_routes()
    return True


def rdp_connect():
    # Establish RDP connection to server (prio, dest, dport, timeout, opts)
    conn = csp.connect(csp.CSP_PRIO_NORM, MY_SERVER_ADDRESS, MY_SERVER_PORT, 10000, csp.CSP_O_RDP)
    if not conn:
        print("Failed to connect to server")
        return None
    return conn


def pack_data(payload, plaintext):
    # Create packet and populate with data
    data = payload.encode('utf-8') if plaintext else payload
    packet = csp.buffer_get(len(data))
    if not packet:
        print("Failed to get buffer")
        return None
    csp.packet_set_data(packet, data)  # Packet length is set internally
    return packet


def receive_response(conn):
    # Wait for response from server (conn, timeout)
    packet = csp.read(conn, 100)
    if not packet:
        print("No packets read from connection")
        return None
    return packet


def client_task():
    
    print("Client task started")

    counter = 'A'

    while True:

        match input("> "):
            case '1':
                send_tle_message()
            case '2':
                request_logs()
            case '3':
                send_string()
            case '4':
                ping_freyr()
            case '5':
                csp.print_interfaces()
            case '6':
                csp.print_routes()
            case '7':
                print("Exiting")
                exit(0)
            case '8':
                print_menu()
            case '9':
                get_payload()
            case _:
                print("Invalid option")
                #continue
                pass

        # Don't send data if sat is not reachable
        if not ping_freyr():
            continue

        conn = rdp_connect()
        if not conn:
            continue

        # Create packet and populate with data
        packet = pack_data("Hello world " + counter, True)
        if not packet:
            csp.close(conn)
            continue

        # Send the packet to server
        csp.send(conn, packet)
        print("Sent " + counter + " to server")

        # Increment counter
        counter = chr(ord(counter) + 1)  # Update counter
        if counter > 'Z':
            counter = 'A'

        csp.close(conn)


def print_menu():
    print("Menu:")
    print("1. Send TLE message")
    print("2. Request logs")
    print("3. Send Hello World message")
    print("4. Ping Freyr")
    print("5. Print interface")
    print("6. Print routing table")
    print("7. Exit")
    print("8. Show options")
    print("9. Request payload")


if __name__ == "__main__":
    # Takes 3 mandatory args: hostname, model, revision
    csp.init("python-client", "WSL", "2.1")
    print("libCSP initialized")

    # Set up RDP before connecting (window_size, conn_timeout_ms, packet_timeout_ms, delayed_acks, ack_timeout_ms, ack_delay_count)
    csp.rdp_set_opt(4, 10000, 1000, 1, 500, 2)

    # Unlike in C this function starts the router thread automatically, so we don't need to call csp_route_start_task() here
    csp.route_start_task()

    # Initialize uart interface and routing table
    if not init_interface():
        exit(1)

    # Start client thread
    client_thread = threading.Thread(target=client_task, name="client_task", daemon=True)
    client_thread.start()
    client_thread.join() 

