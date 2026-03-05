//
// Business logger tests for spdlog
//

#include <spdlog/business_logger.h>
#include "includes.h"
#include "utils.h"

#include <thread>
#include <vector>
#include <chrono>
#include <atomic>
#include <filesystem>

// Test initialization
TEST_CASE("business_logger - initialization", "[business_logger]") {
    // Initialize with test directory
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    REQUIRE(spdlog::BusinessLoggerManager::getInstance().isInitialized() == true);

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test basic logging functionality
TEST_CASE("business_logger - basic logging", "[business_logger]") {
    // Initialize
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");

    // Get logger for screen recording
    auto logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);
    REQUIRE(logger != nullptr);

    // Test different log levels
    logger->trace("Test trace message");
    logger->debug("Test debug message");
    logger->info("Test info message");
    logger->warn("Test warning message");
    logger->error("Test error message");
    logger->critical("Test critical message");

    // Flush to ensure messages are written
    logger->flush();

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test direct API functions
TEST_CASE("business_logger - direct API", "[business_logger]") {
    // Initialize
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");

    // Test all business types with direct API
    spdlog::businessTrace(spdlog::BusinessType::ScreenRecord, "Screen trace: {}", 1);
    spdlog::businessDebug(spdlog::BusinessType::DesktopOpen, "Desktop debug: {}", 2);
    spdlog::businessInfo(spdlog::BusinessType::KeyboardRecord, "Keyboard info: {}", 3);
    spdlog::businessWarn(spdlog::BusinessType::SoundRecord, "Sound warn: {}", 4);
    spdlog::businessError(spdlog::BusinessType::ScreenRecord, "Screen error: {}", 5);
    spdlog::businessCritical(spdlog::BusinessType::DesktopOpen, "Desktop critical: {}", 6);

    // Flush all
    spdlog::BusinessLoggerManager::getInstance().flushAll();

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test macro usage
TEST_CASE("business_logger - macros", "[business_logger]") {
    // Initialize
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");

    // Test macros for all business types
    SPDLOG_BUSINESS_TRACE(spdlog::BusinessType::ScreenRecord, "Macro trace: {}", 100);
    SPDLOG_BUSINESS_DEBUG(spdlog::BusinessType::DesktopOpen, "Macro debug: {}", 200);
    SPDLOG_BUSINESS_INFO(spdlog::BusinessType::KeyboardRecord, "Macro info: {}", 300);
    SPDLOG_BUSINESS_WARN(spdlog::BusinessType::SoundRecord, "Macro warn: {}", 400);
    SPDLOG_BUSINESS_ERROR(spdlog::BusinessType::ScreenRecord, "Macro error: {}", 500);
    SPDLOG_BUSINESS_CRITICAL(spdlog::BusinessType::DesktopOpen, "Macro critical: {}", 600);

    // Flush all
    spdlog::BusinessLoggerManager::getInstance().flushAll();

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test log level configuration
TEST_CASE("business_logger - log level configuration", "[business_logger]") {
    // Initialize
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");

    // Set global log level to debug
    spdlog::BusinessLoggerManager::getInstance().setLevel(spdlog::level::debug);

    // Get logger and verify level
    auto logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);
    REQUIRE(logger->level() == spdlog::level::debug);

    // Set specific log level for one business type
    spdlog::BusinessLoggerManager::getInstance().setLevel(
        spdlog::BusinessType::SoundRecord, spdlog::level::warn);

    auto sound_logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::SoundRecord);
    REQUIRE(sound_logger->level() == spdlog::level::warn);

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test file rotation configuration
TEST_CASE("business_logger - file rotation configuration", "[business_logger]") {
    // Initialize
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");

    // Set custom max file size (10MB)
    spdlog::BusinessLoggerManager::getInstance().setMaxFileSize(10 * 1024 * 1024);

    // Set custom max files (5)
    spdlog::BusinessLoggerManager::getInstance().setMaxFiles(5);

    // Create a logger to verify configuration is applied
    auto logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);
    REQUIRE(logger != nullptr);

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test single-threaded logging performance
TEST_CASE("business_logger - single thread performance", "[business_logger]") {
    // Initialize
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");

    const int message_count = 1000;
    auto logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < message_count; ++i) {
        logger->info("Single thread message {}: {}", i, "test data");
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    logger->flush();

    INFO("Single thread: " << message_count << " messages in " << duration.count() << " ms");

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test multi-threaded logging
TEST_CASE("business_logger - multi thread logging", "[business_logger]") {
    // Initialize
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");

    const int thread_count = 4;
    const int messages_per_thread = 250;
    std::atomic<int> total_messages{0};

    std::vector<std::thread> threads;

    auto start = std::chrono::high_resolution_clock::now();

    // Create threads for different business types
    for (int t = 0; t < thread_count; ++t) {
        threads.emplace_back([t, messages_per_thread, &total_messages]() {
            spdlog::BusinessType type;
            switch (t % 4) {
                case 0:
                    type = spdlog::BusinessType::ScreenRecord;
                    break;
                case 1:
                    type = spdlog::BusinessType::DesktopOpen;
                    break;
                case 2:
                    type = spdlog::BusinessType::KeyboardRecord;
                    break;
                default:
                    type = spdlog::BusinessType::SoundRecord;
                    break;
            }

            for (int i = 0; i < messages_per_thread; ++i) {
                spdlog::businessInfo(type, "Thread {} message {}: {}", t, i, "test data");
                total_messages++;
            }
        });
    }

    // Wait for all threads to complete
    for (auto& t : threads) {
        t.join();
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    // Flush all loggers
    spdlog::BusinessLoggerManager::getInstance().flushAll();

    REQUIRE(total_messages == thread_count * messages_per_thread);

    INFO("Multi thread: " << total_messages << " messages from " << thread_count
                           << " threads in " << duration.count() << " ms");

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test concurrent access to same business logger
TEST_CASE("business_logger - concurrent same business", "[business_logger]") {
    // Initialize
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");

    const int thread_count = 8;
    const int messages_per_thread = 125;
    std::atomic<int> total_messages{0};

    std::vector<std::thread> threads;

    auto start = std::chrono::high_resolution_clock::now();

    // All threads use the same business type
    for (int t = 0; t < thread_count; ++t) {
        threads.emplace_back([t, messages_per_thread, &total_messages]() {
            for (int i = 0; i < messages_per_thread; ++i) {
                spdlog::businessInfo(spdlog::BusinessType::ScreenRecord,
                                     "Concurrent thread {} message {}", t, i);
                total_messages++;
            }
        });
    }

    // Wait for all threads to complete
    for (auto& t : threads) {
        t.join();
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    // Flush all loggers
    spdlog::BusinessLoggerManager::getInstance().flushAll();

    REQUIRE(total_messages == thread_count * messages_per_thread);

    INFO("Concurrent same business: " << total_messages << " messages from " << thread_count
                                       << " threads in " << duration.count() << " ms");

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test mixed usage (API and direct logger access)
TEST_CASE("business_logger - mixed usage", "[business_logger]") {
    // Initialize
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");

    // Use both API styles
    auto logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);

    // Direct logger access
    logger->info("Direct logger message 1");

    // API access
    spdlog::businessInfo(spdlog::BusinessType::ScreenRecord, "API message 1");

    // Macro access
    SPDLOG_BUSINESS_INFO(spdlog::BusinessType::ScreenRecord, "Macro message 1");

    // Mix in multi-threaded context
    std::vector<std::thread> threads;

    for (int i = 0; i < 4; ++i) {
        threads.emplace_back([i]() {
            if (i % 2 == 0) {
                auto log = spdlog::BusinessLoggerManager::getInstance().getLogger(
                    spdlog::BusinessType::DesktopOpen);
                log->info("Thread {} using direct logger", i);
            } else {
                spdlog::businessInfo(spdlog::BusinessType::DesktopOpen,
                                     "Thread {} using API", i);
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    spdlog::BusinessLoggerManager::getInstance().flushAll();

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test error handling - not initialized
TEST_CASE("business_logger - not initialized error", "[business_logger]") {
    // Ensure manager is shut down
    spdlog::BusinessLoggerManager::getInstance().shutdown();

    // Trying to get logger without initialization should throw
    REQUIRE_THROWS(spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord));
}

// Test all business types
TEST_CASE("business_logger - all business types", "[business_logger]") {
    // Initialize
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");

    // Test all four business types
    spdlog::businessInfo(spdlog::BusinessType::ScreenRecord, "Screen recording started");
    spdlog::businessInfo(spdlog::BusinessType::DesktopOpen, "Desktop opened");
    spdlog::businessInfo(spdlog::BusinessType::KeyboardRecord, "Keyboard recording started");
    spdlog::businessInfo(spdlog::BusinessType::SoundRecord, "Sound recording started");

    // Get all loggers
    auto screen_logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);
    auto desktop_logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::DesktopOpen);
    auto keyboard_logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::KeyboardRecord);
    auto sound_logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::SoundRecord);

    // Verify all loggers are created
    REQUIRE(screen_logger != nullptr);
    REQUIRE(desktop_logger != nullptr);
    REQUIRE(keyboard_logger != nullptr);
    REQUIRE(sound_logger != nullptr);

    // Verify logger names
    REQUIRE(screen_logger->name() == "business_screen_record");
    REQUIRE(desktop_logger->name() == "business_desktop_open");
    REQUIRE(keyboard_logger->name() == "business_keyboard_record");
    REQUIRE(sound_logger->name() == "business_sound_record");

    spdlog::BusinessLoggerManager::getInstance().flushAll();

    // Cleanup
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}
