#pragma once

#include <windows.h>
#include <shellapi.h>
#include <cmath>

#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/cocos/draw_nodes/CCDrawNode.h>

#include "oauth.h"

inline std::string formatPercentageString(float value) {
    auto formatted = std::to_string(std::round(value * 100000.f) / 100000.f);
    formatted.erase(formatted.find_last_not_of('0') + 1);
    if (!formatted.empty() && formatted.back() == '.') formatted.pop_back();
    return formatted;
}

/*
 * Draw a compact pill switch with a sliding circular thumb.
 * CCMenuItemToggler handles touch input and swaps between the two states,
 * keeping all existing setting callbacks unchanged.
 */
inline CCNode* createDeafenSwitchState(bool enabled) {
    auto node = CCNode::create();
    node->setContentSize({44.f, 24.f});

    auto drawing = CCDrawNode::create();
    if (!drawing) return node;

    const ccColor4F outline = {0.08f, 0.10f, 0.13f, 0.96f};
    const ccColor4F track = enabled
        ? ccColor4F{0.20f, 0.62f, 0.52f, 0.98f}
        : ccColor4F{0.32f, 0.35f, 0.40f, 0.98f};
    const ccColor4F thumbEdge = {0.10f, 0.12f, 0.15f, 0.98f};
    const ccColor4F thumb = {0.94f, 0.95f, 0.97f, 1.0f};

    drawing->drawSegment({11.f, 12.f}, {33.f, 12.f}, 11.f, outline);
    drawing->drawSegment({11.f, 12.f}, {33.f, 12.f}, 9.2f, track);

    const float thumbX = enabled ? 33.f : 11.f;
    drawing->drawDot({thumbX, 12.f}, 8.2f, thumbEdge);
    drawing->drawDot({thumbX, 12.f}, 7.1f, thumb);

    node->addChild(drawing);
    return node;
}

inline CCMenuItemToggler* createCompactDeafenSwitch(CCObject* target, SEL_MenuHandler callback) {
    auto off = createDeafenSwitchState(false);
    auto on = createDeafenSwitchState(true);
    return CCMenuItemToggler::create(off, on, target, callback);
}

/**
 * Discord OAuth setup popup.
 */
