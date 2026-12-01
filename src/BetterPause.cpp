#include "BetterPause.hpp"
#include "BetterPauseEnhancements.hpp"
#include "SelectQuickSettings.h"
#include <optional>

std::vector<std::string> BetterPause::quickSettingsNames = {};
std::vector<std::string> BetterPause::quickSettingsDescriptions = {};
std::vector<std::string> BetterPause::quickSettingsKeys = {};
std::vector<std::string> BetterPause::quickSettingsNamesG = {};
std::vector<int> BetterPause::quickSettingsNumbersG = {};
std::vector<bool> BetterPause::quickSettingsEnabledG = {};
std::vector<GameObject*> BetterPause::coinsObjects = {};
float BetterPause::totalLevelTimeBackup = 0.f;

BetterPause* BetterPause::create(PauseLayer* pauLa)
{
	auto ret = new BetterPause();

	if (ret && ret->init(pauLa))
	{
		ret->autorelease();
		return ret;
	}

	CC_SAFE_DELETE(ret);
	return nullptr;
}

BetterPause::~BetterPause() {
	log::info("[BetterPause] ~BetterPause() extraButtons={}", this->m_extraButtons.size());
	for (auto btn : this->m_extraButtons) {
		CC_SAFE_RELEASE(btn);
	}
	this->m_extraButtons.clear();
}

bool BetterPause::init(PauseLayer* pauLa)
{
	if (!cocos2d::CCLayer::init())
	{
		log::error("[BetterPause] BetterPause::init CCLayer::init failed");
		return false;
	}

	this->pauseLayer = pauLa;
	typeMenuCreate = Mod::get()->getSettingValue<int64_t>("type-pause");
	log::info("[BetterPause] BetterPause::init START type-pause={}", typeMenuCreate);

	switch (typeMenuCreate) {
	case 2: {
		this->createClassicPause();
		this->setID("classic-pause-node");
		break;
	}
	case 3: {
		this->createSimplePause();
		this->setID("simple-pause-node");
		break;
	}
	case 4: {
		this->createAchievementsPause();
		this->setID("better-pause-node");
		break;
	}
	default: {
		this->createBetterPause();
		this->setID("better-pause-node");
		break;
	}
	}

	if (Mod::get()->getSettingValue<bool>("enable-pause-animations")) {
		log::info("[BetterPause] Applying entrance & idle animations");
		this->applyEntranceAnimations();
		this->applyIdleAnimations();
	}

	log::info("[BetterPause] BetterPause::init END");
	return true;
}

void BetterPause::createBetterPause() {
	log::info("[BetterPause] createBetterPause: clearQuickSettings");
	this->clearQuickSettings();
	log::info("[BetterPause] createBetterPause: createQuestMenu");
	this->createQuestMenu();
	log::info("[BetterPause] createBetterPause: createMainButtonsMenu");
	this->createMainButtonsMenu();
	log::info("[BetterPause] createBetterPause: createSecondaryButtonsMenu");
	this->createSecondaryButtonsMenu();
	log::info("[BetterPause] createBetterPause: createLabels");
	this->createLabels();
	log::info("[BetterPause] createBetterPause: createExtras");
	this->createExtras();

	if (!Utils::getplayLayerA()->m_level->isPlatformer())
	{
		log::info("[BetterPause] createBetterPause: createBars");
		this->createBars();
	}
	else
	{
		log::info("[BetterPause] createBetterPause: createPlatformerTimes");
		this->createPlatformerTimes();
	}

	log::info("[BetterPause] createBetterPause: createQuickSettingsButtons");
	this->createQuickSettingsButtons();
	log::info("[BetterPause] createBetterPause: createCustomSongWidget");
	this->createCustomSongWidget();
	log::info("[BetterPause] createBetterPause: createAudioControls");
	this->createAudioControls();
	log::info("[BetterPause] createBetterPause: createSectionTitles");
	this->createSectionTitles();
	log::info("[BetterPause] createBetterPause: adjustLayerForAspectRatio");
	this->adjustLayerForAspectRatio();
	log::info("[BetterPause] createBetterPause: DONE");
}

void BetterPause::createSimplePause() {

	auto bgPause = dynamic_cast<cocos2d::extension::CCScale9Sprite*>(pauseLayer->getChildByID("background"));
	auto titleLevel = dynamic_cast<cocos2d::CCLabelBMFont*>(pauseLayer->getChildByID("level-name"));
	auto barNormal = dynamic_cast<cocos2d::CCSprite*>(pauseLayer->getChildByID("normal-progress-bar"));
	auto barPractice = dynamic_cast<cocos2d::CCSprite*>(pauseLayer->getChildByID("practice-progress-bar"));
	auto perNormal = dynamic_cast<cocos2d::CCLabelBMFont*>(pauseLayer->getChildByID("normal-progress-label"));
	auto perPractice = dynamic_cast<cocos2d::CCLabelBMFont*>(pauseLayer->getChildByID("practice-progress-label"));
	auto buttonsMenu = dynamic_cast<cocos2d::CCMenu*>(pauseLayer->getChildByID("center-button-menu"));
	auto pointsLabel = dynamic_cast<cocos2d::CCLabelBMFont*>(pauseLayer->getChildByID("points-label"));
	auto timeLabel = dynamic_cast<cocos2d::CCLabelBMFont*>(pauseLayer->getChildByID("play-time"));

	this->setVisibleNodesSimplePause(true);

	bgPause->setContentSize({ bgPause->getContentSize().width, 70.f });
	bgPause->setPositionY(Utils::WinSize().height - 52.f);

	auto diffNode = this->createDifficultyFace(Utils::getplayLayerA()->m_level, 0.5f);
	if (diffNode) {
		diffNode->setPosition({ 42.f, Utils::WinSize().height - 52.f });
		this->addChild(diffNode);
	}

	titleLevel->setAnchorPoint({ 0.f, 0.5f });
	titleLevel->setPosition({ 76.f, Utils::WinSize().height - 52.f });
	titleLevel->limitLabelWidth(240.f, 1.f, 0.1f);
	if (barNormal)barNormal->setPosition({ 115.5f, Utils::WinSize().height - 100.f });
	if (barNormal)barNormal->setScale(0.6f);
	if (barPractice)barPractice->setPosition({ 323.5f, Utils::WinSize().height - 100.f });
	if (barPractice)barPractice->setScale(0.6f);
	if (perNormal)perNormal->setPosition({ 115.5f, Utils::WinSize().height - 100.f });
	if (perPractice)perPractice->setPosition({ 323.5f, Utils::WinSize().height - 100.f });

	if (pointsLabel) {
		pointsLabel->setPosition({ Utils::WinSize().width - 20.f, Utils::WinSize().height - 100.f });
		pointsLabel->setAnchorPoint({ 1.f, 0.5f });
	}

	if (timeLabel) {
		timeLabel->setPosition({ 33.5f, Utils::WinSize().height - 100.f });
		timeLabel->setAnchorPoint({ 0.f, 0.5f });
	}

	auto director = cocos2d::CCDirector::sharedDirector();
	auto size = director->getWinSize();
	float aspectRatio = size.width / size.height;

	float desiredAspectRatio = 570.f / 360.f;

	float posX = size.width - 250.f;
	if (aspectRatio > desiredAspectRatio) {
		float desiredWidth = size.height * desiredAspectRatio;
		posX = (size.width - desiredWidth) / 2 + (desiredWidth - 250.f);
	}

	float posY = size.height - 132.f;

	if (aspectRatio < desiredAspectRatio) {
		titleLevel->limitLabelWidth(150.f, 1.f, 0.1f);
		float desiredHeight = size.width / desiredAspectRatio;
		float bottomOffset = (size.height - desiredHeight) / 2;
		float menuHeight = 180.f;
		posY = bottomOffset + menuHeight;
	}

	buttonsMenu->setPosition({ posX, posY });
	buttonsMenu->setScale(0.5f);

	secondaryMenuButtons = cocos2d::CCMenu::create();
	secondaryMenuButtons->setPosition({ 40.f, Utils::WinSize().height - 70.f });
	secondaryMenuButtons->setID("secondary-menu-buttons");
	this->addChild(secondaryMenuButtons);

	auto settingsButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
	settingsButtonImage->setScale(0.6f);
	auto settingsButton = CCMenuItemSpriteExtra::create(settingsButtonImage, this, (cocos2d::SEL_MenuHandler)&BetterPause::onOptionsLayer);
	secondaryMenuButtons->addChild(settingsButton);

	auto visibleButtonImage = cocos2d::CCSprite::create("BE_eye-on-btn.png"_spr);

	if (!visibleButtonImage)
	{
		visibleButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_reportBtn_001.png");
		this->areTexturesLoaded = false;
	}
	visibleButtonImage->setScale(0.6f);
	this->visibleButton = CCMenuItemSpriteExtra::create(visibleButtonImage, this, (cocos2d::SEL_MenuHandler)&BetterPause::onHide);
	secondaryMenuButtons->addChild(this->visibleButton, -5);

	auto firstButtonRect = visibleButton->boundingBox();
	settingsButton->setPositionY(firstButtonRect.getMaxY() + 22.f);

}

void BetterPause::createClassicPause() {
	for (size_t i = 1; i < pauseLayer->getChildrenCount(); i++)
	{
		auto node = dynamic_cast<cocos2d::CCNode*>(pauseLayer->getChildren()->objectAtIndex(i));
		if (node)
		{
			node->setVisible(true);
		}
	}

	auto diffNode = this->createDifficultyFace(Utils::getplayLayerA()->m_level, 0.6f);
	if (diffNode) {
		diffNode->setPosition({ Utils::WinSize().width / 2.f - 110.f, Utils::WinSize().height - 35.f });
		this->addChild(diffNode);
	}

	menuToggles = cocos2d::CCMenu::create();
	auto pointBeggind = cocos2d::CCPoint(Utils::WinSize().width / 2 - 162.f, 25.f);
	this->createToggleButtonOldMethod((cocos2d::SEL_MenuHandler)&BetterPause::onRedirectionToggle, Utils::shareManager()->getGameVariable("0026"), menuToggles, "Auto-Retry", pointBeggind, -2);
	pointBeggind.x += 130.f;
	this->createToggleButtonOldMethod((cocos2d::SEL_MenuHandler)&BetterPause::onRedirectionToggle, Utils::shareManager()->getGameVariable("0027"), menuToggles, "Auto-Checkpoints", pointBeggind, -3);
	pointBeggind.x += 120.f;
	if (Utils::getplayLayerA()->m_level->isPlatformer()) {
		this->createToggleButtonOldMethod((cocos2d::SEL_MenuHandler)&BetterPause::onRedirectionToggle, Utils::shareManager()->getGameVariable("0145"), menuToggles, "Show Time", pointBeggind, -8);
	}
	else {
		this->createToggleButtonOldMethod((cocos2d::SEL_MenuHandler)&BetterPause::onRedirectionToggle, Utils::shareManager()->m_showProgressBar, menuToggles, "Bar", pointBeggind, -4);
		pointBeggind.x += 70.f;
		this->createToggleButtonOldMethod((cocos2d::SEL_MenuHandler)&BetterPause::onRedirectionToggle, Utils::shareManager()->getGameVariable("0040"), menuToggles, "%", pointBeggind, -5);
	}
	this->addChild(menuToggles);

	auto settingsButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
	settingsButtonImage->setScale(0.6f);
	auto settingsButton = CCMenuItemSpriteExtra::create(settingsButtonImage, this, (cocos2d::SEL_MenuHandler)&BetterPause::onOptionsLayer);
	settingsButton->setID("better-pause-button");

	auto visibleButtonImage = cocos2d::CCSprite::create("BE_eye-on-btn.png"_spr);

	if (!visibleButtonImage)
	{
		visibleButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_reportBtn_001.png");
		this->areTexturesLoaded = false;
	}
	visibleButtonImage->setScale(0.6f);
	this->visibleButton = CCMenuItemSpriteExtra::create(visibleButtonImage, this, (cocos2d::SEL_MenuHandler)&BetterPause::onHide);

	if (auto menu = pauseLayer->getChildByID("right-button-menu")) {
		secondaryMenuButtons = typeinfo_cast<CCMenu*>(pauseLayer->getChildByID("right-button-menu"));
		menu->addChild(settingsButton);
		menu->addChild(this->visibleButton);
		menu->updateLayout();
	}

}

