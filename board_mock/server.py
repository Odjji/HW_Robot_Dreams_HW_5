import socket
import time
import struct
import random

HOST = '0.0.0.0'
PORT = 7000

TARGET_TYPES = ["PERSONNEL", "TANK", "APC", "LOGISTICS", "RADAR"]
MODELS = ["hover", "forward"]

def generate_scenario_payload(scenario_id):
    model = random.choice(MODELS)
    altitude = round(random.uniform(50.0, 200.0), 1)
    wind_x = round(random.uniform(-10.0, 10.0), 1)
    wind_y = round(random.uniform(-10.0, 10.0), 1)
    
    num_targets = random.randint(1, 4)
    target_lines = []
    for _ in range(num_targets):
        tx = round(random.uniform(100.0, 500.0), 1)
        ty = round(random.uniform(100.0, 500.0), 1)
        hp = random.randint(10, 100)
        ttype = random.choice(TARGET_TYPES)
        target_lines.append(f"{tx} {ty} {hp} {ttype}")
    
    payload = f"SCENARIO {scenario_id} {model}\n{altitude}\n{wind_x} {wind_y}\n{num_targets}\n" + "\n".join(target_lines) + "\n"
    return payload

def main():
    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind((HOST, PORT))
    server.listen(5)
    print(f"[Mock Server] Listening on {HOST}:{PORT}")

    scenario_id = 1
    while True:
        conn, addr = server.accept()
        print(f"[Mock Server] Connected by {addr}")
        try:
            while True:
                payload = generate_scenario_payload(scenario_id)
                encoded_bytes = payload.encode('utf-8')
                length_bytes = struct.pack('>I', len(encoded_bytes))
                conn.sendall(length_bytes + encoded_bytes)
                print(f"[Mock Server] Sent SCENARIO {scenario_id} ({payload.splitlines()[0]})")
                scenario_id += 1
                time.sleep(3.0)
        except Exception as e:
            print(f"[Mock Server] Disconnected: {e}")
            conn.close()

if __name__ == '__main__':
    main()

