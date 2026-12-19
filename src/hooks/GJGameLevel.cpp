#include "../LayerStorage.hpp"
#include <Geode/modify/GJGameLevel.hpp>

class $modify(GJGameLevel) {
	void copyLevelInfo(GJGameLevel* oldLvl) {
		GJGameLevel::copyLevelInfo(oldLvl);
		LayerStorage::copy(oldLvl, this);
	}
};
