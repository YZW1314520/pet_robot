#!/usr/bin/env python3
"""
多设备多用户并发测试脚本

模拟多个设备和多个用户同时连接的场景
用法: python3 concurrent_test.py [设备数] [每设备用户数] [测试时长秒]
"""

import asyncio
import websockets
import time
import sys

# 配置参数
NUM_DEVICES = 3           # 设备数量
USERS_PER_DEVICE = 5      # 每个设备的用户数
TEST_DURATION = 10        # 测试持续时间(秒)

# 统计数据
stats = {
    "connected": 0,
    "messages_received": 0,
    "messages_sent": 0,
    "errors": 0,
    "connect_times": []
}

async def user_task(device_id, user_id):
    """单个用户任务"""
    global stats
    uri = f"ws://localhost:8080/device/{device_id}"

    start_time = time.time()
    try:
        async with websockets.connect(uri) as ws:
            connect_time = time.time() - start_time
            stats["connect_times"].append(connect_time)
            stats["connected"] += 1
            print(f"[{device_id}:用户{user_id}] 已连接 ({connect_time*1000:.1f}ms)")

            # 发送测试消息
            test_msg = f"cmd_from_{device_id}_user{user_id}"
            await ws.send(test_msg)
            stats["messages_sent"] += 1

            # 接收消息
            end_time = time.time() + TEST_DURATION
            while time.time() < end_time:
                try:
                    msg = await asyncio.wait_for(ws.recv(), timeout=1.0)
                    stats["messages_received"] += 1
                except asyncio.TimeoutError:
                    pass

    except Exception as e:
        stats["errors"] += 1
        print(f"[{device_id}:用户{user_id}] 错误: {e}")

async def main():
    global NUM_DEVICES, USERS_PER_DEVICE, TEST_DURATION

    # 解析命令行参数
    if len(sys.argv) > 1:
        NUM_DEVICES = int(sys.argv[1])
    if len(sys.argv) > 2:
        USERS_PER_DEVICE = int(sys.argv[2])
    if len(sys.argv) > 3:
        TEST_DURATION = int(sys.argv[3])

    total_users = NUM_DEVICES * USERS_PER_DEVICE

    print("========================================")
    print("  多设备多用户并发测试")
    print(f"  设备数: {NUM_DEVICES}")
    print(f"  每设备用户数: {USERS_PER_DEVICE}")
    print(f"  总连接数: {total_users}")
    print(f"  测试时长: {TEST_DURATION}秒")
    print("========================================")

    start = time.time()

    # 创建所有任务
    tasks = []
    for d in range(NUM_DEVICES):
        device_id = f"dev{d+1:03d}"
        for u in range(USERS_PER_DEVICE):
            tasks.append(user_task(device_id, u+1))

    # 并发执行
    await asyncio.gather(*tasks, return_exceptions=True)

    elapsed = time.time() - start

    # 输出结果
    print("\n========================================")
    print("  测试结果")
    print("========================================")
    print(f"  成功连接: {stats['connected']}/{total_users}")
    print(f"  发送消息: {stats['messages_sent']}")
    print(f"  接收消息: {stats['messages_received']}")
    print(f"  错误数量: {stats['errors']}")
    print(f"  总耗时: {elapsed:.2f}秒")

    if stats["connect_times"]:
        avg = sum(stats["connect_times"]) / len(stats["connect_times"])
        print(f"  平均连接耗时: {avg*1000:.1f}ms")

    if stats["messages_received"] > 0:
        print(f"  消息吞吐: {stats['messages_received']/elapsed:.1f} msg/s")

if __name__ == "__main__":
    asyncio.run(main())
