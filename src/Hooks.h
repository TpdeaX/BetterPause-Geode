#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelTools.hpp>
#include <Geode/modify/GameSettingsLayer.hpp>
#include <Geode/modify/CustomSongWidget.hpp>
#include <Geode/loader/Event.hpp>
#include <Geode/modify/GameToolbox.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/modify/DailyLevelPage.hpp>
#include <Geode/modify/DialogObject.hpp>
#include <Geode/modify/InfoLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include "BetterPauseManager.h"
#include "BetterPause.hpp"
#include "SelectQuickSettings.h"
#include <Geode/modify/CCScrollLayerExt.hpp>
#include "CoinsViewerSprites.hpp"

using namespace geode::prelude;


namespace hooksVariables {
	geode::Hook* GJOptionsLayerr_addToggleHookV = nullptr;
}

class ButtonsClass : public FLAlertLayerProtocol {

};

class $modify(PauseLayer) {
	struct Fields {
		bool hasPosibleExitHotKey = false;
		bool hasConfirmPopup = false;
	};

	static void onModify(auto & self) {
		(void)self.setHookPriority("PauseLayer::customSetup", Priority::Last);
	}

	static cocos2d::CCNode* getVanillaMainLayer(PauseLayer* pl) {
		if (!pl) return nullptr;
		auto ml = pl->getChildByID("main-layer");
		if (ml) {
			return ml;
		}
		if (pl->getChildrenCount() > 0) {
			auto first = typeinfo_cast<cocos2d::CCNode*>(pl->getChildren()->objectAtIndex(0));
			if (first && first->getID() != "background" && first->getID() != "better-pause-node" &&
				first->getID() != "simple-pause-node" && first->getID() != "classic-pause-node" &&
				!typeinfo_cast<cocos2d::extension::CCScale9Sprite*>(first)) {
				return first;
			}
		}
		return nullptr;
	}

	static void hideVanillaPauseUI(PauseLayer* pl) {
		if (!pl) return;
		auto mainLayer = getVanillaMainLayer(pl);
		for (size_t i = 0; i < pl->getChildrenCount(); i++) {
			auto child = typeinfo_cast<cocos2d::CCNode*>(pl->getChildren()->objectAtIndex(i));
			if (!child) continue;
			auto id = child->getID();
			if (id == "background" || id == "better-pause-node" || id == "simple-pause-node" || id == "classic-pause-node") {
				continue;
			}
			if (child == mainLayer) {
				child->setVisible(true);
				for (size_t j = 0; j < mainLayer->getChildrenCount(); j++) {
					auto inner = typeinfo_cast<cocos2d::CCNode*>(mainLayer->getChildren()->objectAtIndex(j));
					if (!inner || inner->getID() == "background") continue;
					inner->setVisible(false);
				}
			}
			else {
				child->setVisible(false);
			}
		}
	}

	void customSetup() {
		PauseLayer::customSetup();

		if (Mod::get()->getSettingValue<int64_t>("type-pause")) {
			hideVanillaPauseUI(this);

			auto betterPauseMenu = BetterPause::create(this);
			if (betterPauseMenu) {
				this->addChild(betterPauseMenu, 100);
			}
		}
	}

	void onResume(cocos2d::CCObject * sender) {
		if (Mod::get()->getSettingValue<bool>("confirm-resume-level") && !m_fields->hasConfirmPopup) {
			geode::createQuickPopup(
				"Resume Level",
				std::string("Are you sure you want to <cr>resume</c>?"),
				"Cancel", "Resume",
				[this, sender](FLAlertLayer* fla, bool btn2) {
					if (btn2) {
						m_fields->hasConfirmPopup = true;
						PauseLayer::onResume(sender);
						m_fields->hasConfirmPopup = false;
					}
				}
			);
			return;
		}

		auto popuBetterPause = Utils::shareDirectorA()->getRunningScene()->getChildByID("popup-betterpause");

		auto betterPause = typeinfo_cast<BetterPause*>(this->getChildByID("better-pause-node"));

		if (betterPause) {
			if (betterPause->questMenu) {
				betterPause->questMenu->onClose(nullptr);
			}
			betterPause->unregisterScriptTouchHandler();
		}


		while (popuBetterPause) {
			typeinfo_cast<FLAlertLayer*>(popuBetterPause)->keyBackClicked();

			popuBetterPause = Utils::shareDirectorA()->getRunningScene()->getChildByID("popup-betterpause");
		}
		

		PauseLayer::onResume(sender);
	}

