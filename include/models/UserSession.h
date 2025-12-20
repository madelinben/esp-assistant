/**
 * @file UserSession.h
 * @brief User session model for authentication state - MVC Model Layer
 * 
 * Tracks authentication state in memory (not persisted to database).
 * Part of MVC architecture - Model layer.
 */

#ifndef USER_SESSION_H
#define USER_SESSION_H

#include <Arduino.h>
#include "config/Config.h"

/**
 * @class UserSession
 * @brief Model representing active user session and authentication state
 * 
 * Features:
 * - Tracks authenticated user ID
 * - Failed attempt counter for lockout
 * - Session timeout management
 * - Lockout state tracking
 */
class UserSession {
public:
    UserSession();
    
    /**
     * @brief Start a new session for a user
     * @param userId The authenticated user ID
     */
    void start(int userId);
    
    /**
     * @brief End the current session (logout)
     */
    void end();
    
    /**
     * @brief Refresh session (reset timeout)
     */
    void refresh();
    
    /**
     * @brief Check if session is valid and not expired
     * @return true if session is valid
     */
    bool isValid() const;
    
    /**
     * @brief Check if session has expired due to inactivity
     * @return true if expired
     */
    bool isExpired() const;
    
    /**
     * @brief Check if user is locked out
     * @return true if locked out
     */
    bool isLocked() const;
    
    /**
     * @brief Get remaining lockout time in seconds
     * @return Seconds until lockout expires, 0 if not locked
     */
    int getRemainingLockSeconds() const;
    
    /**
     * @brief Record a failed authentication attempt
     * @return true if lockout was triggered
     */
    bool recordFailedAttempt();
    
    /**
     * @brief Clear failed attempts counter
     */
    void clearFailedAttempts();
    
    // Getters
    int getUserId() const { return m_userId; }
    bool isAuthenticated() const { return m_isAuthenticated; }
    int getFailedAttempts() const { return m_failedAttempts; }
    unsigned long getAuthenticatedAt() const { return m_authenticatedAt; }
    unsigned long getLastActivityAt() const { return m_lastActivityAt; }
    
private:
    int m_userId;                    // Authenticated user ID (-1 if none)
    bool m_isAuthenticated;          // Current auth state
    unsigned long m_authenticatedAt; // Timestamp of last auth
    unsigned long m_lastActivityAt;  // Timestamp of last activity
    int m_failedAttempts;            // Consecutive wrong PINs
    unsigned long m_lockedUntil;     // Lockout expiry timestamp (0 = not locked)
};

#endif // USER_SESSION_H