void BetterPause::createSectionTitles() {

	this->quickSettingsLabel = cocos2d::CCLabelBMFont::create("Quick Settings", "goldFont.fnt");
	this->quickSettingsLabel->setScale(0.5f);
	this->quickSettingsLabel->setPosition({ 165.f, 164.f });
	this->quickSettingsLabel->setID("quick-settings-title-label");
	this->addChild(this->quickSettingsLabel);

	this->volumeSettingsLabel = cocos2d::CCLabelBMFont::create("Volume Settings:", "bigFont.fnt");
	this->volumeSettingsLabel->setScale(0.5f);
	this->volumeSettingsLabel->setPosition({ Utils::WinSize().width - 80.f, Utils::WinSize().height - 40.f });
	this->volumeSettingsLabel->setAnchorPoint({ 1.f, 0.f });
	this->volumeSettingsLabel->setID("volume-settings-title-label");
	this->addChild(this->volumeSettingsLabel);

	this->questsLabel = cocos2d::CCLabelBMFont::create("Quest:", "bigFont.fnt");
	this->questsLabel->setScale(0.5f);
	this->questsLabel->setPosition({ Utils::WinSize().width - 120.f, Utils::WinSize().height - 120.f });
	this->questsLabel->setAnchorPoint({ 1.f, 0.f });
	this->questsLabel->setID("quest-title-label");
	this->addChild(this->questsLabel);

}

void BetterPause::handleOptionsLayers() {
	auto gm = GameManager::sharedState();
	auto gsm = GameStatsManager::sharedState();

	BetterPause::quickSettingsNamesG = {
		"Auto-Retry",
		"Auto-Checkpoints",
		"Quick Checkpoints",
		"Show Restart Button",
		"Hide Practice Buttons",
		"Flip Pause Button",
		"Show Info in Pause",
		"Show ProgressBar",
		"Show %",
		"Practice Music Sync"
	};
	BetterPause::quickSettingsNumbersG = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
	BetterPause::quickSettingsEnabledG = {
		gm->getGameVariable("0026"),
		gm->getGameVariable("0027"),
		gm->getGameVariable("0068"),
		gm->getGameVariable("0074"),
		gm->getGameVariable("0071"),
		gm->getGameVariable("0015"),
		gm->getGameVariable("0109"),
		gm->m_showProgressBar,
		gm->getGameVariable("0040"),
		gsm->isItemEnabled(UnlockType::GJItem, 0x11)
	};

	BetterPause::quickSettingsNames.clear();
	BetterPause::quickSettingsKeys.clear();
	BetterPause::quickSettingsDescriptions.clear();

	SelectQuickSettings::GameOptionsLayer_getSettings = true;
	auto settingsLayer = GameSettingsLayer::create(Utils::getplayLayerA(), 0);
	SelectQuickSettings::GameOptionsLayer_getSettings = false;
	log::info("[BetterPause] handleOptionsLayers: settingsLayer={} namesG={} names={}",
		static_cast<void*>(settingsLayer),
		BetterPause::quickSettingsNamesG.size(),
		BetterPause::quickSettingsNames.size());
}


void BetterPause::createPlatformerTimes() {
	auto platformerProgressBetter = ProgressPlataformerBetter::create();
	platformerProgressBetter->setPosition({ 86.f, Utils::WinSize().height - 90.f });
	platformerProgressBetter->setID("progress-plataformer-node");
	this->addChild(platformerProgressBetter);
}

void BetterPause::createCustomSongWidget() {
	int levelSongID = Utils::getplayLayerA()->m_level->m_songID;
	SongInfoObject* songInfoObject = nullptr;

	if (levelSongID == 0) {
		auto zeroIdSong = GameManager::sharedState()->getPlayLayer()->m_level->m_audioTrack;
		songInfoObject = LevelTools::getSongObject(zeroIdSong);
	}
	else {
		songInfoObject = SongInfoObject::create(levelSongID);
	}

	log::info("[BetterPause] createCustomSongWidget: levelSongID={} songInfoObject={}",
		levelSongID, static_cast<void*>(songInfoObject));

	this->customSongWidget = CustomSongWidget::create(songInfoObject, 0, 0, 0, 1, levelSongID == 0, 0, 0, 0, false, false);
	log::info("[BetterPause] createCustomSongWidget: widget={}", static_cast<void*>(this->customSongWidget));
	if (!this->customSongWidget) {
		log::error("[BetterPause] CustomSongWidget::create returned nullptr!");
		return;
	}
	this->customSongWidget->setPosition(172.f, 50.f);
	this->customSongWidget->setScale(0.6f);
	this->customSongWidget->setID("custom-song-widget");
	this->addChild(customSongWidget);

	intptr_t offsetUnkFloatCSW = 0;

#ifdef GEODE_IS_WINDOWS
	offsetUnkFloatCSW = 0x18c;
#endif

#ifdef GEODE_IS_ANDROID64
	offsetUnkFloatCSW = 0x170;
#endif

#ifdef GEODE_IS_ANDROID32
	offsetUnkFloatCSW = 0x128;
#endif

#ifdef GEODE_IS_MACOS
	offsetUnkFloatCSW = 0x1c0;
#endif

#ifndef GEODE_IS_IOS
	if (offsetUnkFloatCSW != 0 && Utils::from<void*>(songInfoObject, offsetUnkFloatCSW) != 0) {
		customSongWidget->onGetSongInfo(customSongWidget);
	}
#endif

	std::string songIDs = Utils::getplayLayerA()->m_level->m_songIDs;
	std::string sfxIDs = Utils::getplayLayerA()->m_level->m_sfxIDs;
	customSongWidget->updateWithMultiAssets(songIDs, sfxIDs, 0);
}


void BetterPause::createQuickSettingsButtons() {
	this->quickSettingsMenu = cocos2d::CCMenu::create();
	this->quickSettingsMenu->setID("quick-settings-buttons-menu");
	this->addChild(this->quickSettingsMenu);

	this->handleOptionsLayers();

	float xPosButtonsToggles = Mod::get()->getSavedValue<bool>("pos-switch-buttons") == 1 ? 196.f : 250.f;

	float xPosRES[6] = { xPosButtonsToggles, xPosButtonsToggles, xPosButtonsToggles,
						 xPosButtonsToggles - 90.f, xPosButtonsToggles - 90.f, xPosButtonsToggles - 90.f };
	float yPosRES[6] = { 140.f, 120.f, 100.f, 140.f, 120.f, 100.f };

	for (size_t i = 0; i < 6; i++) {
		int posA = BetterPauseManager::sharedState()->posQuickA[i];

		if (posA == -1 || (posA < -1 && (-posA - 2 < 0 || -posA - 2 >= quickSettingsEnabledG.size()))) {
			continue;
		}
		else if (posA >= 0 && (posA >= BetterPause::quickSettingsKeys.size())) {
			continue;
		}

		float xPos = xPosRES[i];
		float yPos = yPosRES[i];

		if (posA < -1) {
			if (posA == -11) {
				createToggleButton((cocos2d::SEL_MenuHandler)&BetterPause::onPracticeMusicSyncRedirection,
					GameStatsManager::sharedState()->isItemEnabled(UnlockType::GJItem, 0x11),
					quickSettingsMenu, "Practice Music Sync", { xPos, yPos }, 0.25f, true, posA);
			}
			else {
				createToggleButton((cocos2d::SEL_MenuHandler)&BetterPause::onRedirectionToggle,
					quickSettingsEnabledG[-posA - 2], quickSettingsMenu,
					quickSettingsNamesG[-posA - 2], { xPos, yPos }, 0.25f, true, posA);
			}
		}
		else {
			createToggleButtonWithGameVariable(BetterPause::quickSettingsKeys[posA].c_str(), quickSettingsMenu,
				BetterPause::quickSettingsNames[posA].c_str(), { xPos, yPos },
				0.25f, true);
		}
	}

	this->clearQuickSettings();
}


void BetterPause::createQuestMenu() {

	questMenu = ChallengesPage::create();
	questMenu->setID("quest-menu");
	this->addChild(questMenu);

	questMenu->m_mainLayer->setScale(0.7f);
	questMenu->m_mainLayer->setAnchorPoint({ 1.f, 0.f });
	questMenu->setOpacity(0.f);
	questMenu->m_mainLayer->setPosition({ ((Utils::WinSize().width / 2.f) * questMenu->m_mainLayer->getScale()) - 150.f, 0.f });


	questMenu->setKeyboardEnabled(false);
	questMenu->setTouchEnabled(false);
	questMenu->setKeypadEnabled(false);
	questMenu->setTouchPriority(-10);
	
	//WHY!!!!
#ifdef GEODE_IS_MACOS
	if (Utils::from<void*>(questMenu, 0x170) != 0) {
		questMenu->release();
		Utils::from<void*>(questMenu, 0x170) = 0;
}
	if (Utils::from<void*>(questMenu, 0x178) != 0) {
		questMenu->release();
		Utils::from<void*>(questMenu, 0x178) = 0;
	}
#else 
	questMenu->unregisterScriptTouchHandler();
	questMenu->unregisterScriptKeypadHandler();
#endif


	Utils::shareDirectorA()->getTouchDispatcher()->unregisterForcePrio(this->questMenu);

	for (size_t i = 0; i < questMenu->m_mainLayer->getChildrenCount(); i++)
	{
		auto node = reinterpret_cast<cocos2d::CCNode*>(questMenu->m_mainLayer->getChildren()->objectAtIndex(i));
		if (!typeinfo_cast<ChallengeNode*>(node) && !typeinfo_cast<cocos2d::CCLabelBMFont*>(node) &&
			!typeinfo_cast<LoadingCircle*>(node))
		{
			node->setVisible(false);
		}
	}
}


