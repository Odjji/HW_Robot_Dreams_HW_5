import socket
import select
import random

LISTEN_PORT = 9500
TARGET_HOST = 'adapter'
TARGET_PORT = 9000

def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(('0.0.0.0', LISTEN_PORT))
    print(f"[Proxy] Listening on 0.0.0.0:{LISTEN_PORT}, forwarding to {TARGET_HOST}:{TARGET_PORT}")

    client_addr = None

    while True:
        r, _, _ = select.select([sock], [], [], 0.5)
        if not r:
            continue

        data, addr = sock.recvfrom(4096)

        # 1. Якщо це пакети від нашого операторського застосунку (порт != 9000)
        if addr[1] != TARGET_PORT:
            client_addr = addr
            sock.sendto(data, (TARGET_HOST, TARGET_PORT))
        else:
            # 2. Відповідь від бортового адаптера (порт 9000)
            if client_addr:
                # Симуляція незначних втрат у каналі (10%)
                if random.random() < 0.10:
                    print("[Proxy] Simulated datagram drop")
                    continue
                sock.sendto(data, client_addr)

if __name__ == '__main__':
    main()

