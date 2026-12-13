import os
import hmac
import hashlib
import time
import requests

# Must match ESP32 secret key (set HMAC_SECRET_KEY env var or enter on prompt)
SECRET_KEY = os.getenv("HMAC_SECRET_KEY") or input("enter key :I : ").strip()
ESP32_IP = os.getenv("ESP32_IP", "192.168.137.212")  # Replace with ESP32 IP printed on Serial Monitor
PORT = 80


def send_message(message: str) -> None:
    mac = hmac.new(SECRET_KEY.encode("utf-8"), message.encode("utf-8"), hashlib.sha256).hexdigest()
    body = {"message": message, "hmac": mac}
    print()
    r = requests.post(f"http://{ESP32_IP}:{PORT}/", json=body, timeout=5)
    print(f"ESP32 replied [{r.status_code}]: {r.text.strip()}")


def main() -> None:
    input("ill show you a magic trick ,the esp will guess what you typed using magiic XD ")
    m = input("enter the word for a trick  : or n for exit  >:(  : ")
    x = 1

    while x == 1:
        if m == "n":
            print("exiting", end="")
            for _ in range(3):
                time.sleep(1)
                print(".")
            print("exit successfully done! ")
            break
        else:
            print("sending measage  ", end="")
            for _ in range(5):
                time.sleep(1)
                print(".", end="")
            print("sorry i have trust issus :(")
            time.sleep(3)
            send_message(m)
            print("done :.")
            time.sleep(5)
            x = 0


if __name__ == "__main__":
    main()
