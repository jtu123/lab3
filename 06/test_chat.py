"""WSL에서 실제 서버와 클라이언트를 실행하는 시험. Python 표준 라이브러리만 사용."""
from pathlib import Path
import os
import select
import socket
import subprocess
import sys
import time

os.chdir(Path(__file__).resolve().parent)
children = []
pending = {}
port = int(sys.argv[1]) if len(sys.argv) > 1 else 9000
args = sys.argv[1:]

def run(*command):
    proc = subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)
    children.append(proc)
    pending[proc] = b""
    return proc

def line(proc):
    deadline = time.monotonic() + 5
    while b"\n" not in pending[proc]:
        wait = deadline - time.monotonic()
        if wait <= 0 or not select.select([proc.stdout], [], [], wait)[0]:
            raise TimeoutError(f"{proc.args} 출력 대기 초과: {pending[proc]!r}")
        data = os.read(proc.stdout.fileno(), 8192)
        if not data:
            raise RuntimeError(f"{proc.args} 조기 종료: {proc.poll()}")
        pending[proc] += data
    data, pending[proc] = pending[proc].split(b"\n", 1)
    return data.decode()

def expect(proc, text):
    got = line(proc)
    if got != text:
        raise AssertionError(f"기대값 {text!r}, 실제 {got!r}")

def connect(name):
    client = run("./client") if name == "KJH" and not args else run("./client", name, *args)
    expect(server, "접속")
    expect(client, f"{name} 접속 완료")
    online[name] = client
    print(f"+ {name}")

def say(name, message):
    global count
    online[name].stdin.write((message + "\n").encode())
    receivers = [peer for peer in online if peer != name]
    for peer in receivers:
        expect(online[peer], f"[{name}] {message}")
        count += 1
    print(f"[{name}] {message} -> {', '.join(receivers)}")

def no_extra(proc):
    rest = pending[proc] + proc.stdout.read()
    if rest:
        raise AssertionError(f"예상하지 않은 추가 수신: {rest!r}")

online = {}
count = 0
try:
    server = run("./server", *args)
    expect(server, f"서버 시작 127.0.0.1:{port}")
    print(f"서버 PID {server.pid} / 127.0.0.1:{port}")
    for name in ("KJH", "kwon", "lee"):
        connect(name)
    say("KJH", "안녕하세요")
    say("kwon", "반갑습니다")
    say("lee", "안녕하세요")

    leaving = online.pop("lee")
    leaving.stdin.close()
    assert leaving.wait(timeout=5) == 0
    expect(server, "접속 종료")
    no_extra(leaving)
    print("- lee")
    say("KJH", "오랜만입니다")
    say("kwon", "오랜만입니다")
    connect("lee")
    say("lee", "다시 접속했습니다")
    say("kwon", "반갑습니다")
    say("KJH", "재접속 확인")
    assert count == 14 and server.poll() is None
    print(f"서버 PID {server.pid} 유지 / 수신 {count}건")

    # TCP의 중간 조각과 연속된 두 줄을 터미널 입력과 별개로 확인한다.
    with socket.create_connection(("127.0.0.1", port), timeout=5) as peer:
        expect(server, "접속")
        msg = "[test] 한글 조각\n".encode()
        peer.sendall(msg[:8])
        say("KJH", "다른 접속도 계속 처리")
        with peer.makefile("rb") as stream:
            assert stream.readline() == "[KJH] 다른 접속도 계속 처리\n".encode()
        peer.sendall(msg[8:] + b"[test] two\n[test] three\n")
        for client in online.values():
            for part in ("한글 조각", "two", "three"):
                expect(client, "[test] " + part)
        peer.sendall(b"unfinished")
    expect(server, "접속 종료")
    print("PASS 분할·연속 수신, 미완성 줄 폐기")

    server.terminate()
    server.wait(timeout=5)
    for client in online.values():
        assert client.wait(timeout=5) == 0
        no_extra(client)
    print("PASS 서버 종료 감지, 중복·자기 수신 없음")
    print("PASS T1 세 클라이언트와 동일 서버 재접속")
finally:
    for proc in children:
        if proc.poll() is None:
            proc.kill()
        proc.wait()

