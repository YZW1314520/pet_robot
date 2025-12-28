/**
 * @file SnowflakeIdGenerator.cpp
 * @brief 雪花算法ID生成器实现
 */

#include "SnowflakeIdGenerator.h"
#include <string>

// 获取单例实例
SnowflakeIdGenerator& SnowflakeIdGenerator::getInstance()
{
    static SnowflakeIdGenerator instance;
    return instance;
}

// 构造函数
SnowflakeIdGenerator::SnowflakeIdGenerator()
    : machineId_(0)
    , sequence_(0)
    , lastTimestamp_(-1)
    , initialized_(false)
{
}

// 初始化
void SnowflakeIdGenerator::init(uint16_t machineId)
{
    std::lock_guard<std::mutex> lock(mutex_);

    if (machineId > MAX_MACHINE_ID)
    {
        throw std::invalid_argument(
            "Machine ID must be between 0 and " + std::to_string(MAX_MACHINE_ID));
    }

    machineId_ = machineId;
    initialized_ = true;
}

// 获取当前时间戳（毫秒）
int64_t SnowflakeIdGenerator::currentTimeMillis()
{
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
}

// 等待到下一毫秒
int64_t SnowflakeIdGenerator::waitNextMillis(int64_t lastTimestamp)
{
    int64_t timestamp = currentTimeMillis();
    while (timestamp <= lastTimestamp)
    {
        timestamp = currentTimeMillis();
    }
    return timestamp;
}

// 生成下一个ID
uint64_t SnowflakeIdGenerator::nextId()
{
    std::lock_guard<std::mutex> lock(mutex_);

    if (!initialized_)
    {
        throw std::runtime_error("SnowflakeIdGenerator not initialized. Call init() first.");
    }

    int64_t timestamp = currentTimeMillis();

    // 检测时钟回拨
    if (timestamp < lastTimestamp_)
    {
        throw std::runtime_error(
            "Clock moved backwards. Refusing to generate ID for " +
            std::to_string(lastTimestamp_ - timestamp) + " milliseconds.");
    }

    // 同一毫秒内，序列号自增
    if (timestamp == lastTimestamp_)
    {
        sequence_ = (sequence_ + 1) & MAX_SEQUENCE;
        // 序列号溢出，等待下一毫秒
        if (sequence_ == 0)
        {
            timestamp = waitNextMillis(lastTimestamp_);
        }
    }
    else
    {
        // 新的毫秒，序列号重置
        sequence_ = 0;
    }

    lastTimestamp_ = timestamp;

    // 组装ID: 时间戳 | 机器ID | 序列号
    uint64_t id = ((timestamp - EPOCH) << TIMESTAMP_SHIFT)
                | (machineId_ << MACHINE_ID_SHIFT)
                | sequence_;

    return id;
}

// 生成ID字符串
std::string SnowflakeIdGenerator::nextIdStr()
{
    return std::to_string(nextId());
}
