/**
 * @file SystemHealth.h
 * @brief System health monitoring and staged initialization
 *
 * Tracks initialization status of each system component.
 * Allows gradual bring-up with detailed diagnostics.
 */

#ifndef SYSTEM_HEALTH_H
#define SYSTEM_HEALTH_H

#include <Arduino.h>
#include "config/Config.h"

enum class HealthStatus {
    PENDING,      // Not yet initialized
    INITIALIZING, // Currently initializing
    HEALTHY,      // Healthy and operational
    DEGRADED,     // Working but with issues
    FAILED,       // Initialization failed
    TIMEOUT       // Timed out during init
};

/**
 * @class SystemHealth
 * @brief Singleton for system health tracking
 */
class SystemHealth {
public:
    static SystemHealth& getInstance();

    // Initialization tracking
    void markInitializing(const char* component);
    void markHealthy(const char* component);
    void markFailed(const char* component, const char* reason = nullptr);
    void markTimeout(const char* component);
    void markDegraded(const char* component, const char* reason = nullptr);

    // Status queries
    HealthStatus getStatus(const char* component) const;
    bool isHealthy(const char* component) const;
    bool allHealthy() const;

    // Reporting
    void printFullReport();
    void printComponentStatus(const char* component);

private:
    SystemHealth();
    ~SystemHealth();

    struct ComponentHealth {
        const char* name;
        HealthStatus status;
        const char* lastError;
        uint32_t initTime;
    };

    static constexpr int MAX_COMPONENTS = 10;
    ComponentHealth m_components[MAX_COMPONENTS];
    int m_componentCount;
    uint32_t m_bootStartTime;

    int findComponent(const char* name) const;
    int addComponent(const char* name);
    const char* statusToString(HealthStatus status) const;
};

// Helper macros for easier logging
#if HEALTH_VERBOSE_LOGGING
    #define HEALTH_INIT(component) do { \
        SystemHealth::getInstance().markInitializing(component); \
        Serial.printf("[HEALTH] Initializing: %s\n", component); \
    } while(0)

    #define HEALTH_OK(component) do { \
        SystemHealth::getInstance().markHealthy(component); \
        Serial.printf("[HEALTH] ✓ %s initialized successfully\n", component); \
    } while(0)

    #define HEALTH_FAIL(component, reason) do { \
        SystemHealth::getInstance().markFailed(component, reason); \
        Serial.printf("[HEALTH] ✗ %s FAILED: %s\n", component, reason); \
    } while(0)

    #define HEALTH_TIMEOUT(component) do { \
        SystemHealth::getInstance().markTimeout(component); \
        Serial.printf("[HEALTH] ⏱ %s TIMEOUT\n", component); \
    } while(0)
#else
    #define HEALTH_INIT(component) SystemHealth::getInstance().markInitializing(component)
    #define HEALTH_OK(component) SystemHealth::getInstance().markHealthy(component)
    #define HEALTH_FAIL(component, reason) SystemHealth::getInstance().markFailed(component, reason)
    #define HEALTH_TIMEOUT(component) SystemHealth::getInstance().markTimeout(component)
#endif

#endif // SYSTEM_HEALTH_H