void BetterPause::createMainButtonsMenu() {
	m_useScrollLayer = Mod::get()->getSettingValue<bool>("enable-scroll-buttons-list");
	m_buttonPages.clear();
	m_currentButtonPage = 0;

	layerMenuScrollButtons = cocos2d::CCLayerColor::create({ 0, 0, 0, 0 });
	layerMenuScrollButtons->setPosition({ 0.f, 0.f });
	layerMenuScrollButtons->setContentSize({ 45.f, 180.f });
	layerMenuScrollButtons->setID("layer-menu-scroll-buttons");
	this->addChild(layerMenuScrollButtons);

	std::vector<CCMenuItemSpriteExtra*> buttonListToAdd;

	auto resumeButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
	resumeButtonImage->setScale(0.5f);
	auto resumeButton = CCMenuItemSpriteExtra::create(resumeButtonImage, pauseLayer, (cocos2d::SEL_MenuHandler)&PauseLayer::onResume);
	resumeButton->setID("resume-button");
	buttonListToAdd.push_back(resumeButton);

	auto replayButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_replayBtn_001.png");
	replayButtonImage->setScale(0.5f);
	auto replayButton = CCMenuItemSpriteExtra::create(replayButtonImage, pauseLayer, (cocos2d::SEL_MenuHandler)&PauseLayer::onRestart);
	replayButton->setID("retry-button");
	buttonListToAdd.push_back(replayButton);

	if (Utils::getplayLayerA()->m_level->isPlatformer()) {
		auto replayFullButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_replayFullBtn_001.png");
		replayFullButtonImage->setScale(0.5f);
		auto replayFullButton = CCMenuItemSpriteExtra::create(replayFullButtonImage, pauseLayer, (cocos2d::SEL_MenuHandler)&PauseLayer::onRestartFull);
		replayFullButton->setID("full-restart-button");
		buttonListToAdd.push_back(replayFullButton);
	}

	auto practiceButtonImage = cocos2d::CCSprite::createWithSpriteFrameName(Utils::getplayLayerA()->m_isPracticeMode ? "GJ_normalBtn_001.png" : "GJ_practiceBtn_001.png");
	practiceButtonImage->setScale(0.5f);
	auto practiceButton = CCMenuItemSpriteExtra::create(practiceButtonImage, pauseLayer, (Utils::getplayLayerA()->m_isPracticeMode ? (cocos2d::SEL_MenuHandler)&PauseLayer::onNormalMode : (cocos2d::SEL_MenuHandler)&PauseLayer::onPracticeMode));
	practiceButton->setID("practice-button");
	buttonListToAdd.push_back(practiceButton);

	auto quitButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_menuBtn_001.png");
	quitButtonImage->setScale(0.5f);

	cocos2d::SEL_MenuHandler handler;
#ifdef GEODE_IS_MACOS
	handler = (cocos2d::SEL_MenuHandler)&PauseLayer::onQuit;
#else
	handler = (cocos2d::SEL_MenuHandler)&PauseLayer::tryQuit;
#endif 

	auto quitButton = CCMenuItemSpriteExtra::create(quitButtonImage, pauseLayer, handler);
	quitButton->setID("quit-button");
	buttonListToAdd.push_back(quitButton);

	if (Utils::getplayLayerA()->m_level->m_levelType == GJLevelType::Editor || Mod::get()->getSettingValue<bool>("level-editor-hack")) {
		auto editButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");
		editButtonImage->setScale(0.38f);
		auto editButton = CCMenuItemSpriteExtra::create(editButtonImage, this, (cocos2d::SEL_MenuHandler)&BetterPause::onEditorHack);
		editButton->setID("edit-button");
		buttonListToAdd.push_back(editButton);
	}

	if (Mod::get()->getSettingValue<bool>("show-comment-button")) {
		auto spriteName = Mod::get()->getSettingValue<bool>("original-comment-button-sprite") ? "GJ_infoBtn_001.png" : "GJ_chatBtn_001.png";
		auto showCommentsImage = cocos2d::CCSprite::createWithSpriteFrameName(spriteName);
		showCommentsImage->setScale(0.6f);
		auto showCommentsButton = CCMenuItemSpriteExtra::create(showCommentsImage, pauseLayer, (cocos2d::SEL_MenuHandler)&BetterPause::onLevelInfoLayer);
		showCommentsButton->setID("comment-button");
		buttonListToAdd.push_back(showCommentsButton);
	}

	auto plusButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
	if (plusButtonImage) {
		plusButtonImage->setScale(0.55f);
		auto plusButton = CCMenuItemSpriteExtra::create(plusButtonImage, this, (cocos2d::SEL_MenuHandler)&BetterPause::onOptionsLayer);
		plusButton->setID("better-pause-plus-button");
		buttonListToAdd.push_back(plusButton);
	}

	std::vector<CCMenuItemSpriteExtra*> menuButtonsDetected = {};
	std::vector<std::string> buttonIds{ "edit-button", "full-restart-button", "practice-button",
										"play-button", "exit-button", "retry-button", "options-button" };
	this->findButtonsRecursively(this->pauseLayer, buttonIds, menuButtonsDetected);

	for (auto btn : this->m_extraButtons) {
		CC_SAFE_RELEASE(btn);
	}
	this->m_extraButtons.clear();

	for (int i = 0; i < menuButtonsDetected.size(); ++i) {
		auto buttonExt = menuButtonsDetected[i];
		if (buttonExt) {
			buttonExt->removeFromParent();
			buttonExt->retain();
			this->m_extraButtons.push_back(buttonExt);
		}
	}

	if (m_useScrollLayer) {
		cocos2d::CCSize LAYER_SIZE = { 50.f, 180.f };
		float totalHeight = 0.0f;

		buttonsList = ScrollLayer::create(LAYER_SIZE);
		buttonsList->setPosition({ 20.f, 115.f });
		buttonsList->setContentSize({ 45.f, 180.f });
		buttonsList->setTouchEnabled(true);
		buttonsList->setID("button-list-betterPause");
		layerMenuScrollButtons->addChild(buttonsList);

		for (auto button : buttonListToAdd) {
			auto ccnode = cocos2d::CCNode::create();
			ccnode->setVisible(true);
			auto menu = cocos2d::CCMenu::create();
			menu->setVisible(true);
			ccnode->setPosition({ 0.f, -totalHeight });
			menu->setPosition(0.f, 0.f);
			menu->addChild(button);
			ccnode->addChild(menu);
			buttonsList->m_contentLayer->addChild(ccnode);
			button->setPosition(20.f, 20.f);
			ccnode->setAnchorPoint({ 0.f, 0.5f });
			ccnode->setContentSize(button->getContentSize());
			totalHeight += button->getContentSize().height * button->getScale() + 8.f;
		}

		if (buttonsList->m_contentLayer->getChildren()) {
			for (auto child : CCArrayExt<CCNode*>(buttonsList->m_contentLayer->getChildren())) {
				child->setPositionY(child->getPositionY() + totalHeight + 25.f);
			}
		}

		if (totalHeight < LAYER_SIZE.height) {
			totalHeight = LAYER_SIZE.height;
		}

		buttonsList->m_contentLayer->setContentSize({ LAYER_SIZE.width, totalHeight });
		layerMenuScrollButtons->setContentSize({ LAYER_SIZE.width, totalHeight });
		buttonsList->moveToTop();

		float xContentSize = 50.f;
#ifdef GEODE_IS_ANDROID
		xContentSize = 100.0f;
#endif
		buttonsList->setContentSize({ xContentSize, 180.f });
		totalButtonsListHeight = buttonsList->m_contentLayer->getPositionY();
	}
	else {
		buttonsList = nullptr;
		totalButtonsListHeight = 0.f;

		const int buttonsPerPage = 4;
		int totalButtons = static_cast<int>(buttonListToAdd.size());
		int numPages = (totalButtons + buttonsPerPage - 1) / buttonsPerPage;
		if (numPages == 0) numPages = 1;

		const float startY = 265.f;
		const float spacingY = 40.f;

		for (int pageIdx = 0; pageIdx < numPages; pageIdx++) {
			auto pageMenu = cocos2d::CCMenu::create();
			pageMenu->setPosition({ 40.f, 0.f });
			pageMenu->setID(fmt::format("button-page-{}", pageIdx));
			pageMenu->setVisible(pageIdx == 0);

			int startBtn = pageIdx * buttonsPerPage;
			int endBtn = std::min(startBtn + buttonsPerPage, totalButtons);

			for (int b = startBtn; b < endBtn; b++) {
				auto btn = buttonListToAdd[b];
				float btnY = startY - ((b - startBtn) * spacingY);
				btn->setPosition({ 0.f, btnY });
				pageMenu->addChild(btn);
			}

			layerMenuScrollButtons->addChild(pageMenu);
			m_buttonPages.push_back(pageMenu);
		}
	}
}

void BetterPause::createSecondaryButtonsMenu() {
	secondaryMenuButtons = cocos2d::CCMenu::create();
	secondaryMenuButtons->setID("secondary-menu-buttons");
	secondaryMenuButtons->setPosition({ 40.f, 42.f });
	this->addChild(secondaryMenuButtons);

	auto visibleButtonImage = cocos2d::CCSprite::create("BE_eye-on-btn.png"_spr);

	if (!visibleButtonImage)
	{
		visibleButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_reportBtn_001.png");
		this->areTexturesLoaded = false;
	}
	visibleButtonImage->setScale(0.6f);
	this->visibleButton = CCMenuItemSpriteExtra::create(visibleButtonImage, this, (cocos2d::SEL_MenuHandler)&BetterPause::onHide);
	secondaryMenuButtons->addChild(this->visibleButton, -5);

	auto settingsButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
	if (!settingsButtonImage) {
		settingsButtonImage = cocos2d::CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
	}
	settingsButtonImage->setScale(0.6f);
	auto settingsButton = CCMenuItemSpriteExtra::create(settingsButtonImage, this, (cocos2d::SEL_MenuHandler)&BetterPause::onOptionsLayer);
	settingsButton->setID("better-pause-plus-button");
	secondaryMenuButtons->addChild(settingsButton);

	auto firstButtonRect = visibleButton->boundingBox();
	settingsButton->setPositionY(firstButtonRect.getMaxY() + 22.f);

	scrollUpButtonSprite = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
	if (!scrollUpButtonSprite) {
		scrollUpButtonSprite = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
	}
	scrollUpButtonSprite->setRotation(90.f);
	scrollUpButtonSprite->setScale(0.7f);
	scrollUpButton = CCMenuItemSpriteExtra::create(scrollUpButtonSprite, this, (cocos2d::SEL_MenuHandler)&BetterPause::onScrollUpButton);
	scrollUpButton->setPosition({ 0.f, 263.f });
	secondaryMenuButtons->addChild(scrollUpButton);

	scrollDownButtonSprite = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
	if (!scrollDownButtonSprite) {
		scrollDownButtonSprite = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
	}
	scrollDownButtonSprite->setRotation(270.f);
	scrollDownButtonSprite->setScale(0.7f);
	scrollDownButton = CCMenuItemSpriteExtra::create(scrollDownButtonSprite, this, (cocos2d::SEL_MenuHandler)&BetterPause::onScrollDownButton);
	scrollDownButton->setPosition({ 0.f, 65.f });
	secondaryMenuButtons->addChild(scrollDownButton);


	if (Mod::get()->getSettingValue<bool>("disable-arrow-buttons")) {
		scrollUpButton->setVisible(false);
		scrollDownButton->setVisible(false);
	}

	this->updateButtons();
}

void BetterPause::createAudioControls() {
	float musicValue = 1.0f;
	float sfxValue = 1.0f;

	if (Utils::shareFMOD()) {
		musicValue = Utils::shareFMOD()->getBackgroundMusicVolume();
		sfxValue = Utils::shareFMOD()->m_sfxVolume;
	}

	if (std::isnan(musicValue) || std::isinf(musicValue)) musicValue = 1.0f;
	if (std::isnan(sfxValue) || std::isinf(sfxValue)) sfxValue = 1.0f;
	musicValue = std::clamp(musicValue, 0.0f, 1.0f);
	sfxValue = std::clamp(sfxValue, 0.0f, 1.0f);

	sliderPlusMusic = SliderPlus::create("Music", this, (cocos2d::SEL_MenuHandler)&PauseLayer::musicSliderChanged,
		nullptr, nullptr, musicValue);
	sliderPlusMusic->setPosition({ Utils::WinSize().width, Utils::WinSize().height - 60.f });
	sliderPlusMusic->setAnchorPoint({ 1.f, 0.f });
	sliderPlusMusic->setScale(0.9f);
	sliderPlusMusic->setID("slider-music-plus");
	this->addChild(sliderPlusMusic);

	sliderPlusSFX = SliderPlus::create("SFX", this, (cocos2d::SEL_MenuHandler)&PauseLayer::sfxSliderChanged,
		nullptr, nullptr, sfxValue);
	sliderPlusSFX->setPosition({ Utils::WinSize().width, Utils::WinSize().height - 90.f });
	sliderPlusSFX->setAnchorPoint({ 1.f, 0.f });
	sliderPlusSFX->setScale(0.9f);
	sliderPlusSFX->setID("slider-sfx-plus");
	this->addChild(sliderPlusSFX);
}

