#pragma once

#include <Geode/Geode.hpp>
#include <Geode/modify/GJGameLevel.hpp>

using namespace geode::prelude;

class $modify(GJGameLevel) {
	// copy layer names with level info
	void copyLevelInfo(GJGameLevel* oldLvl) {
		GJGameLevel::copyLevelInfo(oldLvl);
		auto newLvl = this;
		int newId = EditorIDs::getID(newLvl);
		int oldId = EditorIDs::getID(oldLvl);

		auto config = Mod::get()->getSavedValue<std::string>(std::to_string(oldId));
		if (!config.empty()) {
			Mod::get()->setSavedValue(std::to_string(newId), config);
		}
	}
};



