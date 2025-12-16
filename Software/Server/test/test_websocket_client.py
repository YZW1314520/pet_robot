#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
WebSocket 客户端测试脚本

功能：
1. 连接到 WebSocket 服务端
2. 接收并打印服务端推送的消息
3. 可以手动输入消息发送到服务端

使用方法：
    python3 test_websocket_client.py

依赖安装：
    pip3 install websockets
"""

import asyncio
import websockets
import sys

# WebSocket 服务器地址
WS_URL = "ws://localhost:8080/chat?userId=test"


async def receive_messages(websocket):
    """
    持续接收服务端消息的协程

    参数：
        websocket: WebSocket 连接对象
    """
    try:
        while True:
            # 等待接收消息（阻塞）
            message = await websocket.recv()
            print(f"\n[收到消息] {message}")
            print(">>> ", end="", flush=True)  # 重新显示输入提示符
    except websockets.exceptions.ConnectionClosed:
        print("\n[连接已关闭]")
    except Exception as e:
        print(f"\n[接收错误] {e}")


async def send_messages(websocket):
    """
    从标准输入读取并发送消息的协程

    参数：
        websocket: WebSocket 连接对象
    """
    try:
        # 使用 asyncio 的方式读取标准输入
        loop = asyncio.get_event_loop()
        while True:
            print(">>> ", end="", flush=True)
            # 在事件循环中异步读取标准输入
            message = await loop.run_in_executor(None, sys.stdin.readline)
            message = message.strip()

            if message:
                # 发送消息到服务端
                await websocket.send(message)
                print(f"[已发送] {message}")
    except Exception as e:
        print(f"\n[发送错误] {e}")


async def main():
    """
    主函数：连接 WebSocket 并启动收发消息的协程
    """
    print("=" * 50)
    print("WebSocket 客户端测试程序")
    print("=" * 50)
    print(f"连接地址: {WS_URL}")
    print("提示: 输入消息后按回车发送，Ctrl+C 退出")
    print("=" * 50)

    try:
        # 连接到 WebSocket 服务器
        async with websockets.connect(WS_URL) as websocket:
            print(f"\n[已连接] {WS_URL}\n")

            # 创建两个并发任务：
            # 1. 接收消息任务
            # 2. 发送消息任务
            receive_task = asyncio.create_task(receive_messages(websocket))
            send_task = asyncio.create_task(send_messages(websocket))

            # 等待任意一个任务完成（通常是用户按 Ctrl+C）
            await asyncio.gather(receive_task, send_task)

    except websockets.exceptions.InvalidURI:
        print(f"\n[错误] 无效的 WebSocket 地址: {WS_URL}")
    except websockets.exceptions.InvalidStatusCode as e:
        print(f"\n[错误] 连接失败，HTTP 状态码: {e.status_code}")
    except ConnectionRefusedError:
        print(f"\n[错误] 连接被拒绝，请确认服务端是否已启动")
        print("提示: 先运行 ./test_mqtt_ws_main")
    except KeyboardInterrupt:
        print("\n\n[退出] 用户中断")
    except Exception as e:
        print(f"\n[错误] {type(e).__name__}: {e}")


if __name__ == "__main__":
    # 运行异步主函数
    asyncio.run(main())
