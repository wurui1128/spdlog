// Copyright(c) 2026-present.
// Business logger for spdlog - Multi-business rotating file logger
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/logger.h>
#include <spdlog/details/os.h>

#include <string>
#include <memory>
#include <unordered_map>
#include <mutex>

namespace spdlog {

// Business type enumeration
enum class BusinessType {
    ScreenRecord,   // 录制屏幕
    DesktopOpen,    // 打开桌面
    KeyboardRecord, // 录制键盘
    SoundRecord     // 录制声音
};

// Convert business type to string
inline std::string businessTypeToString(BusinessType type) {
    switch (type) {
        case BusinessType::ScreenRecord:
            return "screen_record";
        case BusinessType::DesktopOpen:
            return "desktop_open";
        case BusinessType::KeyboardRecord:
            return "keyboard_record";
        case BusinessType::SoundRecord:
            return "sound_record";
        default:
            return "unknown";
    }
}

// Business logger manager - singleton for managing business-specific loggers
class BusinessLoggerManager {
public:
    // Configuration constants
    static constexpr size_t DEFAULT_MAX_FILE_SIZE = 30 * 1024 * 1024;  // 30MB
    static constexpr size_t DEFAULT_MAX_FILES = 3;                      // Keep 3 files

    // Get singleton instance
    static BusinessLoggerManager& getInstance() {
        static BusinessLoggerManager instance;
        return instance;
    }

    // Initialize the manager with base log directory
    void initialize(const std::string& base_dir) {
        std::lock_guard<std::mutex> lock(mutex_);
        base_dir_ = base_dir;
        initialized_ = true;
        // Create base directory if it doesn't exist
        details::os::create_dir(base_dir_);
    }

    // Check if initialized
    bool isInitialized() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return initialized_;
    }

    // Get logger for specific business type
    std::shared_ptr<logger> getLogger(BusinessType type) {
        return createOrGetLogger(type);
    }

    // Set max file size for all business loggers (in bytes)
    void setMaxFileSize(size_t max_size) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (max_size == 0) {
            throw_spdlog_ex("BusinessLoggerManager: max_size cannot be zero");
        }
        max_file_size_ = max_size;
        // Update existing loggers
        for (auto& pair : loggers_) {
            if (pair.second) {
                for (auto& sink : pair.second->sinks()) {
                    auto rotating_sink = std::dynamic_pointer_cast<sinks::rotating_file_sink_mt>(sink);
                    if (rotating_sink) {
                        rotating_sink->set_max_size(max_size);
                    }
                }
            }
        }
    }

    // Set max files for all business loggers
    void setMaxFiles(size_t max_files) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (max_files == 0) {
            throw_spdlog_ex("BusinessLoggerManager: max_files cannot be zero");
        }
        max_files_ = max_files;
        // Update existing loggers
        for (auto& pair : loggers_) {
            if (pair.second) {
                for (auto& sink : pair.second->sinks()) {
                    auto rotating_sink = std::dynamic_pointer_cast<sinks::rotating_file_sink_mt>(sink);
                    if (rotating_sink) {
                        rotating_sink->set_max_files(max_files);
                    }
                }
            }
        }
    }

    // Set log level for all business loggers
    void setLevel(level::level_enum log_level) {
        std::lock_guard<std::mutex> lock(mutex_);
        log_level_ = log_level;
        for (auto& pair : loggers_) {
            if (pair.second) {
                pair.second->set_level(log_level);
            }
        }
    }

    // Set log level for specific business type
    void setLevel(BusinessType type, level::level_enum log_level) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = loggers_.find(type);
        if (it != loggers_.end() && it->second) {
            it->second->set_level(log_level);
        }
    }

    // Flush all business loggers
    void flushAll() {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& pair : loggers_) {
            if (pair.second) {
                pair.second->flush();
            }
        }
    }

    // Shutdown and cleanup
    void shutdown() {
        std::unique_lock<std::mutex> lock(mutex_);
        // Flush all loggers before clearing
        for (auto& pair : loggers_) {
            if (pair.second) {
                pair.second->flush();
            }
        }
        loggers_.clear();
        initialized_ = false;
        base_dir_.clear();
    }

    // Delete copy/move constructors and assignments
    BusinessLoggerManager(const BusinessLoggerManager&) = delete;
    BusinessLoggerManager& operator=(const BusinessLoggerManager&) = delete;
    BusinessLoggerManager(BusinessLoggerManager&&) = delete;
    BusinessLoggerManager& operator=(BusinessLoggerManager&&) = delete;