	void onPracticeMode(cocos2d::CCObject* sender) {

		if (Mod::get()->getSettingValue<bool>("confirm-practice-level") && !m_fields->hasConfirmPopup) {
			auto popupConfirm = geode::createQuickPopup(
				"Practice Level",
				std::string("Do you want to <cg>Enter</c> the practice mode?"),
				"Cancel",
				"Enter",
				[this, sender](FLAlertLayer* fla, bool btn2) {
					if (btn2) {
						m_fields->hasConfirmPopup = true;
						PauseLayer::onPracticeMode(sender);
						m_fields->hasConfirmPopup = false;
					}
				}
			);

			popupConfirm->m_button2->updateBGImage("GJ_button_02.png");
			return;
		}

		PauseLayer::onPracticeMode(sender);
	}

	void onNormalMode(cocos2d::CCObject* sender) {
		if (Mod::get()->getSettingValue<bool>("confirm-normal-level") && !m_fields->hasConfirmPopup) {
			auto popupConfirm = geode::createQuickPopup(
				"Normal Level",
				std::string("Do you want to <cr>Exit</c> the practice mode?"),
				"Cancel",
				"Exit",
				[this, sender](FLAlertLayer* fla, bool btn2) {
					if (btn2) {
						m_fields->hasConfirmPopup = true;
						PauseLayer::onNormalMode(sender);
						m_fields->hasConfirmPopup = false;
					}
				}
			);

			popupConfirm->m_button2->updateBGImage("GJ_button_06.png");
			return;
		}

		PauseLayer::onNormalMode(sender);
	}

	void onRestart(cocos2d::CCObject* sender)
	{
		if (Mod::get()->getSettingValue<bool>("confirm-restart-level") && !m_fields->hasConfirmPopup) {
			geode::createQuickPopup(
				"Restart Level",
				"Are you sure you want to <cr>restart</c>?",
				"Cancel", "Restart",
				[this, sender](FLAlertLayer* fla, bool btn2) {

					if (btn2) {
						m_fields->hasConfirmPopup = true;
						PauseLayer::onRestart(sender);
						m_fields->hasConfirmPopup = false;
					}
				}
			);

			return;
		}

		PauseLayer::onRestart(sender);
	}

	void onRestartFull(cocos2d::CCObject* sender)
	{
		if (Mod::get()->getSettingValue<bool>("confirm-restart-full-level") && !m_fields->hasConfirmPopup) {
			geode::createQuickPopup(
				"Restart Full Level",
				"Are you sure you want to <cr>restart</c>?",
				"Cancel", "Restart",
				[this, sender](FLAlertLayer* fla, bool btn2) {

					if (btn2) {
						m_fields->hasConfirmPopup = true;
						PauseLayer::onRestartFull(sender);
						m_fields->hasConfirmPopup = false;
					}
				}
			);
			return;
		}

		PauseLayer::onRestartFull(sender);
	}

	void onEdit(cocos2d::CCObject* sender)
	{
		if (Mod::get()->getSettingValue<bool>("confirm-edit-level") && !m_fields->hasConfirmPopup) {
			geode::createQuickPopup(
				"Edit Level",
				"Are you sure you want to <cr>edit</c>?",
				"Cancel", "Edit",
				[this, sender](FLAlertLayer* fla, bool btn2) {

					if (btn2) {
						m_fields->hasConfirmPopup = true;
						PauseLayer::onEdit(sender);
						m_fields->hasConfirmPopup = false;
					}
				}
			);
			return;
		}

		PauseLayer::onEdit(sender);
	}

	void keyDown(cocos2d::enumKeyCodes p0, double p1) {
		if (Mod::get()->getSettingValue<bool>("remove-exit-hotkey")) {
			m_fields->hasPosibleExitHotKey = true;
		}

		PauseLayer::keyDown(p0, p1);

		m_fields->hasPosibleExitHotKey = false;
	}

#ifdef GEODE_IS_MACOS
	void onQuit(cocos2d::CCObject* sender) {
		if (m_fields->hasPosibleExitHotKey) {
			return;
		}

		PauseLayer::onQuit(sender);
	}

#else
	void tryQuit(cocos2d::CCObject* sender) {
		if (m_fields->hasPosibleExitHotKey) {
			return;
		}

		PauseLayer::tryQuit(sender);
	}

#endif
};