void BetterPause::createLabels() {
	auto theLevel = Utils::getplayLayerA()->m_level;
	auto levelName = Utils::getplayLayerA()->m_level->m_levelName;
	auto creatorName = Utils::getplayLayerA()->m_level->m_creatorName;
	auto levelType = Utils::getplayLayerA()->m_level->m_levelType;
	auto isPracticeMode = Utils::getplayLayerA()->m_isPracticeMode;

	if (Mod::get()->getSettingValue<bool>("enable-difficulty-face")) {
		this->difficultyFaceNode = this->createDifficultyFace(theLevel, 0.45f);
		if (this->difficultyFaceNode) {
			this->difficultyFaceNode->setPosition({ 62.f, Utils::WinSize().height - 24.f });
			this->addChild(this->difficultyFaceNode);
		}
	}

	levelNameLabel = cocos2d::CCLabelBMFont::create(levelName.c_str(), "goldFont.fnt");
	levelNameLabel->limitLabelWidth(150.f, 1.f, 0.1f);
	levelNameLabel->setAnchorPoint({ 0.f, 0.5f });
	levelNameLabel->setPosition({ 86.f, Utils::WinSize().height - 30.f });
	levelNameLabel->setID("level-name");
	this->addChild(levelNameLabel);

	if (!Mod::get()->getSettingValue<bool>("disable-creator-label")) {
		std::string formattedCreatorName = Utils::getFormattedCreatorName(creatorName, levelType);

		bool disableRatingLabel = Mod::get()->getSettingValue<bool>("disable-rating-plus-label");
		bool disableIconRatingLabel = Mod::get()->getSettingValue<bool>("disable-icon-rating-plus-label");

		if (!disableRatingLabel) {
			std::string formattedRatingString = Utils::buildStarRatingString(theLevel->m_stars.value(), theLevel->m_starsRequested, theLevel->isPlatformer());
			formattedCreatorName += " | " + formattedRatingString;
		}

		creatorNameLabel = cocos2d::CCLabelBMFont::create(formattedCreatorName.c_str(), "bigFont.fnt");
		creatorNameLabel->limitLabelWidth(150.f, 0.3f, 0.1f);
		creatorNameLabel->setAnchorPoint({ 0.f, 0.5f });
		creatorNameLabel->setScale(0.3f);
		creatorNameLabel->setPosition({ 87.f, Utils::WinSize().height - 18.f });
		creatorNameLabel->setID("creator-name");
		this->addChild(creatorNameLabel);

		if (!disableRatingLabel && !disableIconRatingLabel) {
			auto iconRatingtxt = theLevel->isPlatformer() ? "moon_small01_001.png" : "star_small01_001.png";
			auto iconRating = cocos2d::CCSprite::createWithSpriteFrameName(iconRatingtxt);
			iconRating->setPosition({ 87.f + creatorNameLabel->getContentSize().width * creatorNameLabel->getScale() + 10.f, Utils::WinSize().height - 18.f });
			this->addChild(iconRating);
		}
	}


	levelTypeLabel = cocos2d::CCLabelBMFont::create(Utils::getNameLevelType(Utils::getplayLayerA()->m_level->m_levelType).c_str(), "bigFont.fnt");
	levelTypeLabel->setScale(0.3f);
	levelTypeLabel->setPosition({ 86.f, Utils::WinSize().height - 45.f });
	levelTypeLabel->setAnchorPoint({ 0.f, 1.f });
	levelTypeLabel->setID("level-type");
	this->addChild(levelTypeLabel);

	levelStatusLabel = cocos2d::CCLabelBMFont::create(Utils::getplayLayerA()->m_isPracticeMode ? "Practice Mode" : "Normal Mode", "bigFont.fnt");
	levelStatusLabel->setScale(0.3f);
	levelStatusLabel->setColor(isPracticeMode ? cocos2d::ccColor3B{ 0, 255, 255 } : cocos2d::ccColor3B{ 0, 255, 0 });
	levelStatusLabel->setPosition({ 195.f, Utils::WinSize().height - 45.f });
	levelStatusLabel->setAnchorPoint({ 0.f, 1.f });
	levelStatusLabel->setID("level-status");
	this->addChild(levelStatusLabel);

	std::string attemptColor;
	std::string timeLabelFormat;

	if (Utils::getplayLayerA()->m_isPracticeMode) {
		attemptColor = "<cj>";
		timeLabelFormat = Utils::getplayLayerA()->m_level->isPlatformer() ? "Time Total: <cj>%02d:%02d</c>" : "Time: <cj>%02d:%02d</c>";
	}
	else {
		attemptColor = "<cg>";
		timeLabelFormat = Utils::getplayLayerA()->m_level->isPlatformer() ? "Time Total: <cg>%02d:%02d</c>" : "Time: <cg>%02d:%02d</c>";
	}

	auto currentAttemptText = std::string(cocos2d::CCString::createWithFormat("Attempt: %s%i</c>", attemptColor.c_str(), Utils::getTotalAttemptsPlayLayer())->getCString());
	currentAttemptLabel = TextArea::create(currentAttemptText, "bigFont.fnt", 0.3f, Utils::WinSize().width / 2.f, {0.f, 1.f}, 0.f, false, 0);
	currentAttemptLabel->setPosition({ 86.f, Utils::WinSize().height - 60.f });
	currentAttemptLabel->setAnchorPoint({ 0.f, 0.f });
	currentAttemptLabel->setID("current-attempt");
	this->addChild(currentAttemptLabel);

	int totalSeconds = Utils::getTotalSecondsPlayLayer();
	if (Utils::getplayLayerA()->m_level->isPlatformer()) {
		totalSeconds = BetterPause::totalLevelTimeBackup;
	}
	int minutes = totalSeconds / 60;
	int seconds = totalSeconds % 60; 

	auto currentTimeText = std::string(cocos2d::CCString::createWithFormat(timeLabelFormat.c_str(), minutes, seconds)->getCString());
	currentTimeLabel = TextArea::create(currentTimeText, "bigFont.fnt", 0.3f, Utils::WinSize().width / 2.f, { 0.f, 1.f }, 0.f, false, 0);
	currentTimeLabel->setPosition({ 195.f, Utils::WinSize().height - 60.f });
	currentTimeLabel->setAnchorPoint({ 0.f, 0.f });
	currentTimeLabel->setID("current-time");
	this->addChild(currentTimeLabel);
}

void BetterPause::createBars() {
	bool usePlayerTheme = Mod::get()->getSettingValue<bool>("enable-player-theme");
	auto col1 = usePlayerTheme ? BetterPauseTheme::getPlayerCol1() : cocos2d::ccColor3B{ 0, 255, 0 };
	auto col2 = usePlayerTheme ? BetterPauseTheme::getPlayerCol2() : cocos2d::ccColor3B{ 0, 255, 255 };
	createAndSetupBar(normalBarPercentage, col1, !Utils::getplayLayerA()->m_isPracticeMode, Utils::getPercentageNowFix(), Utils::getplayLayerA()->m_level->m_normalPercent, { 86.f, Utils::WinSize().height - 90.f }, "normal-bar");
	createAndSetupBar(practiceBarPercentage, col2, Utils::getplayLayerA()->m_isPracticeMode, Utils::getPercentageNowFix(), Utils::getplayLayerA()->m_level->m_practicePercent, { 86.f, Utils::WinSize().height - 125.f }, "practice-bar");

	if (normalBarPercentage) {
		auto stats = SessionStatsManager::get();
		normalBarPercentage->addMilestones(stats->m_sessionBest, stats->m_lastDeathPercent, CoinsViewerSprites::coinsInVector);
	}
}

void BetterPause::createAndSetupBar(BarBetterShow*& bar, const cocos2d::ccColor3B& color, bool isVisible, float currentPercentage, float targetPercentage, const cocos2d::CCPoint& position, std::string id) {
	bar = BarBetterShow::create(color, isVisible, isVisible, currentPercentage, targetPercentage);
	bar->setPosition(position);
	bar->setScale(0.5f);
	bar->m_pBarBase->setVisible(true);
	bar->m_pBarBase->setOpacity(Utils::convertOpacitySimplf(0.2f));
	if (id != "not-a-string") bar->setID(id);
	this->addChild(bar);
}

void BetterPause::createExtras() {

	if (Mod::get()->getSettingValue<bool>("enabled-info-button")) {
		thirdMenu = cocos2d::CCMenu::create();
		thirdMenu->setPosition(0.f, 0.f);
		this->addChild(thirdMenu);

		auto infoButtonSprite = ButtonSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
		infoButtonSprite->setScale(0.6f);
		auto infoButton = CCMenuItemSpriteExtra::create(infoButtonSprite, thirdMenu, (cocos2d::SEL_MenuHandler)&BetterPause::onInfoLevelOpen);
		infoButton->setPosition({ 75.f, 287.f });
		thirdMenu->addChild(infoButton);
	}

	if (Mod::get()->getSettingValue<bool>("enabled-coins-viewer")) {
		coinViewer = CoinsViewerSprites::create(PlayLayer::get()->m_level->m_levelType == GJLevelType::Editor);
		coinViewer->setScale(0.3f);
		coinViewer->setPosition({ 257.f, Utils::WinSize().height - 20.f });
		this->addChild(coinViewer);
	}
}


void BetterPause::onInfoLevelOpen(cocos2d::CCObject* sender) {
	static LevelPage* lvlInfo = nullptr;
	if (!lvlInfo) {
		lvlInfo = LevelPage::create(0);
	}

	lvlInfo->m_level = Utils::getplayLayerA()->m_level;
	lvlInfo->onInfo(sender);
	lvlInfo->m_level = 0;
}

void BetterPause::onLevelInfoLayer(cocos2d::CCObject* pSender) {
	if (Utils::getplayLayerA()) {
		auto infoLayer = InfoLayer::create(Utils::getplayLayerA()->m_level, nullptr, nullptr, nullptr);
		infoLayer->show();
	}
}

void BetterPause::musicSliderChanged(cocos2d::CCObject* pSender) {
	if (this->pauseLayer) {
		this->pauseLayer->musicSliderChanged(pSender);
	}
	if (this->musicSlider && this->musicSlider->getThumb()) {
		float valueV = this->musicSlider->getThumb()->getValue();
		if (std::isnan(valueV) || std::isinf(valueV)) valueV = 1.0f;
		valueV = std::clamp(valueV, 0.0f, 1.0f);
		int intPct = std::clamp(static_cast<int>(std::round(valueV * 100.f)), 0, 100);
		if (this->musicVolumeSettingsLabel) {
			this->musicVolumeSettingsLabel->setString(
				cocos2d::CCString::createWithFormat("%i%%", intPct)->getCString());
		}
	}
}

void BetterPause::sfxSliderChanged(cocos2d::CCObject* pSender) {
	if (this->pauseLayer) {
		this->pauseLayer->sfxSliderChanged(pSender);
	}
	if (this->sfxSlider && this->sfxSlider->getThumb()) {
		float valueV = this->sfxSlider->getThumb()->getValue();
		if (std::isnan(valueV) || std::isinf(valueV)) valueV = 1.0f;
		valueV = std::clamp(valueV, 0.0f, 1.0f);
		int intPct = std::clamp(static_cast<int>(std::round(valueV * 100.f)), 0, 100);
		if (this->sfxVolumeSettingsLabel) {
			this->sfxVolumeSettingsLabel->setString(
				cocos2d::CCString::createWithFormat("%i%%", intPct)->getCString());
		}
	}
}

