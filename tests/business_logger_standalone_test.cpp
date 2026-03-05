//
// Standalone business logger test (no external test framework dependency)
//

#include <spdlog/business_logger.h>
#include <spdlog/spdlog.h>

#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <atomic>
#include <string>

// Simple test framework
int g_tests_passed = 0;
int g_tests_failed = 0;

#define TEST(name) void test_##name()
#define RUN_TEST(name) run_test(#name, test_##name)

void run_test(const char* name, void (*test_func)()) {
    try {
        std::cout << "[RUN] " << name << " ... ";
        test_func();
        std::cout << "PASSED" << std::endl;
        g_tests_passed++;
    } catch (const std::exception& e) {
        std::cout << "FAILED: " << e.what() << std::endl;
        g_tests_failed++;
    } catch (...) {
        std::cout << "FAILED: unknown exception" << std::endl;
        g_tests_failed++;
    }
}

#define ASSERT_TRUE(expr) \
    if (!(expr)) { \
        throw std::runtime_error("Assertion failed: " #expr); \
    }

#define ASSERT_FALSE(expr) ASSERT_TRUE(!(expr))
#define ASSERT_EQ(a, b) ASSERT_TRUE((a) == (b))
#define ASSERT_NE(a, b) ASSERT_TRUE((a) != (b))
#define ASSERT_THROW(expr) \
    try { \
        expr; \
        throw std::runtime_error("Expected exception not thrown: " #expr); \
    } catch (...) {}

// Test initialization
TEST(initialization) {
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    ASSERT_TRUE(spdlog::BusinessLoggerManager::getInstance().isInitialized());
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test basic logging
TEST(basic_logging) {
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    
    auto logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);
    ASSERT_NE(logger, nullptr);
    
    logger->trace("Test trace");
    logger->debug("Test debug");
    logger->info("Test info");
    logger->warn("Test warn");
    logger->error("Test error");
    logger->critical("Test critical");
    
    logger->flush();
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test direct API
TEST(direct_api) {
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    
    spdlog::businessTrace(spdlog::BusinessType::ScreenRecord, "Trace: {}", 1);
    spdlog::businessDebug(spdlog::BusinessType::DesktopOpen, "Debug: {}", 2);
    spdlog::businessInfo(spdlog::BusinessType::KeyboardRecord, "Info: {}", 3);
    spdlog::businessWarn(spdlog::BusinessType::SoundRecord, "Warn: {}", 4);
    spdlog::businessError(spdlog::BusinessType::ScreenRecord, "Error: {}", 5);
    spdlog::businessCritical(spdlog::BusinessType::DesktopOpen, "Critical: {}", 6);
    
    spdlog::BusinessLoggerManager::getInstance().flushAll();
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test macros
TEST(macros) {
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    
    SPDLOG_BUSINESS_TRACE(spdlog::BusinessType::ScreenRecord, "Macro trace: {}", 100);
    SPDLOG_BUSINESS_DEBUG(spdlog::BusinessType::DesktopOpen, "Macro debug: {}", 200);
    SPDLOG_BUSINESS_INFO(spdlog::BusinessType::KeyboardRecord, "Macro info: {}", 300);
    SPDLOG_BUSINESS_WARN(spdlog::BusinessType::SoundRecord, "Macro warn: {}", 400);
    SPDLOG_BUSINESS_ERROR(spdlog::BusinessType::ScreenRecord, "Macro error: {}", 500);
    SPDLOG_BUSINESS_CRITICAL(spdlog::BusinessType::DesktopOpen, "Macro critical: {}", 600);
    
    spdlog::BusinessLoggerManager::getInstance().flushAll();
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test log level configuration
TEST(log_level_config) {
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    
    // Set global level first
    spdlog::BusinessLoggerManager::getInstance().setLevel(spdlog::level::debug);
    
    // Get logger - should have debug level
    auto logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);
    ASSERT_EQ(logger->level(), spdlog::level::debug);
    
    // Get sound logger first, then set specific level
    auto sound_logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::SoundRecord);
    
    // Now set specific level for sound logger
    spdlog::BusinessLoggerManager::getInstance().setLevel(
        spdlog::BusinessType::SoundRecord, spdlog::level::warn);
    
    ASSERT_EQ(sound_logger->level(), spdlog::level::warn);
    
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test file rotation configuration
TEST(file_rotation_config) {
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    
    spdlog::BusinessLoggerManager::getInstance().setMaxFileSize(10 * 1024 * 1024);
    spdlog::BusinessLoggerManager::getInstance().setMaxFiles(5);
    
    auto logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);
    ASSERT_NE(logger, nullptr);
    
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test single-threaded performance
TEST(single_thread_performance) {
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
    
    std::cout << "(" << message_count << " messages in " << duration.count() << " ms) ";
    
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test multi-threaded logging
TEST(multi_thread_logging) {
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    
    const int thread_count = 4;
    const int messages_per_thread = 250;
    std::atomic<int> total_messages{0};
    
    std::vector<std::thread> threads;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int t = 0; t < thread_count; ++t) {
        threads.emplace_back([t, messages_per_thread, &total_messages]() {
            spdlog::BusinessType type;
            switch (t % 4) {
                case 0: type = spdlog::BusinessType::ScreenRecord; break;
                case 1: type = spdlog::BusinessType::DesktopOpen; break;
                case 2: type = spdlog::BusinessType::KeyboardRecord; break;
                default: type = spdlog::BusinessType::SoundRecord; break;
            }
            
            for (int i = 0; i < messages_per_thread; ++i) {
                spdlog::businessInfo(type, "Thread {} message {}: {}", t, i, "test data");
                total_messages++;
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    spdlog::BusinessLoggerManager::getInstance().flushAll();
    
    ASSERT_EQ(total_messages, thread_count * messages_per_thread);
    
    std::cout << "(" << total_messages << " messages from " << thread_count 
              << " threads in " << duration.count() << " ms) ";
    
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test concurrent access to same business
TEST(concurrent_same_business) {
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    
    const int thread_count = 8;
    const int messages_per_thread = 125;
    std::atomic<int> total_messages{0};
    
    std::vector<std::thread> threads;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int t = 0; t < thread_count; ++t) {
        threads.emplace_back([t, messages_per_thread, &total_messages]() {
            for (int i = 0; i < messages_per_thread; ++i) {
                spdlog::businessInfo(spdlog::BusinessType::ScreenRecord,
                                     "Concurrent thread {} message {}", t, i);
                total_messages++;
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    spdlog::BusinessLoggerManager::getInstance().flushAll();
    
    ASSERT_EQ(total_messages, thread_count * messages_per_thread);
    
    std::cout << "(" << total_messages << " messages from " << thread_count 
              << " threads in " << duration.count() << " ms) ";
    
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test mixed usage
TEST(mixed_usage) {
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    
    auto logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);
    
    logger->info("Direct logger message");
    spdlog::businessInfo(spdlog::BusinessType::ScreenRecord, "API message");
    SPDLOG_BUSINESS_INFO(spdlog::BusinessType::ScreenRecord, "Macro message");
    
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
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

// Test not initialized error
TEST(not_initialized_error) {
    spdlog::BusinessLoggerManager::getInstance().shutdown();
    ASSERT_THROW(spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord));
}

// Test all business types
TEST(all_business_types) {
    spdlog::BusinessLoggerManager::getInstance().initialize("logs/test_business");
    
    spdlog::businessInfo(spdlog::BusinessType::ScreenRecord, "Screen recording started");
    spdlog::businessInfo(spdlog::BusinessType::DesktopOpen, "Desktop opened");
    spdlog::businessInfo(spdlog::BusinessType::KeyboardRecord, "Keyboard recording started");
    spdlog::businessInfo(spdlog::BusinessType::SoundRecord, "Sound recording started");
    
    auto screen_logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::ScreenRecord);
    auto desktop_logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::DesktopOpen);
    auto keyboard_logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::KeyboardRecord);
    auto sound_logger = spdlog::BusinessLoggerManager::getInstance().getLogger(
        spdlog::BusinessType::SoundRecord);
    
    ASSERT_NE(screen_logger, nullptr);
    ASSERT_NE(desktop_logger, nullptr);
    ASSERT_NE(keyboard_logger, nullptr);
    ASSERT_NE(sound_logger, nullptr);
    
    ASSERT_EQ(screen_logger->name(), "business_screen_record");
    ASSERT_EQ(desktop_logger->name(), "business_desktop_open");
    ASSERT_EQ(keyboard_logger->name(), "business_keyboard_record");
    ASSERT_EQ(sound_logger->name(), "business_sound_record");
    
    spdlog::BusinessLoggerManager::getInstance().flushAll();
    spdlog::BusinessLoggerManager::getInstance().shutdown();
}

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "Business Logger Standalone Test" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;
    
    RUN_TEST(initialization);
    RUN_TEST(basic_logging);
    RUN_TEST(direct_api);
    RUN_TEST(macros);
    RUN_TEST(log_level_config);
    RUN_TEST(file_rotation_config);
    RUN_TEST(single_thread_performance);
    RUN_TEST(multi_thread_logging);
    RUN_TEST(concurrent_same_business);
    RUN_TEST(mixed_usage);
    RUN_TEST(not_initialized_error);
    RUN_TEST(all_business_types);
    
    std::cout << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Results: " << g_tests_passed << " passed, " << g_tests_failed << " failed" << std::endl;
    std::cout << "========================================" << std::endl;
    
    return g_tests_failed > 0 ? 1 : 0;
}