private:
    BusinessLoggerManager() = default;
    ~BusinessLoggerManager() = default;

    // Create logger name from business type
    std::string getLoggerName(BusinessType type) {
        return "business_" + businessTypeToString(type);
    }

    // Create log filename from business type
    std::string getLogFilename(BusinessType type) {
        return base_dir_ + "/" + businessTypeToString(type) + ".log";
    }

    // Create or get existing logger for business type
    std::shared_ptr<logger> createOrGetLogger(BusinessType type) {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!initialized_) {
            throw_spdlog_ex("BusinessLoggerManager: not initialized. Call initialize() first.");
        }

        // Check if logger already exists
        auto it = loggers_.find(type);
        if (it != loggers_.end() && it->second) {
            return it->second;
        }

        // Create new logger
        auto logger_name = getLoggerName(type);
        auto log_filename = getLogFilename(type);

        // Create rotating file sink
        auto sink = std::make_shared<sinks::rotating_file_sink_mt>(
            log_filename, max_file_size_, max_files_, false);

        // Create logger with the sink
        auto new_logger = std::make_shared<logger>(logger_name, sink);
        new_logger->set_level(log_level_);

        // Store and return
        loggers_[type] = new_logger;
        return new_logger;
    }

private:
    mutable std::mutex mutex_;
    std::string base_dir_;
    bool initialized_ = false;
    size_t max_file_size_ = DEFAULT_MAX_FILE_SIZE;
    size_t max_files_ = DEFAULT_MAX_FILES;
    level::level_enum log_level_ = level::info;
    std::unordered_map<BusinessType, std::shared_ptr<logger>> loggers_;
};

// Convenience functions for direct logging

// Log message to specific business logger
template <typename... Args>
void businessLog(BusinessType type,
                 level::level_enum lvl,
                 format_string_t<Args...> fmt,
                 Args&&... args) {
    auto logger = BusinessLoggerManager::getInstance().getLogger(type);
    if (logger) {
        logger->log(lvl, fmt, std::forward<Args>(args)...);
    }
}

// Business-specific trace log
template <typename... Args>
void businessTrace(BusinessType type, format_string_t<Args...> fmt, Args&&... args) {
    businessLog(type, level::trace, fmt, std::forward<Args>(args)...);
}

// Business-specific debug log
template <typename... Args>
void businessDebug(BusinessType type, format_string_t<Args...> fmt, Args&&... args) {
    businessLog(type, level::debug, fmt, std::forward<Args>(args)...);
}

// Business-specific info log
template <typename... Args>
void businessInfo(BusinessType type, format_string_t<Args...> fmt, Args&&... args) {
    businessLog(type, level::info, fmt, std::forward<Args>(args)...);
}

// Business-specific warn log
template <typename... Args>
void businessWarn(BusinessType type, format_string_t<Args...> fmt, Args&&... args) {
    businessLog(type, level::warn, fmt, std::forward<Args>(args)...);
}

// Business-specific error log
template <typename... Args>
void businessError(BusinessType type, format_string_t<Args...> fmt, Args&&... args) {
    businessLog(type, level::err, fmt, std::forward<Args>(args)...);
}

// Business-specific critical log
template <typename... Args>
void businessCritical(BusinessType type, format_string_t<Args...> fmt, Args&&... args) {
    businessLog(type, level::critical, fmt, std::forward<Args>(args)...);
}

// Convenience macros for business logging
#define SPDLOG_BUSINESS_LOG(business_type, level, ...) \
    spdlog::businessLog(business_type, level, __VA_ARGS__)

#define SPDLOG_BUSINESS_TRACE(business_type, ...) \
    spdlog::businessTrace(business_type, __VA_ARGS__)

#define SPDLOG_BUSINESS_DEBUG(business_type, ...) \
    spdlog::businessDebug(business_type, __VA_ARGS__)

#define SPDLOG_BUSINESS_INFO(business_type, ...) \
    spdlog::businessInfo(business_type, __VA_ARGS__)

#define SPDLOG_BUSINESS_WARN(business_type, ...) \
    spdlog::businessWarn(business_type, __VA_ARGS__)

#define SPDLOG_BUSINESS_ERROR(business_type, ...) \
    spdlog::businessError(business_type, __VA_ARGS__)

#define SPDLOG_BUSINESS_CRITICAL(business_type, ...) \
    spdlog::businessCritical(business_type, __VA_ARGS__)

}  // namespace spdlog