class AuthLayer : public geode::Popup {
public:
    void onClose(CCObject* a) override {
        Popup::onClose(a);
        currentlyInMenu = false;
    }
    static AuthLayer* create() {
        auto ret = new AuthLayer;
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
protected:
    CCLabelBMFont* clientId;
    CCLabelBMFont* clientSecret;
    void openTutorial(CCObject*) {
        ShellExecuteA(nullptr, "open", "https://lynxdeer.com/autodeafen_setup.html", nullptr, nullptr, SW_SHOWNORMAL);
        log::info("opened docs");
    }
    void pasteClientId(CCObject*) {
        std::string paste = helpers::getClipboardText();
        CLIENT_ID = paste;
        Mod::get()->setSavedValue<std::string>("CLIENT_ID", CLIENT_ID);
        clientId->setString(paste.c_str());
    }
    void pasteClientSecret(CCObject*) {
        std::string paste = helpers::getClipboardText();
        CLIENT_SECRET = paste;
        Mod::get()->setSavedValue<std::string>("CLIENT_SECRET", CLIENT_SECRET);
        clientSecret->setString(paste.c_str());
    }
    void done(CCObject* c) {
        oauth::startServer();
        ShellExecuteA(nullptr, "open", ("https://discord.com/oauth2/authorize?client_id=" + CLIENT_ID + "&response_type=code&redirect_uri=http%3A%2F%2Flocalhost%3A8000&scope=rpc.voice.write+rpc").c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        AuthLayer::onClose(c);
    }
    bool init() override {
        if (!geode::Popup::init(300, 240)) return false;
        currentlyInMenu = true;
        CCPoint topMiddle = ccp(m_size.width/2.f, m_size.height);
        auto topLabel = CCLabelBMFont::create("Setup", "goldFont.fnt");
        topLabel->setAnchorPoint({0.5, 0.5});
        topLabel->setScale(1.0f);
        topLabel->setPosition(topMiddle + ccp(0, 5));
        clientId = CCLabelBMFont::create("...", "chatFont-uhd.fnt");
        clientId->setAnchorPoint({0.5, 0.5});
        clientId->setScale(0.5f);
        clientId->setPosition(topMiddle + ccp(0, -60));
        clientSecret = CCLabelBMFont::create("...", "chatFont-uhd.fnt");
        clientSecret->setAnchorPoint({0.5, 0.5});
        clientSecret->setScale(0.5f);
        clientSecret->setPosition(topMiddle + ccp(0, -120));
        auto tutorialButton = CCMenuItemSpriteExtra::create(ButtonSprite::create("Open Tutorial"), this, menu_selector(AuthLayer::openTutorial));
        tutorialButton->setPosition(topMiddle + ccp(0, -30));
        auto pasteClientIdButton = CCMenuItemSpriteExtra::create(ButtonSprite::create("Paste Client ID"), this, menu_selector(AuthLayer::pasteClientId));
        pasteClientIdButton->setPosition(topMiddle + ccp(0, -90));
        auto pasteClientSecretButton = CCMenuItemSpriteExtra::create(ButtonSprite::create("Paste Client Secret"), this, menu_selector(AuthLayer::pasteClientSecret));
        pasteClientSecretButton->setPosition(topMiddle + ccp(0, -150));
        auto doneButton = CCMenuItemSpriteExtra::create(ButtonSprite::create("Next"), this, menu_selector(AuthLayer::done));
        doneButton->setPosition(topMiddle + ccp(0, -200));
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->addChild(topLabel);
        menu->addChild(clientId);
        menu->addChild(clientSecret);
        menu->addChild(tutorialButton);
        menu->addChild(pasteClientIdButton);
        menu->addChild(pasteClientSecretButton);
        menu->addChild(doneButton);
        m_mainLayer->addChild(menu);
        return true;
    }
};

namespace gui {
    inline void openPastingSetup() { AuthLayer::create()->show(); }
    inline void openSetupPopup() {
        oauth::startServer();
        geode::createQuickPopup(
            "AutoDeafen",
            "<cj>AutoDeafen requires some setting-up.</c> <cg>Press 'Open' to open a tutorial link on how to set up autodeafen.</c>",
            "Later", "Open",
            [](auto, bool btn2) {
                if (btn2) {
                    openPastingSetup();
                    ShellExecuteA(nullptr, "open", "https://lynxdeer.xyz/autodeafen_setup.html", nullptr, nullptr, SW_SHOWNORMAL);
                }
            }
        );
    }
}

// this has to go outside of the namespace because otherwise msvc kills itself
class ConfigLayer : public geode::Popup {
public:
    TextInput* percentageInput = nullptr;
    void runSetup(CCObject*) { gui::openSetupPopup(); }
    void toggleEnabled(CCObject*) { DEAFEN_ENABLED = !DEAFEN_ENABLED; }
    void toggleUndeafenDeath(CCObject*) { UNDEAFEN_ON_DEATH = !UNDEAFEN_ON_DEATH; }
    void toggleUndeafenRestart(CCObject*) { UNDEAFEN_ON_RESTART = !UNDEAFEN_ON_RESTART; }
    void toggleUndeafenCompletion(CCObject*) { UNDEAFEN_ON_COMPLETION = !UNDEAFEN_ON_COMPLETION; }
    void onClose(CCObject* a) override {
        Popup::onClose(a);
        if (percentageInput != nullptr && !percentageInput->getString().empty()) {
            DEAFEN_PERCENTAGE = geode::utils::numFromString<float>(percentageInput->getString())
                .ok().value_or(Mod::get()->getSettingValue<float>("default_percentage"));
        }
        currentlyInMenu = false;
    }
    static ConfigLayer* create() {
        auto ret = new ConfigLayer;
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
protected:
    bool init() override {
        // Give the authenticated settings room to breathe; the setup state
        // keeps a shorter popup.
        if (!geode::Popup::init(340, ipc::authenticated ? 300 : 220, "GJ_square01.png")) return false;
        if (m_bgSprite) {
            m_bgSprite->setColor({175, 180, 190});
            m_bgSprite->setOpacity(190); // Semi-transparent graphite panel.
        }
        currentlyInMenu = true;
        this->setKeyboardEnabled(true);

        const float width = m_size.width;
        const float height = m_size.height;
        const CCPoint center = ccp(width / 2.f, height / 2.f);
        const CCPoint top = ccp(width / 2.f, height);

        auto title = CCLabelBMFont::create("AutoDeafen", "goldFont.fnt");
        title->setAnchorPoint({0.5f, 0.5f});
        title->setScale(0.82f);
        title->setColor({220, 225, 235});
        title->setPosition(top + ccp(0.f, -22.f));
        m_mainLayer->addChild(title);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        if (ipc::authenticated) {
            struct SettingRow {
                const char* label;
                bool enabled;
                SEL_MenuHandler callback;
                float y;
            };

            const SettingRow rows[] = {
                {"AutoDeafen", DEAFEN_ENABLED, menu_selector(ConfigLayer::toggleEnabled), height - 66.f},
                {"Undeafen on Death", UNDEAFEN_ON_DEATH, menu_selector(ConfigLayer::toggleUndeafenDeath), height - 110.f},
                {"Undeafen on Restart", UNDEAFEN_ON_RESTART, menu_selector(ConfigLayer::toggleUndeafenRestart), height - 154.f},
                {"Undeafen on Completion", UNDEAFEN_ON_COMPLETION, menu_selector(ConfigLayer::toggleUndeafenCompletion), height - 198.f}
            };

            for (const auto& row : rows) {
                auto label = CCLabelBMFont::create(row.label, "bigFont.fnt");
                label->setAnchorPoint({0.f, 0.5f});
                label->setScale(0.48f);
                label->setColor({238, 245, 255});
                label->setPosition(ccp(34.f, row.y));
                m_mainLayer->addChild(label);

                auto toggle = createCompactDeafenSwitch(this, row.callback);
                toggle->setPosition(ccp(width - 48.f, row.y));
                toggle->setScale(0.85f);
                toggle->toggle(row.enabled);
                menu->addChild(toggle);

            }

            auto percentLabel = CCLabelBMFont::create("Deafen at", "bigFont.fnt");
            percentLabel->setAnchorPoint({0.f, 0.5f});
            percentLabel->setScale(0.52f);
            percentLabel->setColor({205, 210, 220});
            percentLabel->setPosition(ccp(34.f, 48.f));
            m_mainLayer->addChild(percentLabel);

            percentageInput = TextInput::create(90.f, "%");
            percentageInput->setCommonFilter(geode::CommonFilter::Float);
            percentageInput->setContentWidth(72.f);
            percentageInput->setPosition(ccp(width - 75.f, 48.f));
            percentageInput->setScale(0.85f);
            percentageInput->setMaxCharCount(7);
            percentageInput->setEnabled(true);
            percentageInput->setString(formatPercentageString(DEAFEN_PERCENTAGE));
            menu->addChild(percentageInput);
        } else {
            CCLabelBMFont* message = nullptr;
            if (resDidntReturnOk) {
                message = CCLabelBMFont::create(
                    ("Discord authorization failed.\nResponse Code = " + std::to_string(responseCode) +
                     "\nError = '" + responseError + "'\n\nCheck your OAuth2 redirect URL, then try again.").c_str(),
                    "bigFont.fnt"
                );
            } else if (!webRequestDone) {
                message = CCLabelBMFont::create(
                    "Waiting for Discord authorization...\nIf this takes too long, restart the game\nor check your Discord connection.",
                    "bigFont.fnt"
                );
            } else {
                message = CCLabelBMFont::create(
                    "AutoDeafen is not connected to Discord yet.\nComplete setup to enable the settings.",
                    "bigFont.fnt"
                );
            }
            message->setAnchorPoint({0.5f, 0.5f});
            message->setScale(0.43f);
            message->setAlignment(kCCTextAlignmentCenter);
            message->setPosition(center + ccp(0.f, 12.f));
            m_mainLayer->addChild(message);

            auto setupButton = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Re-Setup"), this, menu_selector(ConfigLayer::runSetup)
            );
            setupButton->setPosition(center + ccp(0.f, -72.f));
            menu->addChild(setupButton);
        }
        return true;
    }
};

inline void openModPopup() {
    ConfigLayer::create()->show();
}