class $modify(PlayLayer) {
	bool init(GJGameLevel* p0, bool p1) {
		BetterPause::totalLevelTimeBackup = 0.f;
		ProgressPlataformerBetter::m_totalPoints = 0;
		CoinsViewerSprites::coinsInVector.clear();

		if (!PlayLayer::init(p0, p1)) {
			return false;
		}

		if (this->m_level->isPlatformer()) {
			ProgressPlataformerBetter::timeForLevelStringPlataformerSafe = BetterInfo::timeForLevelString(this->m_level->m_levelString);
		}

		return true;
	}

	void addObject(GameObject * p0) {
		PlayLayer::addObject(p0);

		GameObjectType objTypeV = p0->m_objectType;


		bool isCoin = objTypeV == GameObjectType::SecretCoin || objTypeV == GameObjectType::UserCoin;

		if (isCoin) {
			bool isObjectInVector = std::find(CoinsViewerSprites::coinsInVector.begin(), CoinsViewerSprites::coinsInVector.end(), p0) != CoinsViewerSprites::coinsInVector.end();
			if (!isObjectInVector) {
				p0->retain();
				CoinsViewerSprites::coinsInVector.push_back(p0);
				p0->release();
			}
		}

	}

	void showNewBest(bool p0, int p1, int p2, bool p3, bool p4, bool p5) {

		if (this->m_isTestMode && this->m_level->m_levelType != GJLevelType::Editor) {
			return;
		}

		PlayLayer::showNewBest(p0, p1, p2, p3, p4, p5);
	}

	void levelComplete()
	{
		if (this->m_isTestMode && this->m_level->m_levelType != GJLevelType::Editor)
		{
			if (m_isPracticeMode)
			{
				this->showCompleteText();
			}
			else
			{
				showCompleteEffect();
			}

			return;
		}

		PlayLayer::levelComplete();
	}

};

class $modify(GJBaseGameLayer) {
	void update(float dt) {
		GJBaseGameLayer::update(dt);
		if (Utils::getplayLayerA()) {

#ifdef GEODE_IS_ANDROID
			/*
			auto label = dynamic_cast<CCLabelBMFont*>(this->getChildByID("epicooo"));
			if (!label) {
				label = cocos2d::CCLabelBMFont::create("zzz", "bigFont.fnt");
				label->setPosition({ Utils::WinSize().width / 2.f, Utils::WinSize().height / 2.f });
				label->setID("epicooo");
				this->addChild(label);
				label->setScale(0.4f);
			}


			std::stringstream ss;
			for (size_t i = 0; i < numIterations; i++) {
				if (i > 0) {
					ss << " | ";
				}
				ss << "Valor " << i + 1 << ": " << std::floor(Utils::from<int>(Utils::getplayLayerA(), offset + (i * sizeof(int)))) << std::endl;
			}


			std::stringstream ss;
			ss << "Intentos " << Utils::getplayLayerA()->getCurrentPercent() << std::endl;

			label->setString(ss.str().c_str());
			*/
#endif

			BetterPause::totalLevelTimeBackup += dt;
		}
	}
};

class $modify(GameSettingsLayer) {
	struct ToggleItem {
		int id;
		std::string name;
		std::string desc;
	};

	struct Fields {
		std::vector<ToggleItem> m_captured;
	};

	void buildTabContent() {
		if (SelectQuickSettings::GameOptionsLayer_getSettings) {
			m_fields->m_captured.clear();
		}

		GameSettingsLayer::buildTabContent();

		if (SelectQuickSettings::GameOptionsLayer_getSettings) {
			BetterPause::quickSettingsNames.clear();
			BetterPause::quickSettingsKeys.clear();
			BetterPause::quickSettingsDescriptions.clear();

			for (const auto& cap : m_fields->m_captured) {
				auto it = this->m_variables.find(cap.id);
				if (it != this->m_variables.end() && it->second != nullptr && it->second[0] != '\0') {
					std::string sKey = it->second;
					if (std::find(BetterPause::quickSettingsKeys.begin(), BetterPause::quickSettingsKeys.end(), sKey) == BetterPause::quickSettingsKeys.end()) {
						BetterPause::quickSettingsNames.push_back(cap.name);
						BetterPause::quickSettingsKeys.push_back(sKey);
						BetterPause::quickSettingsDescriptions.push_back(cap.desc);
					}
				}
			}
		}
	}

