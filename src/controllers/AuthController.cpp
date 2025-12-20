/**
 * @file AuthController.cpp
 * @brief Implementation of AuthController
 */

#include "controllers/AuthController.h"
#include "services/AuthService.h"
#include "controllers/NavigationController.h"

AuthController& AuthController::getInstance() {
    static AuthController instance;
    return instance;
}

AuthController::AuthController()
    : m_session()
    , m_initialized(false) {
}

AuthController::~AuthController() {
}

bool AuthController::init() {
    if (m_initialized) {
        return true;
    }
    
    DEBUG_PRINTLN("[AuthController] Initializing...");
    
    // Ensure AuthService is initialized
    if (!AuthService::getInstance().init()) {
        DEBUG_PRINTLN("[AuthController] Failed to initialize AuthService");
        return false;
    }
    
    m_initialized = true;
    DEBUG_PRINTLN("[AuthController] Initialized successfully");
    return true;
}

// ========================================
// Authentication
// ========================================

bool AuthController::validatePin(int userId, const char* pin) {
    DEBUG_PRINTF("[AuthController] Validating PIN for user %d\n", userId);
    
    // Check lockout
    if (isLocked(userId)) {
        int remaining = getRemainingLockSeconds(userId);
        DEBUG_PRINTF("[AuthController] User locked out for %d seconds\n", remaining);
        return false;
    }
    
    // Validate via service
    bool valid = AuthService::getInstance().validatePin(userId, pin);
    
    if (valid) {
        DEBUG_PRINTLN("[AuthController] PIN valid, logging in...");
        
        // Login user
        if (AuthService::getInstance().login(userId)) {
            startSession(userId);
            DEBUG_PRINTLN("[AuthController] Login successful");
            return true;
        } else {
            DEBUG_PRINTLN("[AuthController] Login failed after PIN validation");
            return false;
        }
    } else {
        DEBUG_PRINTLN("[AuthController] PIN invalid");
        recordFailedAttempt(userId);
        return false;
    }
}

bool AuthController::isAuthenticated() const {
    return AuthService::getInstance().isAuthenticated() && m_session.isValid();
}

int AuthController::getAuthenticatedUserId() const {
    if (isAuthenticated()) {
        return m_session.getUserId();
    }
    return -1;
}

void AuthController::logout() {
    DEBUG_PRINTLN("[AuthController] Logging out...");
    
    endSession();
    AuthService::getInstance().logout();
    
    DEBUG_PRINTLN("[AuthController] Logout complete");
}

// ========================================
// Lockout Management
// ========================================

bool AuthController::isLocked(int userId) const {
    return m_session.isLocked();
}

int AuthController::getRemainingLockSeconds(int userId) const {
    return m_session.getRemainingLockSeconds();
}

void AuthController::recordFailedAttempt(int userId) {
    bool locked = m_session.recordFailedAttempt();
    
    if (locked) {
        DEBUG_PRINTF("[AuthController] User %d locked out after %d attempts\n", 
                     userId, m_session.getFailedAttempts());
    }
}

void AuthController::clearFailedAttempts(int userId) {
    m_session.clearFailedAttempts();
}

int AuthController::getFailedAttempts(int userId) const {
    return m_session.getFailedAttempts();
}

// ========================================
// Session Management
// ========================================

void AuthController::startSession(int userId) {
    m_session.start(userId);
    DEBUG_PRINTF("[AuthController] Session started for user %d\n", userId);
}

void AuthController::endSession() {
    m_session.end();
    DEBUG_PRINTLN("[AuthController] Session ended");
}

bool AuthController::isSessionExpired() const {
    return m_session.isExpired();
}

void AuthController::refreshSession() {
    m_session.refresh();
}

// ========================================
// Session timeout handling
// ========================================

void AuthController::checkSessionTimeout() {
    if (isAuthenticated() && isSessionExpired()) {
        DEBUG_PRINTLN("[AuthController] Session expired - logging out");
        logout();
    }
}

