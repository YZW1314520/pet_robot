#!/usr/bin/env python3
"""
WebSocket客户端 - 验证多设备数据接收

这个脚本模拟一个用户通过WebSocket连接到服务器，
接收服务器转发的多个设备的MQTT数据。

用于验证：
1. WebSocket连接是否正常
2. 能否收到多个设备的数据
3. 数据是否能正确区分来源（通过话题名区分）

预期输出格式：
[收到] [device/0/data] {"dev":0,"seq":1}
[收到] [device/1/data] {"dev":1,"seq":1}
...
"""

import asyncio
import websockets


async def main():
    """
    主函数：连接WebSocket服务器并持续接收消息

    使用asyncio异步框架，因为websockets库是异步的
    async with 确保连接在退出时正确关闭
    """
    # WebSocket服务器地址
    # /ws/ 后面可以跟用户ID，当前为空使用默认值
    uri = "ws://localhost:8080/ws/"

    print("==========================================")
    print("  多设备测试客户端")
    print(f"  连接: {uri}")
    print("==========================================")

    # 使用async with自动管理连接生命周期
    # 连接成功后进入with块，退出时自动关闭连接
    async with websockets.connect(uri) as ws:
        print("[客户端] 已连接，等待设备数据...\n")

        # 无限循环接收消息
        # ws.recv() 是异步的，会等待直到收到消息
        while True:
            # 接收服务器发来的消息
            # 消息格式：[device/X/data] {"dev":X,"seq":Y}
            msg = await ws.recv()

            # 打印收到的消息
            print(f"[收到] {msg}")


# Python程序入口
# asyncio.run() 启动异步事件循环并运行main()
if __name__ == "__main__":
    asyncio.run(main())
