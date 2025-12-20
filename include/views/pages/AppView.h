/**
 * @file AppView.h
 * @brief Base app view placeholder for navigation testing - MVC View Layer
 * 
 * Simple placeholder view that displays the app name.
 * Used for testing navigation before app implementations are complete.
 */

#ifndef APP_VIEW_H
#define APP_VIEW_H

#include "controllers/NavigationController.h"
#include "config/Config.h"

/**
 * @class AppView
 * @brief Placeholder view for apps
 * 
 * Features:
 * - Displays app name
 * - Shows "Coming Soon" message
 * - Tap anywhere to go back
 */
class AppView : public PageView {
public:
    /**
     * @brief Constructor
     * @param appName Name of the app to display
     */
    explicit AppView(const char* appName);

    /**
     * @brief Destructor
     */
    ~AppView();

    // PageView interface
    void onEnter() override;
    void onExit() override;
    void update() override;
    void render() override;
    void handleTouch(TouchEvent event) override;
    const char* getName() const override { return m_appName; }

private:
    char m_appName[32];
};

// Factory functions for common apps
PageView* createSettingsView();
PageView* createSpotifyView();
PageView* createSlackView();
PageView* createHomeAssistantView();

#endif // APP_VIEW_H

