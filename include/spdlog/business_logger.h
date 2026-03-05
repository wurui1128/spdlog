#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <string>
#include <unordered_map>

// 业务类型枚举
enum class BusinessType {
    SCREEN_RECORDING,  // 录制屏幕
    DESKTOP_OPENING,   // 打开桌面
    KEYBOARD_RECORDING, // 录制键盘
    AUDIO_RECORDING    // 录制声音
};

class BusinessLogger {
public:
    // 初始化所有业务的日志记录器
    static void initialize() {
        // 为每个业务类型创建一个rotating_file_sink
        createLogger(BusinessType::SCREEN_RECORDING, "logs/screen_recording.txt");
        createLogger(BusinessType::DESKTOP_OPENING, "logs/desktop_opening.txt");
        createLogger(BusinessType::KEYBOARD_RECORDING, "logs/keyboard_recording.txt");
        createLogger(BusinessType::AUDIO_RECORDING, "logs/audio_recording.txt");
    }

    // 写入日志
    template<typename... Args>
    static void log(BusinessType businessType, spdlog::level::level_enum level, const std::string& format, Args&&... args) {
        auto logger = getLogger(businessType);
        if (logger) {
            logger->log(level, format, std::forward<Args>(args)...);
        }
    }

    // 便捷方法
    template<typename... Args>
    static void trace(BusinessType businessType, const std::string& format, Args&&... args) {
        log(businessType, spdlog::level::trace, format, std::forward<Args>(args)...);
    }

    template<typename... Args>
    static void debug(BusinessType businessType, const std::string& format, Args&&... args) {
        log(businessType, spdlog::level::debug, format, std::forward<Args>(args)...);
    }

    template<typename... Args>
    static void info(BusinessType businessType, const std::string& format, Args&&... args) {
        log(businessType, spdlog::level::info, format, std::forward<Args>(args)...);
    }

    template<typename... Args>
    static void warn(BusinessType businessType, const std::string& format, Args&&... args) {
        log(businessType, spdlog::level::warn, format, std::forward<Args>(args)...);
    }

    template<typename... Args>
    static void error(BusinessType businessType, const std::string& format, Args&&... args) {
        log(businessType, spdlog::level::err, format, std::forward<Args>(args)...);
    }

    template<typename... Args>
    static void critical(BusinessType businessType, const std::string& format, Args&&... args) {
        log(businessType, spdlog::level::critical, format, std::forward<Args>(args)...);
    }

private:
    // 创建日志记录器
    static void createLogger(BusinessType businessType, const std::string& filename) {
        // 30MB per file, max 3 files
        constexpr size_t max_size = 30 * 1024 * 1024;
        constexpr size_t max_files = 3;
        
        auto logger_name = getLoggerName(businessType);
        
        // 检查logger是否已经存在
        if (spdlog::get(logger_name)) {
            return; // logger已存在，直接返回
        }
        
        // 创建sink
        auto sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(filename, max_size, max_files);
        
        // 创建logger
        auto logger = std::make_shared<spdlog::logger>(logger_name, sink);
        
        // 设置日志格式
        logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%L%$] %v");
        
        // 注册到全局注册表
        spdlog::register_logger(logger);
    }

    // 获取日志记录器
    static std::shared_ptr<spdlog::logger> getLogger(BusinessType businessType) {
        auto logger_name = getLoggerName(businessType);
        return spdlog::get(logger_name);
    }

    // 获取日志记录器名称
    static std::string getLoggerName(BusinessType businessType) {
        switch (businessType) {
            case BusinessType::SCREEN_RECORDING:
                return "screen_recording_logger";
            case BusinessType::DESKTOP_OPENING:
                return "desktop_opening_logger";
            case BusinessType::KEYBOARD_RECORDING:
                return "keyboard_recording_logger";
            case BusinessType::AUDIO_RECORDING:
                return "audio_recording_logger";
            default:
                return "unknown_business_logger";
        }
    }
};
