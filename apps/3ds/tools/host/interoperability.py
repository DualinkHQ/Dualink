# SPDX-License-Identifier: GPL-2.0-only
"""Independent loopback peer for the handheld code. Requires Python >=3.13."""
import hashlib
import os
from pathlib import Path
import socket
import ssl
import struct
import subprocess
import tempfile

assert ssl.HAS_PSK
client=Path("build/client-test").resolve()
remember=os.urandom(32)
context=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
context.minimum_version=context.maximum_version=ssl.TLSVersion.TLSv1_2
context.set_ciphers("PSK-AES128-GCM-SHA256")
context.set_psk_server_callback(lambda name: {"Dualink2":remember}.get(name,b""))

def packet(mode,sock):
    send_id=recv_id=0
    def send(kind,body=b"",seq=None):
        nonlocal send_id
        header=struct.pack(">2sBBII",b"DL",1,kind,send_id if seq is None else seq,len(body))
        send_id+=1
        # Intentionally split a wire header and cross the record boundary.
        sock.sendall(header[:3])
        sock.sendall(header[3:]+body)
    def exact(n):
        body=b""
        while len(body)<n:
            part=sock.recv(n-len(body))
            assert part
            body+=part
        return body
    def expect(kind,body=None):
        nonlocal recv_id
        while True:
            magic,version,actual,seq,size=struct.unpack(">2sBBII",exact(12))
            assert magic==b"DL" and version==1 and seq==recv_id and size<=65536
            recv_id+=1
            data=exact(size)
            if actual==4:
                send(5,data)
                continue
            if kind==16 and actual==13 and mode=="saved":
                continue
            if kind==3 and actual==13 and mode=="saved":
                continue
            assert actual==kind,(actual,kind)
            if body is not None:
                assert body==data
            return data

    expect(1,b"\0\4SIM")
    if mode=="replay":
        send(2,seq=4)
        return
    send(2, b"")
    expect(10,bytes(24))
    for event in range(4):
        expect(16,bytes([event]))
    send(4,b"SYNC")
    expect(5,b"SYNC")
    if mode=="seed":
        body=os.urandom(320*1024+17)
        name="テスト.dat".encode()
        info=len(body).to_bytes(4)+name
        send(34,b"\0\0\0\0../bad")
        expect(39)
        send(34,(268435457).to_bytes(4)+b"oversize")
        expect(39)
        send(34,info)
        expect(35)
        send(36,b"partial")
        send(39)
        send(34,info)
        expect(35)
        send(36,b"truncated")
        send(37,bytes(32))
        expect(39)
        for digest in (bytes(32),hashlib.sha256(body).digest()):
            send(34,info)
            expect(35)
            for i in range(0,len(body),8192):
                send(36,body[i:i+8192])
            send(37,digest)
            expect(39 if digest==bytes(32) else 38)
        send(34,info)
        expect(39)
        send(30)
        expect(31,info)
        expect(32,b"")
        send(33,name)
        expect(34,info)
        send(35)
        result=b""
        while len(result)<len(body):
            result+=expect(36)
        assert result==body
        expect(37,hashlib.sha256(body).digest())
        send(38)
    send(7,b"*")
    expect(13,b"")
    if mode=="saved":
        expect(16,b"\x01")
        expect(16,b"\x00")
    if mode=="game":
        expect(17,b"")
    expect(3,b"")

with tempfile.TemporaryDirectory() as tmp:
    subprocess.run([client, "storage"], cwd=tmp, check=True, timeout=8)
    print("SD settings recovery, delayed acknowledgements and upload backpressure passed")

with tempfile.TemporaryDirectory() as tmp, socket.socket() as server:
    server.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
    server.bind(("127.0.0.1",49380))
    server.listen()
    server.settimeout(8)
    # No TLS reply. Suspend must interrupt the handshake and allow a fresh dial.
    with subprocess.Popen([client,"cancel-connect"],cwd=tmp) as proc:
        try:
            for _ in range(5):
                raw,_=server.accept()
                with raw:
                    raw.settimeout(3)
                    while raw.recv(4096):
                        pass
            assert proc.wait(timeout=3)==0
        finally:
            if proc.poll() is None:
                proc.kill()
    print("Five interrupted handshakes and retries passed")
    for mode in ("wrong","seed","saved","game","replay"):
        with subprocess.Popen([client,mode],cwd=tmp,stdin=subprocess.PIPE) as proc:
            try:
                proc.stdin.write(os.urandom(32) if mode=="wrong" else remember)
                proc.stdin.close()
                raw,_=server.accept()
                raw.settimeout(8)
                try:
                    with context.wrap_socket(raw,server_side=True) as sock:
                        assert mode!="wrong"
                        packet(mode,sock)
                        if mode=="replay":
                            assert sock.recv(1)==b""
                except ssl.SSLError:
                    if mode!="wrong":
                        raise
                assert proc.wait(timeout=8)==0
            finally:
                if proc.poll() is None:
                    proc.kill()
    base=Path(tmp)/"sdmc:/3ds/Dualink"
    assert not list(base.glob("*.part"))
    assert not (base/"bad").exists()
    assert len(list((base/"Files").iterdir()))==1
print("OpenSSL TLS 1.2 PSK, saved key rejection, resume, replay, lid, file I/O and Release > Game > Bye passed")
