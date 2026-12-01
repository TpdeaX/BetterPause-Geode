#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include "Hooks.h"
#include "SelectQuickSettings.h"

using namespace geode::prelude;

$on_mod(Loaded) {
	auto mod = Mod::get();
	log::info("[BetterPause] Loaded v{} | type-pause={} zoom={} anims={} musicTrack={} countdown={}",
		mod->getVersion().toVString(),
		mod->getSettingValue<int64_t>("type-pause"),
		mod->getSettingValue<bool>("enable-pause-zoom"),
		mod->getSettingValue<bool>("enable-pause-animations"),
		mod->getSettingValue<int64_t>("pause-music-track"),
		mod->getSettingValue<bool>("enable-unpause-countdown")
	);
	BetterPauseManager::sharedState()->loadState();
}

$execute {
	(void)ButtonSettingPressedEventV3(Mod::get(), "Quick-Settings-Select").listen([](std::string_view) {
		log::info("[BetterPause] Quick-Settings-Select button pressed from mod settings");
		if (auto popup = SelectQuickSettings::create(false)) {
			popup->show();
		} else {
			log::error("[BetterPause] SelectQuickSettings::create(false) returned nullptr!");
		}
	}).leak();
}

$on_mod(DataSaved) {
	BetterPauseManager::sharedState()->saveState();
}
