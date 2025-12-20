/**
 * @file SystemHealth.cpp
 * @brief Implementation of SystemHealth
 */

#include "utils/SystemHealth.h"
#include <string.h>

SystemHealth& SystemHealth::getInstance() {
    static SystemHealth instance;
    return instance;
}

SystemHealth::SystemHealth()
    : m_componentCount(0)
    , m_bootStartTime(millis()) {
    memset(m_components, 0, sizeof(m_components));
}

SystemHealth::~SystemHealth() {
}

int SystemHealth::findComponent(const char* name) const {
    for (int i = 0; i < m_componentCount; i++) {
        if (strcmp(m_components[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int SystemHealth::addComponent(const char* name) {
    if (m_componentCount >= MAX_COMPONENTS) {
        return -1;
    }

    int idx = m_componentCount++;
    m_components[idx].name = name;
    m_components[idx].status = HealthStatus::PENDING;
    m_components[idx].lastError = nullptr;
    m_components[idx].initTime = 0;
    return idx;
}

void SystemHealth::markInitializing(const char* component) {
    int idx = findComponent(component);
    if (idx == -1) {
        idx = addComponent(component);
    }

    if (idx >= 0) {
        m_components[idx].status = HealthStatus::INITIALIZING;
        m_components[idx].initTime = millis();
    }
}

void SystemHealth::markHealthy(const char* component) {
    int idx = findComponent(component);
    if (idx == -1) {
        idx = addComponent(component);
    }

    if (idx >= 0) {
        m_components[idx].status = HealthStatus::HEALTHY;
        m_components[idx].lastError = nullptr;
    }
}

void SystemHealth::markFailed(const char* component, const char* reason) {
    int idx = findComponent(component);
    if (idx == -1) {
        idx = addComponent(component);
    }

    if (idx >= 0) {
        m_components[idx].status = HealthStatus::FAILED;
        m_components[idx].lastError = reason;
    }
}

void SystemHealth::markTimeout(const char* component) {
    int idx = findComponent(component);
    if (idx == -1) {
        idx = addComponent(component);
    }

    if (idx >= 0) {
        m_components[idx].status = HealthStatus::TIMEOUT;
        m_components[idx].lastError = "Initialization timeout";
    }
}

void SystemHealth::markDegraded(const char* component, const char* reason) {
    int idx = findComponent(component);
    if (idx == -1) {
        idx = addComponent(component);
    }

    if (idx >= 0) {
        m_components[idx].status = HealthStatus::DEGRADED;
        m_components[idx].lastError = reason;
    }
}

HealthStatus SystemHealth::getStatus(const char* component) const {
    int idx = findComponent(component);
    if (idx >= 0) {
        return m_components[idx].status;
    }
    return HealthStatus::PENDING;
}

bool SystemHealth::isHealthy(const char* component) const {
    return getStatus(component) == HealthStatus::HEALTHY;
}

bool SystemHealth::allHealthy() const {
    for (int i = 0; i < m_componentCount; i++) {
        if (m_components[i].status != HealthStatus::HEALTHY &&
            m_components[i].status != HealthStatus::PENDING) {
            return false;
        }
    }
    return true;
}

const char* SystemHealth::statusToString(HealthStatus status) const {
    switch (status) {
        case HealthStatus::PENDING:      return "PENDING";
        case HealthStatus::INITIALIZING: return "INIT...";
        case HealthStatus::HEALTHY:      return "✓ OK";
        case HealthStatus::DEGRADED:     return "⚠ DEGRADED";
        case HealthStatus::FAILED:       return "✗ FAILED";
        case HealthStatus::TIMEOUT:      return "⏱ TIMEOUT";
        default:                         return "UNKNOWN";
    }
}

void SystemHealth::printComponentStatus(const char* component) {
    int idx = findComponent(component);
    if (idx < 0) {
        Serial.printf("[%s] Status: NOT FOUND\n", component);
        return;
    }

    Serial.printf("[%-20s] Status: %-12s", component, statusToString(m_components[idx].status));
    if (m_components[idx].lastError) {
        Serial.printf(" - %s", m_components[idx].lastError);
    }
    Serial.printf("\n");
}

void SystemHealth::printFullReport() {
    uint32_t bootTime = millis() - m_bootStartTime;

    Serial.println("\n========================================");
    Serial.println("SYSTEM HEALTH REPORT");
    Serial.println("========================================");
    Serial.printf("Boot time: %u ms\n", bootTime);
    Serial.printf("Components: %d/%d\n\n", m_componentCount, MAX_COMPONENTS);

    for (int i = 0; i < m_componentCount; i++) {
        Serial.printf("%-20s | %-12s",
                      m_components[i].name,
                      statusToString(m_components[i].status));
        if (m_components[i].lastError) {
            Serial.printf(" | %s", m_components[i].lastError);
        }
        Serial.printf("\n");
    }

    Serial.println("========================================\n");
}
