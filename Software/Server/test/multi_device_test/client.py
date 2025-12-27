#!/usr/bin/env python3
"""
WS客户端 - 验证多设备数据接收
"""

import asyncio
import websockets

async def main():
    uri = "ws://localhost:8080/ws/"
    print("==========================================")
    print("  多设备测试客户端")
    print(f"  连接: {uri}")
    print("==========================================")

    async with websockets.connect(uri) as ws:
        print("[客户端] 已连接，等待设备数据...\n")
        while True:
            msg = await ws.recv()
            print(f"[收到] {msg}")

if __name__ == "__main__":
    asyncio.run(main())