void BetterPause::onSetMusicVolume(cocos2d::CCObject* pSender) {
	auto popup = SetVolumenPopup::create(this->musicSlider);
	auto zOrderP = CCScene::get()->getHighestChildZ();
	popup->show();
	popup->setZOrder(zOrderP);
}

void BetterPause::onSetSfxVolume(cocos2d::CCObject* pSender) {
	auto popup = SetVolumenPopup::create(this->sfxSlider);
	popup->setID("popup-betterpause");
	auto zOrderP = CCScene::get()->getHighestChildZ();
	popup->show();
	popup->setZOrder(zOrderP);
}

void BetterPause::createToggleButtonWithGameVariable(const char* key, cocos2d::CCMenu* menu, std::string caption, cocos2d::CCPoint pos, float size, bool twoColumns, std::string id) {
	auto toggleButton = CCMenuItemToggler::createWithStandardSprites(this, (cocos2d::SEL_MenuHandler)&BetterPause::onToggleWithGameVariable, size + 0.2f);
	toggleButton->toggle(Utils::shareManager()->getGameVariable(key));
	toggleButton->setTag(std::stoi(key));
	toggleButton->setPosition(menu->convertToNodeSpace(pos));
	if (menu)
	{
		menu->addChild(toggleButton);
	}

	auto text = cocos2d::CCLabelBMFont::create(caption.c_str(), "bigFont.fnt");
	float labelWidth = twoColumns ? (250.f * size) : (500.f * size);
	text->limitLabelWidth(labelWidth, size, 0.1f);
	text->setAlignment(cocos2d::kCCTextAlignmentRight);
	text->setPosition({ pos.x - 15.f, pos.y });
	text->setAnchorPoint({ 1.f, 0.5f });
	if (id != "not-a-string") text->setID(id);
	this->addChild(text);
}

void BetterPause::onToggleWithGameVariable(cocos2d::CCObject* pSender) {
	int tagValue = static_cast<int>(reinterpret_cast<cocos2d::CCNode*>(pSender)->getTag());
	std::stringstream ss;
	ss << std::setw(4) << std::setfill('0') << tagValue;
	std::string keyCode = ss.str();
	Utils::shareManager()->setGameVariable(keyCode.c_str(), !Utils::shareManager()->getGameVariable(keyCode.c_str()));
}

void BetterPause::createToggleButton(cocos2d::SEL_MenuHandler callback, bool on,
	cocos2d::CCMenu* menu, std::string caption, cocos2d::CCPoint pos, float size,
	bool twoColumns, int tag, std::string id) {
	auto toggleButton = CCMenuItemToggler::createWithStandardSprites(this, callback, size + 0.2f);
	toggleButton->toggle(on);
	toggleButton->setPosition(menu->convertToNodeSpace(pos));
	if (tag != -1) {
		toggleButton->setTag(tag);
	}

	if (menu)
	{
		menu->addChild(toggleButton);
	}

	auto text = cocos2d::CCLabelBMFont::create(caption.c_str(), "bigFont.fnt");
	float labelWidth = twoColumns ? (250.f * size) : (500.f * size);
	text->limitLabelWidth(labelWidth, size, 0.1f);
	text->setAlignment(cocos2d::kCCTextAlignmentRight);
	text->setPosition({ pos.x - 15.f, pos.y });
	text->setAnchorPoint({ 1.f, 0.5f });
	if (id != "not-a-string") text->setID(id);
	this->addChild(text);

	if (std::string(caption.c_str()) == "Practice Music Sync" && !GameStatsManager::sharedState()->isItemUnlocked(UnlockType::GJItem, 0x11)) {
		reinterpret_cast<CCSprite*>(reinterpret_cast<CCMenuItemSpriteExtra*>(toggleButton->getChildren()->objectAtIndex(0))->getChildren()->objectAtIndex(0))->setColor({ 150,150,150 });
		reinterpret_cast<CCSprite*>(reinterpret_cast<CCMenuItemSpriteExtra*>(toggleButton->getChildren()->objectAtIndex(1))->getChildren()->objectAtIndex(0))->setColor({ 150,150,150 });
		text->setColor({ 150,150,150 });
	}

}

void BetterPause::onOptionsLayer(cocos2d::CCObject* pSender) {
	auto popup = MoreOptionsPauseLayer::create(this);
	if (popup) {
		popup->setID("popup-betterpause");
		popup->show();
	}
}

void BetterPause::onHide(cocos2d::CCObject* pSender) {
	this->isHidden = !this->isHidden;
	pauseLayer->setOpacity(this->isHidden ? 0 : 75);

	for (size_t i = 0; i < this->getChildrenCount(); i++)
	{
		auto node = reinterpret_cast<cocos2d::CCNode*>(this->getChildren()->objectAtIndex(i));
		node->setVisible(!this->isHidden);
	}

	for (size_t i = 0; i < pauseLayer->getChildrenCount(); i++)
	{
		auto node = reinterpret_cast<cocos2d::CCNode*>(pauseLayer->getChildren()->objectAtIndex(i));
		if (typeMenuCreate == 2) {
			node->setVisible(!this->isHidden);
		}
		else {
			node->setVisible(false);
		}
	}

	if (typeMenuCreate == 3) {
		this->setVisibleNodesSimplePause(!this->isHidden);
	}

	if (!this->isHidden)
	{
		auto Fnode = reinterpret_cast<cocos2d::CCNode*>(pauseLayer->getChildren()->objectAtIndex(0));
		Fnode->setVisible(true);
	}

	this->setVisible(true);
	this->secondaryMenuButtons->setVisible(true);

	for (size_t i = 0; i < this->secondaryMenuButtons->getChildrenCount(); i++)
	{
		auto node = reinterpret_cast<cocos2d::CCNode*>(this->secondaryMenuButtons->getChildren()->objectAtIndex(i));
		node->setVisible(!this->isHidden);
	}

	if (areTexturesLoaded)
	{
		typeinfo_cast<cocos2d::CCSprite*>(visibleButton->getNormalImage())->initWithFile(this->isHidden ? "BE_eye-off-btn.png"_spr : "BE_eye-on-btn.png"_spr);
	}
	visibleButton->setVisible(true);
	visibleButton->setOpacity(this->isHidden ? 50 : 255);
	if (!m_useScrollLayer) {
		for (size_t i = 0; i < m_buttonPages.size(); i++) {
			m_buttonPages[i]->setVisible(!this->isHidden && (int)i == m_currentButtonPage);
		}
	}
	this->updateButtons();
}

void BetterPause::onEditorHack(cocos2d::CCObject* pSender) {

	GJLevelType origType = Utils::getplayLayerA()->m_level->m_levelType;
	Utils::getplayLayerA()->m_level->m_levelType = GJLevelType::Editor;
	this->pauseLayer->onEdit(pSender);
	if (Utils::getplayLayerA()) {
		Utils::getplayLayerA()->m_level->m_levelType = origType;
	}
}

bool BetterPause::scrollWheel(float y, float x) {
	bool handled = CCLayer::scrollWheel(y, x);

	if (Mod::get()->getSettingValue<int64_t>("type-pause") != 1) {
		return handled;
	}

	if (m_useScrollLayer && buttonsList) {
		buttonsList->scrollWheel(y, x);
		this->updateButtons();
		return true;
	}
	else if (!m_useScrollLayer && !m_buttonPages.empty()) {
		if (y > 0.5f) {
			this->onScrollUpButton(nullptr);
			return true;
		}
		else if (y < -0.5f) {
			this->onScrollDownButton(nullptr);
			return true;
		}
	}
	return handled;
}

void BetterPause::ccTouchMoved(CCTouch* pTouch, CCEvent* pEvent) {
	CCLayer::ccTouchMoved(pTouch, pEvent);
	this->updateButtons();
}

void BetterPause::onRedirectionToggle(cocos2d::CCObject* pSender) {
	auto toggleButton = reinterpret_cast<CCMenuItemToggler*>(pSender);
	if (!toggleButton) return;

	auto toggleTag = toggleButton->getTag();
	int idx = -toggleTag - 2;
	auto gm = GameManager::sharedState();
	log::info("[BetterPause] onRedirectionToggle tag={} idx={}", toggleTag, idx);

	static const char* const kGameOptionVars[9] = {
		"0026", // Auto-Retry
		"0027", // Auto-Checkpoints
		"0068", // Quick Checkpoints
		"0074", // Show Restart Button
		"0071", // Hide Practice Buttons
		"0015", // Flip Pause Button
		"0109", // Show Info in Pause
		nullptr, // Show ProgressBar
		"0040"  // Show %
	};

	if (idx == 7) {
		gm->m_showProgressBar = !gm->m_showProgressBar;
		if (auto pl = Utils::getplayLayerA()) {
			if (pl->m_progressBar) {
				pl->m_progressBar->setVisible(gm->m_showProgressBar);
			}
		}
	}
	else if (idx >= 0 && idx < 9 && kGameOptionVars[idx] != nullptr) {
		gm->toggleGameVariable(kGameOptionVars[idx]);
	}

	this->clearQuickSettings();
}

void BetterPause::clearQuickSettings() {
	BetterPause::quickSettingsNamesG.clear();
	BetterPause::quickSettingsNumbersG.clear();
	BetterPause::quickSettingsEnabledG.clear();
	BetterPause::quickSettingsNames.clear();
	BetterPause::quickSettingsDescriptions.clear();
	BetterPause::quickSettingsKeys.clear();
}

void BetterPause::onPracticeMusicSyncRedirection(cocos2d::CCObject* pSender) {
	auto toggleButton = reinterpret_cast<CCMenuItemToggler*>(pSender);
	auto gsm = GameStatsManager::sharedState();
	log::info("[BetterPause] onPracticeMusicSyncRedirection unlocked={} enabled={}",
		gsm->isItemUnlocked(UnlockType::GJItem, 0x11),
		gsm->isItemEnabled(UnlockType::GJItem, 0x11));

	if (!gsm->isItemUnlocked(UnlockType::GJItem, 0x11)) {
		if (toggleButton) {
			toggleButton->m_offButton->setVisible(true);
			toggleButton->m_onButton->setVisible(false);
			toggleButton->toggle(true);
		}
		FLAlertLayer::create(
			"Practice Music Sync",
			"You must unlock the <cy>Music Unlocker</c> in the Diamond Shop to use Practice Music Sync.",
			"OK"
		)->show();
	}
	else {
		bool enabled = gsm->isItemEnabled(UnlockType::GJItem, 0x11);
		gsm->toggleEnableItem(UnlockType::GJItem, 0x11, !enabled);
	}

	this->clearQuickSettings();
}

void BetterPause::findButtonsRecursively(CCNode* node, std::vector<std::string>& buttonIds, std::vector<CCMenuItemSpriteExtra*>& buttonsExternals) {
	if (!node)
		return;


	auto button = dynamic_cast<CCMenuItemSpriteExtra*>(node);
	if (button) {
		auto id = button->getID();
		if (std::find(buttonIds.begin(), buttonIds.end(), id) == buttonIds.end()) {
			buttonsExternals.push_back(button);
		}
	}

	for (size_t i = 0; i < node->getChildrenCount(); i++)
	{
		BetterPause::findButtonsRecursively(typeinfo_cast<CCNode*>(node->getChildren()->objectAtIndex(i)), buttonIds, buttonsExternals);
	}
}


