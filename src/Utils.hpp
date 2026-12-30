#pragma once
#include <Geode/Geode.hpp>
#include <Geode/Bindings.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <time.h>
#include <string>

using namespace geode::prelude;

namespace Utils
{
	const char* getNameObj(cocos2d::CCNode* obj);
	bool returnZeroBool(int i);
	FMODAudioEngine* shareFMOD();
	GameManager* shareManager();

	PlayLayer* getplayLayerA();
	GLubyte convertOpacitySimplf(float opaTM);

	cocos2d::CCDirector* shareDirectorA();

	float getPercentagePerXpos();
	float getPercentageReversePerXpos();
	float getPercentageNow();
	float getPercentageReverseNow();
	float getPercentageNowFix();
	float getPercentageReverseNowFix();
	float getPercentagePerTime();

	void updatePercentageObjects();

	cocos2d::CCSize WinSize();

	template<typename T>
	std::string vectorToString(const std::vector<T>& vec) {
		std::ostringstream oss;
		for (size_t i = 0; i < vec.size(); ++i) {
			if (i != 0) {
				oss << " ";
			}
			oss << vec[i];
		}
		return oss.str();
	}

	template<typename T>
	std::vector<T> stringToVector(const std::string& str) {
		std::vector<T> vec;
		std::istringstream iss(str);
		T val;
		while (iss >> val) {
			vec.push_back(val);
		}
		return vec;
	}

	std::string decodeBase64Gzip(const std::string& input);
	bool isSpecificAspectRatio(float targetRatio);
	bool isRoundAspectRatio(float targetRatio);

	std::string getFormattedCreatorName(const std::string& creatorName, GJLevelType levelType);
	std::string buildStarRatingString(int rating, int requested, bool platformer);
	std::string getNameLevelType(GJLevelType type);
	double getTotalSecondsPlayLayer();
	int getTotalAttemptsPlayLayer();
	bool hasParentWithID(cocos2d::CCNode* node, const std::string& parentID);
	cocos2d::CCNode* getParentWithID(cocos2d::CCNode* node, const std::string& parentID);

}


//thx cvolton :3
namespace TimeUtils {
	std::string timeToString(time_t input);
	std::string isoTimeToString(const std::string& input);
	std::string workingTime(int value);
	std::string platformerTime(int value);
	std::string timestampToHumanReadable(time_t timestamp);
}