	void addToggle(const char* name, int id, const char* desc, bool disabled) {
		GameSettingsLayer::addToggle(name, id, desc, disabled);

		if (SelectQuickSettings::GameOptionsLayer_getSettings) {
			std::string label = name ? name : "";
			std::replace(label.begin(), label.end(), '\n', ' ');
			m_fields->m_captured.push_back({ id, label, desc ? desc : "" });
		}
	}
};

class $modify(CustomSongWidget) {
#ifndef GEODE_IS_WINDOWS
	void updateSongObject(SongInfoObject * obj) {
		CustomSongWidget::updateSongObject(obj);

		if (Utils::getplayLayerA() && this->m_artistLabel && this->m_moreBtn) {
			CCPoint labelPos = this->m_artistLabel->getPosition();
			auto labelWidth = this->m_artistLabel->getContentSize().width * this->m_artistLabel->getScale();

			auto menuItemX = labelPos.x + labelWidth - (Utils::WinSize().width / 2) + 30.f;

			this->m_moreBtn->setPositionX(menuItemX);
		}
	}
#endif

	void updateSongInfo() {
		CustomSongWidget::updateSongInfo();

		if (Utils::getplayLayerA() && this->m_artistLabel && this->m_moreBtn) {
			CCPoint labelPos = this->m_artistLabel->getPosition();
			auto labelWidth = this->m_artistLabel->getContentSize().width * this->m_artistLabel->getScale();

			auto menuItemX = labelPos.x + labelWidth - (Utils::WinSize().width / 2) + 30.f;

			this->m_moreBtn->setPositionX(menuItemX);
		}
	}
};

class $modify(CCScrollLayerExt) {
	void ccTouchMoved(cocos2d::CCTouch * p0, cocos2d::CCEvent * p1) {
		CCScrollLayerExt::ccTouchMoved(p0, p1);
		if (Utils::hasParentWithID(this, "better-pause-node")) {

			auto betterPause = typeinfo_cast<BetterPause*>(Utils::getParentWithID(this, "better-pause-node"));
			betterPause->updateButtons();
			betterPause->setEnabledForButtons(false);
		}
	}

	void ccTouchEnded(CCTouch * pTouch, CCEvent * pEvent) {
		CCScrollLayerExt::ccTouchEnded(pTouch, pEvent);
		if (Utils::hasParentWithID(this, "better-pause-node")) {
			auto betterPause = typeinfo_cast<BetterPause*>(Utils::getParentWithID(this, "better-pause-node"));
			betterPause->setEnabledForButtons(true);
			betterPause->updateButtons();
		}
	}

	void ccTouchCancelled(CCTouch * pTouch, CCEvent * pEvent) {
		CCScrollLayerExt::ccTouchCancelled(pTouch, pEvent);
		if (Utils::hasParentWithID(this, "better-pause-node")) {
			auto betterPause = typeinfo_cast<BetterPause*>(Utils::getParentWithID(this, "better-pause-node"));
			betterPause->setEnabledForButtons(true);
			betterPause->updateButtons();
		}
	}

#ifndef GEODE_IS_WINDOWS
	void scrollLayer(float p0) {
		CCScrollLayerExt::scrollLayer(p0);
		if (Utils::hasParentWithID(this, "better-pause-node")) {
			typeinfo_cast<BetterPause*>(Utils::getParentWithID(this, "better-pause-node"))->updateButtons();
		}
	}
#endif
};

class $modify(InfoLayer) {

	void onClose(cocos2d::CCObject * sender) {
		InfoLayer::onClose(sender);
		if (auto pauseLayer = CCScene::get()->getChildByID("PauseLayer"); pauseLayer) {
			if (auto betterPause = typeinfo_cast<BetterPause*>(pauseLayer->getChildByID("better-pause-node")); betterPause) {
				handleTouchPriority(pauseLayer);
				handleTouchPriority(betterPause);
			}
		}
	}

};

class $modify(GJGameLevel) {
	void savePercentage(int p0, bool p1, int p2, int p3, bool p4) {

		if (PlayLayer::get()) {
			if (PlayLayer::get()->m_isTestMode && this->m_levelType != GJLevelType::Editor) {
				return;
			}
		}

		GJGameLevel::savePercentage(p0, p1, p2, p3, p4);
	}
};