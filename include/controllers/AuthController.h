/**
 * @file AuthController.h
 * @brief Authentication controller for PIN-based login - MVC Controller Layer
 * 
 * Coordinates authentication flow between views and AuthService.
 * Handles PIN validation, lockout management, and session state.
 */

#ifndef AUTH_CONTROLLER_H
#define AUTH_CONTROLLER_H

#include <Arduino.h>
#include "models/UserSession.h"
#include "services/AuthService.h"
#include "config/Config.h"

/**
 * @class AuthController
 * @brief Singleton controller for authentication operations
 * 
 * Features:
 * - PIN validation with lockout
 * - Session management
 * - User authentication state tracking
 * - Coordinates between views and service layer
 */
class AuthController {
public:
    /**
     * @brief Get singleton instance
     */
    static AuthController& getInstance();

    /**
     * @brief Initialize controller
     * @return true if successful
     */
    bool init();

    // ========================================
    // Authentication
    // ========================================
    
    /**
     * @brief Validate user PIN
     * @param userId User ID
     * @param pin 4-digit PIN string
     * @return true if PIN is correct and login successful
     */
    bool validatePin(int userId, const char* pin);
    
    /**
     * @brief Check if user is currently authenticated
     * @return true if authenticated
     */
    bool isAuthenticated() const;
    
    /**
     * @brief Get authenticated user ID
     * @return User ID or -1 if not authenticated
     */
    int getAuthenticatedUserId() const;
    
    /**
     * @brief Logout current user
     */
    void logout();

    // ========================================
    // Lockout Management
    // ========================================
    
    /**
     * @brief Check if user is locked out
     * @param userId User ID
     * @return true if locked
     */
    bool isLocked(int userId) const;
    
    /**
     * @brief Get remaining lockout seconds
     * @param userId User ID
     * @return Seconds remaining, 0 if not locked
     */
    int getRemainingLockSeconds(int userId) const;
    
    /**
     * @brief Record failed PIN attempt
     * @param userId User ID
     */
    void recordFailedAttempt(int userId);
    
    /**
     * @brief Clear failed attempts (on successful login)
     * @param userId User ID
     */
    void clearFailedAttempts(int userId);
    
    /**
     * @brief Get number of failed attempts
     * @param userId User ID
     * @return Number of failed attempts
     */
    int getFailedAttempts(int userId) const;

    // ========================================
    // Session Management
    // ========================================
    
    /**
     * @brief Start authenticated session
     * @param userId User ID
     */
    void startSession(int userId);
    
    /**
     * @brief End current session
     */
    void endSession();
    
    /**
     * @brief Check if session has expired
     * @return true if expired
     */
    bool isSessionExpired() const;
    
    /**
     * @brief Refresh session (reset inactivity timer)
     */
    void refreshSession();
    
    /**
     * @brief Get session reference
     * @return Reference to current session
     */
    UserSession& getSession() { return m_session; }
    
    /**
     * @brief Check if session has timed out and logout if so
     * @note Call this periodically from main loop
     */
    void checkSessionTimeout();

private:
    AuthController();
    ~AuthController();
    AuthController(const AuthController&) = delete;
    AuthController& operator=(const AuthController&) = delete;

    UserSession m_session;
    bool m_initialized;
    
    static const int MAX_ATTEMPTS = MAX_PIN_ATTEMPTS;
    static const unsigned long LOCKOUT_MS = LOCKOUT_DURATION_MS;
};

#endif // AUTH_CONTROLLER_H

