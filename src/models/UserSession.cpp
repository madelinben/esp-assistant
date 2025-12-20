/**
 * @file UserSession.cpp
 * @brief Implementation of UserSession model
 */

#include "models/UserSession.h"

UserSession::UserSession()
    : m_userId(-1)
    , m_isAuthenticated(false)
    , m_authenticatedAt(0)
    , m_lastActivityAt(0)
    , m_failedAttempts(0)
    , m_lockedUntil(0) {
}

void UserSession::start(int userId) {
    m_userId = userId;
    m_isAuthenticated = true;
    m_authenticatedAt = millis();
    m_lastActivityAt = m_authenticatedAt;
    m_failedAttempts = 0;
    m_lockedUntil = 0;
    
    DEBUG_PRINTF("[UserSession] Session started for user %d\n", userId);
}

void UserSession::end() {
    DEBUG_PRINTF("[UserSession] Session ended for user %d\n", m_userId);
    
    m_userId = -1;
    m_isAuthenticated = false;
    m_authenticatedAt = 0;
    m_lastActivityAt = 0;
    // Keep failed attempts for lockout tracking
}

void UserSession::refresh() {
    if (m_isAuthenticated) {
        m_lastActivityAt = millis();
    }
}

bool UserSession::isValid() const {
    return m_isAuthenticated && !isExpired() && !isLocked();
}

bool UserSession::isExpired() const {
    if (!m_isAuthenticated) {
        return true;
    }
    
    unsigned long now = millis();
    unsigned long elapsed = now - m_lastActivityAt;
    
    return elapsed > SESSION_TIMEOUT_MS;
}

bool UserSession::isLocked() const {
    if (m_lockedUntil == 0) {
        return false;
    }
    
    return millis() < m_lockedUntil;
}

int UserSession::getRemainingLockSeconds() const {
    if (!isLocked()) {
        return 0;
    }
    
    unsigned long remaining = m_lockedUntil - millis();
    return (int)(remaining / 1000);
}

bool UserSession::recordFailedAttempt() {
    m_failedAttempts++;
    
    DEBUG_PRINTF("[UserSession] Failed attempt %d/%d\n", 
                 m_failedAttempts, MAX_PIN_ATTEMPTS);
    
    if (m_failedAttempts >= MAX_PIN_ATTEMPTS) {
        // Calculate lockout duration: 30 seconds per attempt over limit
        int extraAttempts = m_failedAttempts - MAX_PIN_ATTEMPTS + 1;
        unsigned long lockoutMs = LOCKOUT_DURATION_MS * extraAttempts;
        m_lockedUntil = millis() + lockoutMs;
        
        DEBUG_PRINTF("[UserSession] Lockout triggered for %lu ms\n", lockoutMs);
        return true;
    }
    
    return false;
}

void UserSession::clearFailedAttempts() {
    m_failedAttempts = 0;
    m_lockedUntil = 0;
    DEBUG_PRINTLN("[UserSession] Failed attempts cleared");
}

