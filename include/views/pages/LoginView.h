/**
 * @file LoginView.h
 * @brief Login page view with user profile and PIN entry trigger - MVC View Layer
 * 
 * Displays user profile image centered on screen with username below.
 * Tapping the profile navigates to PIN entry view.
 * Part of MVC architecture - View layer (page).
 */

#ifndef LOGIN_VIEW_H
#define LOGIN_VIEW_H

#include "controllers/NavigationController.h"
#include "services/DatabaseService.h"
#include "services/AuthService.h"
#include "models/User.h"
#include "utils/SvgLoader.h"

/**
 * @class LoginView
 * @brief User login page with profile display
 * 
 * Features:
 * - Circular profile image centered on screen
 * - Username displayed below image
 * - Fallback icon when no profile image
 * - Tap profile to navigate to PIN entry
 */
class LoginView : public PageView {
public:
    /**
     * @brief Constructor
     */
    LoginView();

    /**
     * @brief Destructor
     */
    ~LoginView();

    // PageView interface
    void onEnter() override;
    void onExit() override;
    void update() override;
    void render() override;
    void handleTouch(TouchEvent event) override;
    const char* getName() const override { return "Login"; }

private:
    void loadUserProfile();
    void drawProfileImage();
    void drawUsername();
    void onProfileTapped();
    bool isPointInProfile(int16_t x, int16_t y) const;
    
    User* m_user;
    RenderedIcon* m_profileIcon;
    bool m_useDefaultIcon;
    int m_profileRadius;
    int m_profileCenterX;
    int m_profileCenterY;
};

/**
 * @brief Factory function for LoginView
 * @return Pointer to new LoginView instance
 */
PageView* createLoginView();

#endif // LOGIN_VIEW_H


