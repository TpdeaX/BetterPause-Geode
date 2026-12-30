#include "BetterPauseManager.h"

void BetterPauseManager::loadState() {
	auto saved = Mod::get()->getSavedValue<std::string>("quick-Settings-Select-user");
	if (!saved.empty()) {
		auto vectorSaved = Utils::stringToVector<int>(saved);
		if (!vectorSaved.empty()) {
			BetterPauseManager::posQuickA.clear();
			for (int element : vectorSaved) {
				BetterPauseManager::posQuickA.push_back(element);
			}
		}
	}
}

void BetterPauseManager::saveState() {
	Mod::get()->setSavedValue<std::string>("quick-Settings-Select-user", Utils::vectorToString(BetterPauseManager::posQuickA));
}
