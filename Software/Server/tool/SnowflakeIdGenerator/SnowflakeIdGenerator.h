/**
 * @file SnowflakeIdGenerator.h
 * @brief 雪花算法ID生成器 - 高性能分布式唯一ID生成
 *
 * ID结构 (64位):
 * - 1位符号位: 始终为0，保证ID为正数
 * - 41位时间戳: 毫秒级，可使用约69年
 * - 10位机器ID: 支持1024台机器
 * - 12位序列号: 同一毫秒内可生成4096个ID
 *
 * 使用方法:
 *   // 初始化（程序启动时调用一次）
 *   SnowflakeIdGenerator::getInstance().init(1);  // 机器ID为1
 *
 *   // 生成ID
 *   uint64_t id = SnowflakeIdGenerator::getInstance().nextId();
 */

#ifndef SNOWFLAKE_ID_GENERATOR_H
#define SNOWFLAKE_ID_GENERATOR_H

#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <chrono>

class SnowflakeIdGenerator
{
public:
    /**
     * @brief 获取单例实例
     * @return 生成器实例引用
     */
    static SnowflakeIdGenerator& getInstance();

    /**
     * @brief 初始化生成器
     * @param machineId 机器ID (0-1023)
     * @throw std::invalid_argument 如果machineId超出范围
     */
    void init(uint16_t machineId);

    /**
     * @brief 生成下一个唯一ID
     * @return 64位唯一ID
     * @throw std::runtime_error 如果检测到时钟回拨
     */
    uint64_t nextId();

    /**
     * @brief 生成ID的字符串形式
     * @return ID字符串
     */
    std::string nextIdStr();

    // 禁止拷贝和赋值
    SnowflakeIdGenerator(const SnowflakeIdGenerator&) = delete;
    SnowflakeIdGenerator& operator=(const SnowflakeIdGenerator&) = delete;

private:
    SnowflakeIdGenerator();
    ~SnowflakeIdGenerator() = default;

    /**
     * @brief 获取当前时间戳（毫秒）
     */
    int64_t currentTimeMillis();

    /**
     * @brief 等待到下一毫秒
     */
    int64_t waitNextMillis(int64_t lastTimestamp);

private:
    // 起始时间戳 (2024-01-01 00:00:00 UTC)
    static constexpr int64_t EPOCH = 1704067200000LL;

    // 各部分位数
    static constexpr int MACHINE_ID_BITS = 10;   // 机器ID位数
    static constexpr int SEQUENCE_BITS = 12;     // 序列号位数

    // 最大值
    static constexpr int64_t MAX_MACHINE_ID = (1LL << MACHINE_ID_BITS) - 1;  // 1023
    static constexpr int64_t MAX_SEQUENCE = (1LL << SEQUENCE_BITS) - 1;      // 4095

    // 位移量
    static constexpr int MACHINE_ID_SHIFT = SEQUENCE_BITS;                   // 12
    static constexpr int TIMESTAMP_SHIFT = SEQUENCE_BITS + MACHINE_ID_BITS;  // 22

    int64_t machineId_;      // 机器ID
    int64_t sequence_;       // 序列号
    int64_t lastTimestamp_;  // 上次生成ID的时间戳
    bool initialized_;       // 是否已初始化

    std::mutex mutex_;       // 线程安全锁
};

#endif // SNOWFLAKE_ID_GENERATOR_H
