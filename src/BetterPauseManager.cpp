#include "BetterPauseManager.h"

void BetterPauseManager::loadState() {
	auto raw = Mod::get()->getSavedValue<std::string>("quick-Settings-Select-user");
	if (!raw.empty()) {
		auto vectorSaved = Utils::stringToVector<int>(raw);
		if (!vectorSaved.empty()) {
			BetterPauseManager::posQuickA.clear();
			for (int element : vectorSaved) {
				BetterPauseManager::posQuickA.push_back(element);
			}
		}
	}
	log::info("[BetterPause] loadState -> quick-Settings-Select-user='{}' (size={})", raw, BetterPauseManager::posQuickA.size());
}

void BetterPauseManager::saveState() {
	auto serialized = Utils::vectorToString(BetterPauseManager::posQuickA);
	Mod::get()->setSavedValue<std::string>("quick-Settings-Select-user", serialized);
	log::info("[BetterPause] saveState -> quick-Settings-Select-user='{}'", serialized);
}