void BetterPause::onScrollUpButton(cocos2d::CCObject* sender) {
	if (!m_useScrollLayer) {
		if (m_currentButtonPage > 0 && m_currentButtonPage < (int)m_buttonPages.size()) {
			m_buttonPages[m_currentButtonPage]->setVisible(false);
			m_currentButtonPage--;
			m_buttonPages[m_currentButtonPage]->setVisible(true);
			this->updateButtons();
		}
		return;
	}

	if (!buttonsList || !buttonsList->m_contentLayer) return;

	float pageStep = 140.0f;
	float currentY = buttonsList->m_contentLayer->getPositionY();
	float targetY = currentY - pageStep;
	if (targetY < totalButtonsListHeight) {
		targetY = totalButtonsListHeight;
	}

	buttonsList->m_contentLayer->stopAllActions();
	buttonsList->m_contentLayer->runAction(CCSequence::create(
		CCEaseSineOut::create(CCMoveTo::create(0.12f, ccp(buttonsList->m_contentLayer->getPositionX(), targetY))),
		CCCallFunc::create(this, callfunc_selector(BetterPause::updateButtons)),
		nullptr
	));
}

void BetterPause::onScrollDownButton(cocos2d::CCObject* sender) {
	if (!m_useScrollLayer) {
		if (m_currentButtonPage >= 0 && m_currentButtonPage < (int)m_buttonPages.size() - 1) {
			m_buttonPages[m_currentButtonPage]->setVisible(false);
			m_currentButtonPage++;
			m_buttonPages[m_currentButtonPage]->setVisible(true);
			this->updateButtons();
		}
		return;
	}

	if (!buttonsList || !buttonsList->m_contentLayer) return;

	float pageStep = 140.0f;
	float currentY = buttonsList->m_contentLayer->getPositionY();
	float targetY = currentY + pageStep;
	if (targetY > 0.0f) {
		targetY = 0.0f;
	}

	buttonsList->m_contentLayer->stopAllActions();
	buttonsList->m_contentLayer->runAction(CCSequence::create(
		CCEaseSineOut::create(CCMoveTo::create(0.12f, ccp(buttonsList->m_contentLayer->getPositionX(), targetY))),
		CCCallFunc::create(this, callfunc_selector(BetterPause::updateButtons)),
		nullptr
	));
}

void BetterPause::adjustLayerForAspectRatio() {

	auto director = cocos2d::CCDirector::sharedDirector();
	auto size = director->getWinSize();
	float aspectRatio = size.width / size.height;
	float aspectRatioReverse = size.height / size.width;
	auto respect = aspectRatio < 1.7;

	auto scale_value = [](float value) {
		if (value <= 0.2) {
			return 0.1f;
		}
		else if (value <= 2.0) {
			return 0.2f;
		}
		else if (value <= 20.f) {
			return 0.3f;
		}
		else {
			return 0.4f;
		}
		};

	if (aspectRatio > (570.f / 320.f)) {
		float displacementX = (size.width / 2) - (570.f / 2);
		if (this->getChildren()) {
			for (auto child : CCArrayExt<CCNode*>(this->getChildren())) {
				if (auto child2 = dynamic_cast<ChallengesPage*>(child); child2) {
					auto mainLayer = child2->m_mainLayer;
					float originalX = mainLayer->getPositionX();
					float newX = originalX - displacementX;
					mainLayer->setPositionX(newX);
					continue;
				}
				float originalX = child->getPositionX();
				float newX = originalX + displacementX;
				if (originalX > size.width / 2) {
					newX = originalX - displacementX;
				}
				child->setPositionX(newX);
			}
		}
	}
	else if (aspectRatio < (570.f / 320.f)) {
		float displacementY = (size.height / 2) - (320.f / 2);
		if (this->getChildren()) {
			for (auto child : CCArrayExt<CCNode*>(this->getChildren())) {
				if (auto child2 = dynamic_cast<ChallengesPage*>(child); child2) {
					auto mainLayer = child2->m_mainLayer;
					float originalY = mainLayer->getPositionY();
					float newY = originalY + (displacementY / 2);
					mainLayer->setPositionY(newY);
					continue;
				}
				if (layerMenuScrollButtons == child) {
					if (buttonsList) {
						float originalY = buttonsList->getPositionY();
						float newY = originalY + displacementY;
						buttonsList->setPositionY(newY);
					}
					else {
						float originalY = child->getPositionY();
						float newY = originalY + displacementY;
						child->setPositionY(newY);
					}
					continue;
				}
				float originalY = child->getPositionY();
				float newY = originalY + displacementY;
				if (originalY > size.height / 2) {
					newY = originalY - displacementY;
				}
				child->setPositionY(newY);
			}
		}
	}


	if (respect) {
		if (this->volumeSettingsLabel) this->volumeSettingsLabel->setPositionX((this->volumeSettingsLabel->getPositionX() + 40.f));
		if (this->questsLabel) this->questsLabel->setPositionX(this->questsLabel->getPositionX() + 40.f);
		if (this->sliderPlusMusic) this->sliderPlusMusic->setScale(this->sliderPlusMusic->getScale() - scale_value(1.7 - round(aspectRatio * 10.f) / 10.f));
		if (this->sliderPlusSFX) this->sliderPlusSFX->setScale(this->sliderPlusSFX->getScale() - scale_value(1.7 - round(aspectRatio * 10.f) / 10.f));
		if (this->questMenu && this->questMenu->m_mainLayer) this->questMenu->m_mainLayer->setScale(this->questMenu->m_mainLayer->getScale() - (scale_value(1.7 - round(aspectRatio * 10.f) / 10.f) - 0.05f));
	}

	return;

	if (Utils::isRoundAspectRatio(534.0f / 320.0f)) {
		this->musicSlider->setScale(0.7f);
		this->musicSlider->setPosition({ Utils::WinSize().width - 143.f, Utils::WinSize().height - 106.f });
		this->sfxSlider->setScale(0.7f);
		this->sfxSlider->setPosition({ Utils::WinSize().width - 143.f, Utils::WinSize().height - 137.f });
		this->musicVolumeLabel->setPosition({ Utils::WinSize().width - 240.f, Utils::WinSize().height - 57.f });
		this->sfxVolumeSettingsLabel->setPosition({ Utils::WinSize().width - 236.f, Utils::WinSize().height - 87.f });
	}



	if (Utils::isSpecificAspectRatio(4.f / 3.f) || Utils::isSpecificAspectRatio(3.f / 2.f) || Utils::isSpecificAspectRatio(5.f / 4.f)
		|| (Utils::isRoundAspectRatio(4.f / 3.f) || Utils::isRoundAspectRatio(3.f / 2.f) || Utils::isRoundAspectRatio(5.f / 4.f)))
	{

		this->musicVolumeLabel->setScale(0.4f);
		musicVolumeLabel->setPositionX(musicVolumeLabel->getPositionX() + 70.f);
		this->sfxVolumeSettingsLabel->setScale(0.4f);
		sfxVolumeSettingsLabel->setPositionX(sfxVolumeSettingsLabel->getPositionX() + 70.f);
		this->musicSlider->setScale(0.5f);
		musicSlider->setPositionX(musicSlider->getPositionX() + 35.f);
		this->sfxSlider->setScale(0.5f);
		sfxSlider->setPositionX(sfxSlider->getPositionX() + 35.f);
		musicSlider->setPositionY(musicSlider->getPositionY() - 58.f);
		sfxSlider->setPositionY(sfxSlider->getPositionY() - 58.f);
		this->volumeSettingsLabel->setScale(0.4f);
		this->questsLabel->setScale(0.4f);
		if (questMenu)
		{
			questMenu->setScale(0.5f);
			questMenu->setPositionX(questMenu->getPositionX() + 35.f);
		}
		else if (this->questButtonAlt)
		{
			this->questButtonAlt->setScale(0.5f);
		}

		this->musicVolumeLabel->setPosition({ Utils::WinSize().width - 190.f, Utils::WinSize().height - 57.f });
		this->sfxVolumeSettingsLabel->setPosition({ Utils::WinSize().width - 188.f, Utils::WinSize().height - 87.f });
		this->musicSlider->setPosition({ Utils::WinSize().width - 112.f, Utils::WinSize().height - 148.f });
		this->sfxSlider->setPosition({ Utils::WinSize().width - 112.f, Utils::WinSize().height - 178.f });
		this->musicVolumeButton->setPosition({ Utils::WinSize().width - 32.f, Utils::WinSize().height - 57.f });
		this->sfxVolumeButton->setPosition({ Utils::WinSize().width - 32.f, Utils::WinSize().height - 87.f });
		this->volumeSettingsLabel->setPosition({ Utils::WinSize().width - 126.f, Utils::WinSize().height - 29.f });
		this->questsLabel->setPosition({ Utils::WinSize().width - 124.f, Utils::WinSize().height - 140.f });
		if (questMenu) {
			questMenu->setPosition({ 123.f, -50.f });
		}
		else if (this->questButtonAlt) {
			this->questButtonAlt->setPosition(Utils::WinSize().width - 210.f, 120.f);
		}
	}
	if (Utils::isSpecificAspectRatio(3.f / 2.f)) {
		this->musicSlider->setPositionY(this->musicSlider->getPositionY() + 10.f);
		this->sfxSlider->setPositionY(this->sfxSlider->getPositionY() + 10.f);
	}
	if (Utils::isSpecificAspectRatio(5.f / 4.f)) {
		this->musicSlider->setPositionY(this->musicSlider->getPositionY() - 6.f);
		this->sfxSlider->setPositionY(this->sfxSlider->getPositionY() - 6.f);
	}
}

void BetterPause::updateButtons() {
	if (typeMenuCreate != 1 && typeMenuCreate != 4) {
		return;
	}

	if (!m_useScrollLayer) {
		if (Mod::get()->getSettingValue<bool>("disable-arrow-buttons") || this->isHidden || m_buttonPages.empty()) {
			if (this->scrollUpButton) this->scrollUpButton->setVisible(false);
			if (this->scrollDownButton) this->scrollDownButton->setVisible(false);
		}
		else {
			if (this->scrollUpButton) this->scrollUpButton->setVisible(m_currentButtonPage > 0);
			if (this->scrollDownButton) this->scrollDownButton->setVisible(m_currentButtonPage < (int)m_buttonPages.size() - 1);
		}
		return;
	}

	if (!Mod::get()->getSettingValue<bool>("disable-arrow-buttons") && !this->isHidden && buttonsList && buttonsList->m_contentLayer) {
		if (totalButtonsListHeight < -5.f) {
			if (buttonsList->m_contentLayer->getPositionY() <= totalButtonsListHeight + 5.f) {
				this->scrollUpButton->setVisible(false);
				this->scrollDownButton->setVisible(true);
			}
			else if (buttonsList->m_contentLayer->getPositionY() >= -5.f) {
				this->scrollUpButton->setVisible(true);
				this->scrollDownButton->setVisible(false);
			}
			else {
				this->scrollUpButton->setVisible(true);
				this->scrollDownButton->setVisible(true);
			}
		}
		else {
			this->scrollUpButton->setVisible(false);
			this->scrollDownButton->setVisible(false);
		}
	}

	if (buttonsList && buttonsList->m_contentLayer && buttonsList->m_contentLayer->getChildren()) {
		for (auto child : CCArrayExt<CCNode*>(buttonsList->m_contentLayer->getChildren())) {
			CCPoint nodeWorldPos = buttonsList->m_contentLayer->convertToWorldSpace(child->getPosition());

			float disappearY = buttonsList->getPositionY() + buttonsList->getContentSize().height;
			float disappearY2 = buttonsList->getPositionY() - buttonsList->getContentSize().height;

			if (nodeWorldPos.y > disappearY + child->getContentSize().height / 2) {
				child->setVisible(false);
			}

			if (nodeWorldPos.y < disappearY2 - child->getContentSize().height / 2) {
				child->setVisible(false);
			}

			float topCutOff = buttonsList->getPositionY() + buttonsList->getContentSize().height - (15.f * static_cast<float>(Mod::get()->getSettingValue<double>("tolerance-in-buttons-list")));
			float bottomCutOff = buttonsList->getPositionY() + (15.f * static_cast<float>(Mod::get()->getSettingValue<double>("tolerance-in-buttons-list")));

			if (child->getChildren() && child->getChildren()->count() > 0) {
				if (auto innerMenu = typeinfo_cast<cocos2d::CCMenu*>(child->getChildren()->objectAtIndex(0))) {
					if (nodeWorldPos.y > topCutOff || nodeWorldPos.y < bottomCutOff) {
						innerMenu->setEnabled(false);
					}
					else {
						innerMenu->setEnabled(true);
					}
				}
			}
		}
	}
}

