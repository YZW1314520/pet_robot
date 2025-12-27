#!/usr/bin/env python3
"""
WebSocket客户端 - 模拟手机端

连接到Drogon WebSocket服务器
用法: python3 ws_client.py [device_id]
"""

import asyncio
import websockets
import sys

async def receive_messages(ws, device_id):
    """接收消息的协程"""
    try:
        while True:
            msg = await ws.recv()
            print(f"\n[{device_id}] 收到设备数据: {msg}")
            print(f"[{device_id}] 输入命令: ", end="", flush=True)
    except asyncio.CancelledError:
        pass

async def send_messages(ws, device_id):
    """发送消息的协程"""
    loop = asyncio.get_event_loop()
    try:
        while True:
            cmd = await loop.run_in_executor(None, sys.stdin.readline)
            cmd = cmd.strip()
            if cmd:
                await ws.send(cmd)
                print(f"[{device_id}] 已发送控制命令: {cmd}")
    except asyncio.CancelledError:
        pass

async def main():
    # 从命令行获取设备ID
    device_id = sys.argv[1] if len(sys.argv) > 1 else "dev001"
    uri = f"ws://localhost:8080/device/{device_id}"

    print("========================================")
    print("  WebSocket 客户端 (模拟手机)")
    print(f"  设备ID: {device_id}")
    print(f"  连接到: {uri}")
    print("========================================")

    try:
        async with websockets.connect(uri) as ws:
            print(f"[{device_id}] 已连接到服务器")
            print(f"[{device_id}] 输入命令: ", end="", flush=True)

            recv_task = asyncio.create_task(receive_messages(ws, device_id))
            send_task = asyncio.create_task(send_messages(ws, device_id))
            await asyncio.gather(recv_task, send_task)

    except Exception as e:
        print(f"[{device_id}] 错误: {e}")

if __name__ == "__main__":
    asyncio.run(main())
