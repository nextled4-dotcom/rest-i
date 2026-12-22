"""Cross-platform HTTP integration smoke test of the built C++ server."""
import json
import math
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen

BASE = "http://127.0.0.1:8080"
PREFIX = "/api/v1.1"


def request(path, expected, body=None, token=None):
    headers = {"Content-Type": "application/json"}
    if token:
        headers["Authorization"] = "Bearer " + token
    data = json.dumps(body).encode("utf-8") if body is not None else None
    req = Request(BASE + path, data=data, headers=headers)
    try:
        with urlopen(req, timeout=5) as response:
            status, value = response.status, json.load(response)
    except HTTPError as error:
        status, value = error.code, json.load(error)
    assert status == expected, f"{path}: expected HTTP {expected}, got {status}: {value}"
    print(f"PASS {path}: HTTP {status}", flush=True)
    return value


def run(executable):
    # Refuse to contact an unrelated service if port 8080 is already in use.
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 8080))
    with tempfile.TemporaryDirectory(prefix="credit_ci_") as folder:
        root = Path(folder)
        (root / "data").mkdir()
        log = root / "server.log"
        with log.open("w+", encoding="utf-8") as output:
            server = subprocess.Popen([str(executable)], cwd=root, stdout=output,
                                      stderr=subprocess.STDOUT)
            try:
                for _ in range(100):
                    code = server.poll()
                    assert code is None, f"Server exited before health check: {code} (0x{code & 0xFFFFFFFF:08X})"
                    try:
                        assert request("/health", 200)["status"] == "ok"
                        break
                    except (URLError, TimeoutError):
                        time.sleep(0.2)
                else:
                    raise RuntimeError("Server did not start")
                payload = dict(mode=1, payment_type=1, principal=120000,
                               annual_rate_percent=12, term_months=12)
                path = PREFIX + "/works/calc-individual"
                request(path, 401, payload)
                user = request(PREFIX + "/auth/login", 200,
                               {"username": "user1", "password": "user1"})
                assert user["role"] == "user"
                token = user["token"]
                result = request(path, 200, payload, token)
                assert math.isclose(result["first_payment"], 10661.854641401, rel_tol=1e-8)
                assert math.isclose(result["total_payment"], 127942.255696812, rel_tol=1e-8)
                result = request(path, 200, dict(payload, payment_type=2), token)
                assert result["first_payment"] == 11200 and result["total_payment"] == 127800
                request(path, 400, dict(payload, principal=0), token)
                request(PREFIX + "/admin/run-tests", 403, token=token)
                admin = request(PREFIX + "/auth/login", 200,
                                {"username": "admin1", "password": "admin1"})
                assert admin["role"] == "admin"
                tests = request(PREFIX + "/admin/run-tests", 200, token=admin["token"])
                assert tests["total_tests"] == 63 and tests["passed"] == 63 and tests["failed"] == 0
                print("HTTP integration smoke test passed; embedded 63/63", flush=True)
            finally:
                server.terminate()
                try:
                    server.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    server.kill()
                    server.wait()
                output.seek(0)
                print(output.read())


if __name__ == "__main__":
    build = Path(sys.argv[1] if len(sys.argv) > 1 else "build").resolve()
    candidates = [build / "Release/rest_server.exe", build / "rest_server.exe",
                  build / "rest_server", build / "Release/rest_server"]
    run(next(p for p in candidates if p.is_file()))