void BetterPause::createToggleButtonOldMethod(cocos2d::SEL_MenuHandler callback, bool on,
	cocos2d::CCMenu* menu, std::string caption, cocos2d::CCPoint pos, int tag, std::string id) {

	auto toggleButton = CCMenuItemToggler::createWithStandardSprites(this, callback, 0.6f);
	toggleButton->toggle(on);
	toggleButton->setSizeMult(0.6f);
	toggleButton->setTag(tag);
	toggleButton->setPosition(menu->convertToNodeSpace(pos));
	if (menu) {
		menu->addChild(toggleButton);
	}

	auto text = cocos2d::CCLabelBMFont::create(caption.c_str(), "bigFont.fnt");
	text->limitLabelWidth(80.f, 0.4f, 0.1f);
	text->setAlignment(cocos2d::kCCTextAlignmentLeft);
	text->setPosition(pos);
	text->setPositionX(pos.x + 18.f);
	text->setAnchorPoint({ 0.f, 0.5f });
	if (id != "not-a-string") text->setID(id);
	this->addChild(text);
}

void BetterPause::setEnabledForButtons(bool enabled) {
	if (!m_useScrollLayer) {
		for (auto page : m_buttonPages) {
			if (auto menu = dynamic_cast<CCMenu*>(page)) {
				menu->setEnabled(enabled);
			}
		}
		return;
	}

	if (buttonsList == nullptr) {
		return;
	}

	if (buttonsList->m_contentLayer && buttonsList->m_contentLayer->getChildren()) {
		for (auto child : CCArrayExt<CCNode*>(buttonsList->m_contentLayer->getChildren())) {
			if (child) {
				CCArray* children = child->getChildren();
				if (children && children->count() > 0) {
					CCNode* innerChild = dynamic_cast<CCNode*>(children->objectAtIndex(0));
					if (innerChild) {
						CCMenu* ccmenu = dynamic_cast<CCMenu*>(innerChild);
						if (ccmenu) {
							CCArray* menuItems = ccmenu->getChildren();
							if (menuItems && menuItems->count() > 0) {
								CCMenuItemSpriteExtra* btn = dynamic_cast<CCMenuItemSpriteExtra*>(menuItems->objectAtIndex(0));
								if (btn) {
									btn->unselected();
									btn->setEnabled(enabled);
								}
							}
						}
					}
				}
			}
		}
	}
}

void BetterPause::setVisibleNodesSimplePause(bool isVisible) {
	auto bgPause = dynamic_cast<cocos2d::extension::CCScale9Sprite*>(pauseLayer->getChildByID("background"));
	auto titleLevel = dynamic_cast<cocos2d::CCLabelBMFont*>(pauseLayer->getChildByID("level-name"));
	auto barNormal = dynamic_cast<cocos2d::CCSprite*>(pauseLayer->getChildByID("normal-progress-bar"));
	auto barPractice = dynamic_cast<cocos2d::CCSprite*>(pauseLayer->getChildByID("practice-progress-bar"));
	auto perNormal = dynamic_cast<cocos2d::CCLabelBMFont*>(pauseLayer->getChildByID("normal-progress-label"));
	auto perPractice = dynamic_cast<cocos2d::CCLabelBMFont*>(pauseLayer->getChildByID("practice-progress-label"));
	auto buttonsMenu = dynamic_cast<cocos2d::CCMenu*>(pauseLayer->getChildByID("center-button-menu"));
	auto pointsLabel = dynamic_cast<cocos2d::CCLabelBMFont*>(pauseLayer->getChildByID("points-label"));
	auto timeLabel = dynamic_cast<cocos2d::CCLabelBMFont*>(pauseLayer->getChildByID("play-time"));

	bgPause->setVisible(isVisible);
	titleLevel->setVisible(isVisible);

	if (barNormal)barNormal->setVisible(isVisible);
	if (barPractice)barPractice->setVisible(isVisible);
	if (perNormal)perNormal->setVisible(isVisible);
	if (perPractice)perPractice->setVisible(isVisible);

	if (pointsLabel)pointsLabel->setVisible(isVisible);
	if (timeLabel)timeLabel->setVisible(isVisible);

	buttonsMenu->setVisible(isVisible);
}

cocos2d::CCNode* BetterPause::createDifficultyFace(GJGameLevel* level, float scale) {
	if (!level) return nullptr;

	auto container = cocos2d::CCNode::create();
	container->setID("difficulty-face-node");

	std::string frameName = "difficulty_00_btn_001.png";

	if (level->m_autoLevel) {
		frameName = "difficulty_auto_btn_001.png";
	}
	else if (level->m_demon > 0) {
		switch (level->m_demonDifficulty) {
			case 1: frameName = "difficulty_07_btn2_001.png"; break;
			case 2: frameName = "difficulty_08_btn2_001.png"; break;
			case 4: frameName = "difficulty_09_btn2_001.png"; break;
			case 5: frameName = "difficulty_10_btn2_001.png"; break;
			case 3:
			default: frameName = "difficulty_06_btn2_001.png"; break;
		}
	}
	else {
		int stars = 0;
		if (level->m_stars) {
			stars = level->m_stars.value();
		}
		if (stars == 1) {
			frameName = "difficulty_auto_btn_001.png";
		}
		else if (stars == 2) {
			frameName = "difficulty_01_btn_001.png";
		}
		else if (stars == 3) {
			frameName = "difficulty_02_btn_001.png";
		}
		else if (stars == 4 || stars == 5) {
			frameName = "difficulty_03_btn_001.png";
		}
		else if (stars == 6 || stars == 7) {
			frameName = "difficulty_04_btn_001.png";
		}
		else if (stars == 8 || stars == 9) {
			frameName = "difficulty_05_btn_001.png";
		}
		else {
			int avg = level->getAverageDifficulty();
			if (avg == 1) frameName = "difficulty_01_btn_001.png";
			else if (avg == 2) frameName = "difficulty_02_btn_001.png";
			else if (avg == 3) frameName = "difficulty_03_btn_001.png";
			else if (avg == 4) frameName = "difficulty_04_btn_001.png";
			else if (avg == 5) frameName = "difficulty_05_btn_001.png";
			else frameName = "difficulty_00_btn_001.png";
		}
	}

	auto faceSprite = cocos2d::CCSprite::createWithSpriteFrameName(frameName.c_str());
	if (!faceSprite) {
		if (frameName.find("btn2") != std::string::npos) {
			std::string fallback = frameName;
			auto pos = fallback.find("btn2");
			fallback.replace(pos, 4, "btn");
			faceSprite = cocos2d::CCSprite::createWithSpriteFrameName(fallback.c_str());
		}
		if (!faceSprite) {
			faceSprite = cocos2d::CCSprite::createWithSpriteFrameName("difficulty_00_btn_001.png");
		}
	}

	if (!faceSprite) {
		return nullptr;
	}

	std::string featureFrame = "";
	if (level->m_isEpic == 3) {
		featureFrame = "GJ_epicCoin3_001.png";
	}
	else if (level->m_isEpic == 2) {
		featureFrame = "GJ_epicCoin2_001.png";
	}
	else if (level->m_isEpic == 1) {
		featureFrame = "GJ_epicCoin_001.png";
	}
	else if (level->m_featured > 0) {
		featureFrame = "GJ_featuredCoin_001.png";
	}

	if (!featureFrame.empty()) {
		auto featureSprite = cocos2d::CCSprite::createWithSpriteFrameName(featureFrame.c_str());
		if (featureSprite) {
			featureSprite->setPosition(cocos2d::CCPointZero);
			featureSprite->setScale(1.05f);
			container->addChild(featureSprite, -1);
		}
	}

	faceSprite->setPosition(cocos2d::CCPointZero);
	container->addChild(faceSprite, 0);
	container->setContentSize(faceSprite->getContentSize());
	container->setScale(scale);

	return container;
}

cocos2d::CCNode* BetterPause::createAchievementCard(const std::string& title, const std::string& desc, float percent, bool isPractice, bool isCoins, int coinsCurrent, int coinsTotal) {
	auto card = cocos2d::CCNode::create();
	card->setContentSize({ 145.f, 48.f });

	auto bg = cocos2d::extension::CCScale9Sprite::create("square02_small.png");
	if (bg) {
		bg->setContentSize({ 145.f, 48.f });
		bg->setColor({ 20, 20, 20 });
		bg->setOpacity(160);
		bg->setPosition({ 72.5f, 24.f });
		card->addChild(bg, -1);
	}

	std::string iconFrame = "GJ_lockGray_001.png";
	if (isCoins) {
		iconFrame = "secretCoinUI_001.png";
	}
	else if (percent >= 100.f) {
		iconFrame = "GJ_completesIcon_001.png";
	}
	else if (isPractice) {
		iconFrame = "checkpoint_01_001.png";
	}
	else {
		iconFrame = "rewardBtn_001.png";
	}

	auto icon = cocos2d::CCSprite::createWithSpriteFrameName(iconFrame.c_str());
	if (!icon) {
		icon = cocos2d::CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png");
	}
	if (icon) {
		icon->setScale(0.5f);
		icon->setPosition({ 18.f, 24.f });
		card->addChild(icon);
	}

	auto titleLabel = cocos2d::CCLabelBMFont::create(title.c_str(), "goldFont.fnt");
	titleLabel->limitLabelWidth(75.f, 0.40f, 0.1f);
	titleLabel->setAnchorPoint({ 0.f, 0.5f });
	titleLabel->setPosition({ 35.f, 35.f });
	card->addChild(titleLabel);

	std::string numStr;
	if (isCoins) {
		numStr = fmt::format("{}/{}", coinsCurrent, coinsTotal);
	}
	else {
		numStr = fmt::format("{}%", static_cast<int>(percent));
	}
	auto numLabel = cocos2d::CCLabelBMFont::create(numStr.c_str(), "bigFont.fnt");
	numLabel->setScale(0.28f);
	numLabel->setAnchorPoint({ 1.f, 0.5f });
	numLabel->setPosition({ 138.f, 35.f });
	if (isPractice) {
		numLabel->setColor({ 0, 255, 255 });
	}
	else if (isCoins) {
		numLabel->setColor({ 255, 215, 0 });
	}
	else {
		numLabel->setColor({ 50, 230, 80 });
	}
	card->addChild(numLabel);

	auto descLabel = cocos2d::CCLabelBMFont::create(desc.c_str(), "chatFont.fnt");
	descLabel->limitLabelWidth(100.f, 0.38f, 0.1f);
	descLabel->setAnchorPoint({ 0.f, 0.5f });
	descLabel->setPosition({ 35.f, 22.f });
	descLabel->setColor({ 175, 175, 175 });
	card->addChild(descLabel);

	auto trackBg = cocos2d::extension::CCScale9Sprite::create("square02_small.png");
	if (trackBg) {
		trackBg->setContentSize({ 103.f, 6.f });
		trackBg->setColor({ 35, 35, 35 });
		trackBg->setOpacity(200);
		trackBg->setAnchorPoint({ 0.f, 0.5f });
		trackBg->setPosition({ 35.f, 9.f });
		card->addChild(trackBg);
	}

	float fillPct = std::clamp(percent / 100.0f, 0.0f, 1.0f);
	if (fillPct > 0.01f) {
		auto fill = cocos2d::extension::CCScale9Sprite::create("square02_small.png");
		if (fill) {
			fill->setContentSize({ 103.f * fillPct, 6.f });
			if (isPractice) {
				fill->setColor({ 0, 210, 255 });
			}
			else if (isCoins) {
				fill->setColor({ 255, 205, 30 });
			}
			else {
				fill->setColor({ 40, 220, 75 });
			}
			fill->setAnchorPoint({ 0.f, 0.5f });
			fill->setPosition({ 35.f, 9.f });
			card->addChild(fill);
		}
	}

	return card;
}

