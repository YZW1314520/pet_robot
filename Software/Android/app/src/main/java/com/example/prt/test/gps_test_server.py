# -*- coding: utf-8 -*-
"""
GPS 位置模拟模块

提供GPS模拟数据，供test_server.py调用
不单独运行，由test_server.py导入使用
"""

import json
import time

# 模拟GPS坐标（北京天安门附近）
TEST_LOCATIONS = [
    {"lat": 39.908, "lng": 116.397},
    {"lat": 39.909, "lng": 116.398},
    {"lat": 39.910, "lng": 116.399},
    {"lat": 39.911, "lng": 116.400},
    {"lat": 39.912, "lng": 116.401},
    {"lat": 39.911, "lng": 116.402},
    {"lat": 39.910, "lng": 116.401},
    {"lat": 39.909, "lng": 116.400},
]

# 当前坐标索引
_current_index = 0


def create_location_message(lat, lng):
    """创建位置消息"""
    return json.dumps({
        "type": "location",
        "data": json.dumps({"lat": lat, "lng": lng}),
        "timestamp": int(time.time() * 1000)
    }, ensure_ascii=False)


def get_next_location():
    """获取下一个模拟GPS坐标"""
    global _current_index
    loc = TEST_LOCATIONS[_current_index]
    _current_index = (_current_index + 1) % len(TEST_LOCATIONS)
    return loc


def get_location_message():
    """获取下一个位置的消息（JSON字符串）"""
    loc = get_next_location()
    return create_location_message(loc["lat"], loc["lng"])
