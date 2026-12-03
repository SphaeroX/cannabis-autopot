"""Generates the security-1 reference vector for app/test/setup/security1_test.dart.

Follows Espressif's esp_prov tool (network_provisioning/tool/esp_prov/security/security1.py):
X25519 shared key, XOR with SHA-256(PoP), AES-256-CTR with the device random as IV, ONE
keystream shared by every encrypt/decrypt in order (client verify, device verify, payloads).

Run with ESP-IDF's Python (it ships `cryptography`):
  ~/.platformio/penv/.espidf-6.1.0/Scripts/python.exe app/tool/gen_security1_vector.py
"""

import hashlib
import json
import pathlib

from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.primitives.asymmetric.x25519 import X25519PrivateKey, X25519PublicKey
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes

CLIENT_PRIV = bytes(range(1, 33))
DEVICE_PRIV = bytes(range(101, 133))
DEVICE_RANDOM = bytes(range(200, 216))
POP = b"pot-bb84d9d8"
PAYLOADS = [b"\x08\x02\x62\x0b\x0a\x05HomeN\x12\x02pw", b"123:abc\n42", b"ok"]


def raw_pub(priv: X25519PrivateKey) -> bytes:
    return priv.public_key().public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw)


client = X25519PrivateKey.from_private_bytes(CLIENT_PRIV)
device = X25519PrivateKey.from_private_bytes(DEVICE_PRIV)
client_pub = raw_pub(client)
device_pub = raw_pub(device)

shared = client.exchange(X25519PublicKey.from_public_bytes(device_pub))
digest = hashlib.sha256(POP).digest()
key = bytes(a ^ b for a, b in zip(shared, digest))

stream = Cipher(algorithms.AES(key), modes.CTR(DEVICE_RANDOM)).encryptor()
client_verify = stream.update(device_pub)          # SessionCmd1.client_verify_data
device_verify = stream.update(client_pub)          # what the device sends in SessionResp1
encrypted = [stream.update(p).hex() for p in PAYLOADS]

vector = {
    "client_private_key": CLIENT_PRIV.hex(),
    "client_public_key": client_pub.hex(),
    "device_private_key": DEVICE_PRIV.hex(),
    "device_public_key": device_pub.hex(),
    "device_random": DEVICE_RANDOM.hex(),
    "pop": POP.decode(),
    "shared_key_with_pop": key.hex(),
    "client_verify_data": client_verify.hex(),
    "device_verify_data": device_verify.hex(),
    "payloads": [p.hex() for p in PAYLOADS],
    "encrypted_payloads_after_handshake": encrypted,
}
out = pathlib.Path(__file__).resolve().parent.parent / "test" / "setup" / "security1_vector.json"
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text(json.dumps(vector, indent=2) + "\n", encoding="utf-8", newline="\n")
print(f"written {out}")
