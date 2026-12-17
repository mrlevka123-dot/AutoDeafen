#pragma once

#include <windows.h>
#include <shellapi.h>
#include <cmath>

#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/Popup.hpp>

#include "oauth.h"

inline std::string formatPercentageString(float value) {
    auto formatted = std::to_string(std::round(value * 100000.f) / 100000.f);
    formatted.erase(formatted.find_last_not_of('0') + 1);
    if (!formatted.empty() && formatted.back() == '.') formatted.pop_back();
    return formatted;
}

/*
 * Compact switch-style toggle built from two small, contrasting Geode UI
 * states. Keeping it as a CCMenuItemToggler preserves keyboard/mouse handling
 * and the existing DEAFEN_ENABLED behavior.
 */
inline CCMenuItemToggler* createCompactDeafenSwitch(CCObject* target, SEL_MenuHandler callback) {
    auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
    auto on = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
    if (off) {
        off->setScale(0.58f);
        off->setColor({150, 150, 150});
    }
    if (on) {
        on->setScale(0.58f);
        on->setColor({80, 225, 135});
    }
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
        if (!geode::Popup::init(300, ipc::authenticated ? 260 : 200)) return false;
        currentlyInMenu = true;
        this->setKeyboardEnabled(true);
        CCPoint topLeftCorner = ccp(0, m_size.height);
        CCPoint topMiddle = ccp(m_size.width/2.f, m_size.height);
        auto topLabel = CCLabelBMFont::create("AutoDeafen", "goldFont.fnt");
        topLabel->setAnchorPoint({0.5, 0.5});
        topLabel->setScale(1.0f);
        topLabel->setPosition(topLeftCorner + ccp(142, 5));

        CCLabelBMFont* enabledLabel = nullptr;
        CCLabelBMFont* percentageLabel = nullptr;
        CCLabelBMFont* reauthLabel = nullptr;
        CCMenuItemToggler* enabledButton = nullptr;
        CCMenuItemToggler* deathButton = nullptr;
        CCMenuItemToggler* restartButton = nullptr;
        CCMenuItemToggler* completionButton = nullptr;

        if (ipc::authenticated) {
            enabledLabel = CCLabelBMFont::create("AutoDeafen", "bigFont.fnt");
            enabledLabel->setAnchorPoint({0, 0.5});
            enabledLabel->setScale(0.7f);
            enabledLabel->setPosition(topLeftCorner + ccp(60, -45));

            enabledButton = createCompactDeafenSwitch(this, menu_selector(ConfigLayer::toggleEnabled));
            enabledButton->setPosition(enabledLabel->getPosition() + ccp(140, 0));
            enabledButton->setClickable(true);
            enabledButton->toggle(DEAFEN_ENABLED);

            percentageInput = TextInput::create(100.f, "%");
            percentageInput->setCommonFilter(geode::CommonFilter::Float);
            percentageInput->setContentWidth(80);
            auto deathLabel = CCLabelBMFont::create("Undeafen on Death", "bigFont.fnt");
            deathLabel->setAnchorPoint({0, 0.5f});
            deathLabel->setScale(0.58f);
            deathLabel->setPosition(topLeftCorner + ccp(60, -82));
            deathButton = createCompactDeafenSwitch(this, menu_selector(ConfigLayer::toggleUndeafenDeath));
            deathButton->setPosition(deathLabel->getPosition() + ccp(140, 0));
            deathButton->toggle(UNDEAFEN_ON_DEATH);

            auto restartLabel = CCLabelBMFont::create("Undeafen on Restart", "bigFont.fnt");
            restartLabel->setAnchorPoint({0, 0.5f});
            restartLabel->setScale(0.58f);
            restartLabel->setPosition(topLeftCorner + ccp(60, -119));
            restartButton = createCompactDeafenSwitch(this, menu_selector(ConfigLayer::toggleUndeafenRestart));
            restartButton->setPosition(restartLabel->getPosition() + ccp(140, 0));
            restartButton->toggle(UNDEAFEN_ON_RESTART);

            auto completionLabel = CCLabelBMFont::create("Undeafen on Completion", "bigFont.fnt");
            completionLabel->setAnchorPoint({0, 0.5f});
            completionLabel->setScale(0.58f);
            completionLabel->setPosition(topLeftCorner + ccp(60, -156));
            completionButton = createCompactDeafenSwitch(this, menu_selector(ConfigLayer::toggleUndeafenCompletion));
            completionButton->setPosition(completionLabel->getPosition() + ccp(140, 0));
            completionButton->toggle(UNDEAFEN_ON_COMPLETION);
            m_mainLayer->addChild(deathLabel);
            m_mainLayer->addChild(restartLabel);
            m_mainLayer->addChild(completionLabel);

            percentageInput->setPosition(enabledButton->getPosition() + ccp(0, -190));
            percentageInput->setScale(0.85f);
            percentageInput->setMaxCharCount(7);
            percentageInput->setEnabled(true);
            percentageInput->setString(formatPercentageString(DEAFEN_PERCENTAGE));

            percentageLabel = CCLabelBMFont::create("Deafen at percent", "bigFont.fnt");
            percentageLabel->setAnchorPoint({0, 0.5});
            percentageLabel->setScale(0.7f);
            percentageLabel->setPosition(topLeftCorner + ccp(60, -195));
        } else {
            if (resDidntReturnOk) {
                reauthLabel = CCLabelBMFont::create(("The mod made an unsuccessful request to discord \nResponse Code = " + std::to_string(responseCode) + "\nError = '" + responseError + "'\n\nTry restarting the game- if that doesn't work,\nPress the Re-Setup button to try setup again.").c_str(), "bigFont.fnt");
            } else if (!webRequestDone) {
                reauthLabel = CCLabelBMFont::create("The mod is making a request to discord for permission.\nThis may take a second.\nIf this takes more than 30 seconds, try restarting your game\nor pressing the re-setup button to try setup again.", "bigFont.fnt");
            } else {
                reauthLabel = CCLabelBMFont::create("The mod has not connected to your discord client yet.\nIf this takes too long, try restarting your game\nor pressing the Re-Setup button below to setup again.", "bigFont.fnt");
            }
            reauthLabel->setAnchorPoint({0.5, 0});
            reauthLabel->setScale(0.4f);
            reauthLabel->setAlignment(kCCTextAlignmentCenter);
            reauthLabel->setPosition(topMiddle + ccp(0, -100));
        }

        auto reAuthButton = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Re-Setup"), this, menu_selector(ConfigLayer::runSetup)
        );
        reAuthButton->setAnchorPoint({0.5, 0.5});
        reAuthButton->setPosition(topLeftCorner + ccp(142, -150));

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        if (ipc::authenticated) {
            menu->addChild(enabledButton);
            menu->addChild(deathButton);
            menu->addChild(restartButton);
            menu->addChild(completionButton);
            menu->addChild(percentageInput);
        }
        menu->addChild(reAuthButton);
        m_mainLayer->addChild(topLabel);
        if (ipc::authenticated) {
            m_mainLayer->addChild(enabledLabel);
            m_mainLayer->addChild(percentageLabel);
        } else {
            m_mainLayer->addChild(reauthLabel);
        }
        m_mainLayer->addChild(menu);
        return true;
    }
};

inline void openModPopup() {
    ConfigLayer::create()->show();
}
