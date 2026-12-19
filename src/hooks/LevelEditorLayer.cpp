#include "../LayerStorage.hpp"
#include <Geode/modify/LevelEditorLayer.hpp>

class $modify(LevelEditorLayer) {
	bool saveLevel() {
		if (m_editorUI) {
			LayerStorage::save(this);
		}
		return LevelEditorLayer::saveLevel();
	}
};