void BetterPause::createAchievementsPause() {
	this->clearQuickSettings();
	this->createMainButtonsMenu();
	this->createSecondaryButtonsMenu();
	this->createLabels();
	this->createExtras();

	if (!Utils::getplayLayerA()->m_level->isPlatformer())
	{
		this->createBars();
	}
	else
	{
		this->createPlatformerTimes();
	}

	this->createQuickSettingsButtons();
	this->createCustomSongWidget();
	this->createAudioControls();

	if (this->sliderPlusMusic) {
		this->sliderPlusMusic->setScale(0.78f);
		this->sliderPlusMusic->setPosition({ Utils::WinSize().width - 8.f, Utils::WinSize().height - 24.f });
	}
	if (this->sliderPlusSFX) {
		this->sliderPlusSFX->setScale(0.78f);
		this->sliderPlusSFX->setPosition({ Utils::WinSize().width - 8.f, Utils::WinSize().height - 50.f });
	}

	auto panel = cocos2d::CCNode::create();
	panel->setID("achievements-panel");
	panel->setContentSize({ 160.f, 185.f });

	auto panelBg = cocos2d::extension::CCScale9Sprite::create("square02_small.png");
	if (panelBg) {
		panelBg->setContentSize({ 160.f, 185.f });
		panelBg->setColor({ 0, 0, 0 });
		panelBg->setOpacity(110);
		panelBg->setPosition({ 80.f, 92.5f });
		panel->addChild(panelBg, -1);
	}

	auto titleLabel = cocos2d::CCLabelBMFont::create("Achievements", "goldFont.fnt");
	titleLabel->setScale(0.48f);
	titleLabel->setPosition({ 80.f, 172.f });
	panel->addChild(titleLabel);

	auto theLevel = Utils::getplayLayerA()->m_level;

	float normalPct = static_cast<float>(theLevel->m_normalPercent.value());
	auto cardNormal = this->createAchievementCard(
		"Normal Mode",
		normalPct >= 100.f ? "Level completed!" : "Progress in Normal",
		normalPct,
		false,
		false
	);
	if (cardNormal) {
		cardNormal->setPosition({ 7.5f, 114.f });
		panel->addChild(cardNormal);
	}

	float practicePct = static_cast<float>(theLevel->m_practicePercent);
	auto cardPractice = this->createAchievementCard(
		"Practice Mode",
		practicePct >= 100.f ? "Practice finished!" : "Progress in Practice",
		practicePct,
		true,
		false
	);
	if (cardPractice) {
		cardPractice->setPosition({ 7.5f, 62.f });
		panel->addChild(cardPractice);
	}

	int totalCoins = theLevel->m_coins;
	int collectedCoins = 0;
	if (auto pl = Utils::getplayLayerA()) {
		if (!CoinsViewerSprites::coinsInVector.empty()) {
			for (auto coinObj : CoinsViewerSprites::coinsInVector) {
				if (pl->hasUniqueCoin(reinterpret_cast<EffectGameObject*>(coinObj))) {
					collectedCoins++;
				}
			}
			if (totalCoins == 0) {
				totalCoins = static_cast<int>(CoinsViewerSprites::coinsInVector.size());
			}
		}
	}

	cocos2d::CCNode* cardExtra = nullptr;
	if (totalCoins > 0) {
		float coinsPct = (float)collectedCoins / (float)totalCoins * 100.f;
		cardExtra = this->createAchievementCard(
			"Secret Coins",
			collectedCoins == totalCoins ? "All coins found!" : "Find all coins",
			coinsPct,
			false,
			true,
			collectedCoins,
			totalCoins
		);
	}
	else {
		int sessionBest = SessionStatsManager::get()->m_sessionBest;
		cardExtra = this->createAchievementCard(
			"Session Best",
			"Best run this session",
			static_cast<float>(sessionBest),
			false,
			false
		);
	}

	if (cardExtra) {
		cardExtra->setPosition({ 7.5f, 10.f });
		panel->addChild(cardExtra);
	}

	auto watermark = cocos2d::CCLabelBMFont::create("Concept by Zidnes", "chatFont.fnt");
	watermark->setScale(0.42f);
	watermark->setColor({ 160, 160, 160 });
	watermark->setOpacity(150);
	watermark->setPosition({ 80.f, -7.f });
	panel->addChild(watermark);

	panel->setPosition({ Utils::WinSize().width - 172.f, Utils::WinSize().height / 2.f - 88.f });
	this->achievementsPanel = panel;
	this->addChild(this->achievementsPanel);

	this->adjustLayerForAspectRatio();
}

void BetterPause::applyEntranceAnimations() {
	if (mainMenuButtons) {
		float origScale = mainMenuButtons->getScale();
		mainMenuButtons->setScale(origScale * 0.4f);
		mainMenuButtons->runAction(CCEaseBackOut::create(CCScaleTo::create(0.28f, origScale)));
	}

	if (layerMenuScrollButtons) {
		float origX = layerMenuScrollButtons->getPositionX();
		layerMenuScrollButtons->setPositionX(origX - 35.0f);
		layerMenuScrollButtons->runAction(CCEaseSineOut::create(CCMoveTo::create(0.26f, ccp(origX, layerMenuScrollButtons->getPositionY()))));
	}

	if (difficultyFaceNode) {
		float origScale = difficultyFaceNode->getScale();
		difficultyFaceNode->setScale(0.0f);
		difficultyFaceNode->runAction(CCEaseBackOut::create(CCScaleTo::create(0.30f, origScale)));
	}

	if (levelNameLabel) {
		float origY = levelNameLabel->getPositionY();
		levelNameLabel->setPositionY(origY + 14.0f);
		levelNameLabel->runAction(CCEaseSineOut::create(CCMoveTo::create(0.24f, ccp(levelNameLabel->getPositionX(), origY))));
	}

	if (creatorNameLabel) {
		float origY = creatorNameLabel->getPositionY();
		creatorNameLabel->setPositionY(origY + 12.0f);
		creatorNameLabel->runAction(CCEaseSineOut::create(CCMoveTo::create(0.24f, ccp(creatorNameLabel->getPositionX(), origY))));
	}

	if (normalBarPercentage) {
		float origY = normalBarPercentage->getPositionY();
		normalBarPercentage->setPositionY(origY + 15.0f);
		normalBarPercentage->runAction(CCEaseSineOut::create(CCMoveTo::create(0.25f, ccp(normalBarPercentage->getPositionX(), origY))));
	}

	if (practiceBarPercentage) {
		float origY = practiceBarPercentage->getPositionY();
		practiceBarPercentage->setPositionY(origY + 15.0f);
		practiceBarPercentage->runAction(CCEaseSineOut::create(CCMoveTo::create(0.25f, ccp(practiceBarPercentage->getPositionX(), origY))));
	}

	if (quickSettingsMenu) {
		float origY = quickSettingsMenu->getPositionY();
		quickSettingsMenu->setPositionY(origY - 15.0f);
		quickSettingsMenu->runAction(CCEaseSineOut::create(CCMoveTo::create(0.26f, ccp(quickSettingsMenu->getPositionX(), origY))));
	}

	if (achievementsPanel) {
		float origX = achievementsPanel->getPositionX();
		achievementsPanel->setPositionX(origX + 50.0f);
		achievementsPanel->runAction(CCEaseBackOut::create(CCMoveTo::create(0.32f, ccp(origX, achievementsPanel->getPositionY()))));
	}

	if (sliderPlusMusic) {
		float origX = sliderPlusMusic->getPositionX();
		sliderPlusMusic->setPositionX(origX + 35.0f);
		sliderPlusMusic->runAction(CCEaseSineOut::create(CCMoveTo::create(0.26f, ccp(origX, sliderPlusMusic->getPositionY()))));
	}

	if (sliderPlusSFX) {
		float origX = sliderPlusSFX->getPositionX();
		sliderPlusSFX->setPositionX(origX + 35.0f);
		sliderPlusSFX->runAction(CCEaseSineOut::create(CCMoveTo::create(0.28f, ccp(origX, sliderPlusSFX->getPositionY()))));
	}
}

void BetterPause::applyIdleAnimations() {
	if (visibleButton) {
		float origScale = visibleButton->getScale();
		auto pulse = CCRepeatForever::create(CCSequence::create(
			CCEaseSineInOut::create(CCScaleTo::create(1.6f, origScale * 1.06f)),
			CCEaseSineInOut::create(CCScaleTo::create(1.6f, origScale * 0.96f)),
			nullptr
		));
		visibleButton->runAction(pulse);
	}

	if (levelNameLabel) {
		auto wave = CCRepeatForever::create(CCSequence::create(
			CCEaseSineInOut::create(CCMoveBy::create(2.0f, ccp(0.f, 2.0f))),
			CCEaseSineInOut::create(CCMoveBy::create(2.0f, ccp(0.f, -2.0f))),
			nullptr
		));
		levelNameLabel->runAction(wave);
	}

	if (difficultyFaceNode) {
		auto bob = CCRepeatForever::create(CCSequence::create(
			CCEaseSineInOut::create(CCMoveBy::create(2.2f, ccp(0.f, 2.5f))),
			CCEaseSineInOut::create(CCMoveBy::create(2.2f, ccp(0.f, -2.5f))),
			nullptr
		));
		difficultyFaceNode->runAction(bob);
	}
}

void BetterPause::applyExitAnimations(std::function<void()> onComplete) {
	float duration = 0.18f;
	if (mainMenuButtons) {
		mainMenuButtons->runAction(CCEaseBackIn::create(CCScaleTo::create(duration, 0.0f)));
	}
	if (layerMenuScrollButtons) {
		layerMenuScrollButtons->runAction(CCEaseSineIn::create(CCMoveBy::create(duration, ccp(-45.f, 0.f))));
	}
	if (difficultyFaceNode) {
		difficultyFaceNode->runAction(CCEaseBackIn::create(CCScaleTo::create(duration, 0.0f)));
	}
	if (normalBarPercentage) {
		normalBarPercentage->runAction(CCEaseSineIn::create(CCMoveBy::create(duration, ccp(0.f, 25.f))));
	}
	if (practiceBarPercentage) {
		practiceBarPercentage->runAction(CCEaseSineIn::create(CCMoveBy::create(duration, ccp(0.f, 25.f))));
	}
	if (levelNameLabel) {
		levelNameLabel->runAction(CCEaseSineIn::create(CCMoveBy::create(duration, ccp(0.f, 20.f))));
	}
	if (achievementsPanel) {
		achievementsPanel->runAction(CCEaseSineIn::create(CCMoveBy::create(duration, ccp(60.f, 0.f))));
	}
	if (sliderPlusMusic) {
		sliderPlusMusic->runAction(CCEaseSineIn::create(CCMoveBy::create(duration, ccp(45.f, 0.f))));
	}
	if (sliderPlusSFX) {
		sliderPlusSFX->runAction(CCEaseSineIn::create(CCMoveBy::create(duration, ccp(45.f, 0.f))));
	}
}