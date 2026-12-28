#include "Echo.hpp"
#include "EffectSchema.hpp"
#include <Geode/modify/PlayLayer.hpp>

#include <Geode/loader/SettingV3.hpp>
#include <array>
#include <Geode/modify/CCSpriteBatchNode.hpp>
#include <Geode/binding/Slider.hpp>
#include <Geode/binding/SliderThumb.hpp>
#ifdef _WIN32
#include <commdlg.h>
#else
#include <Geode/utils/async.hpp>
#endif
#include <Geode/utils/file.hpp>
#include <filesystem>
#include <fstream>
#include <Geode/loader/Dirs.hpp>
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/SimplePlayer.hpp>
#include <Geode/modify/CharacterColorPage.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include "SavedRamp.hpp"
#include "PhotoHeader.hpp"
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <Geode/binding/GJRobotSprite.hpp>
#include <Geode/binding/GJSpiderSprite.hpp>
#include <Geode/binding/CCPartAnimSprite.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <chrono>
#include <unordered_map>
#include "Pose.hpp"
#include <Geode/cocos/kazmath/include/kazmath/GL/matrix.h>
using namespace geode::prelude;
float advancePhase(int channel,int mode);

namespace {
constexpr int slotCount=6;
int activeSlot=0;
#include "EffectTabs.hpp"
#include "Presets.hpp"
#include "Metal.hpp"
#include "LayerPalette.hpp"
#include "GradientStrip.hpp"
#include "IconFilter.hpp"
#include "Config.hpp"
#include "PhotoStore.hpp"
#include "Settings.hpp"
#include "Imprint.hpp"
#include "Shaders.hpp"
#include "ShaderProgram.hpp"
#include "SpriteBindings.hpp"

}
#include "Migration.hpp"
$execute {
    auto m=Mod::get();
    importPreviousID(m);
    for(auto key:looks::keys)
        if(m->getSettingValue<std::string>(key)=="RGB Cycle")
            m->setSettingValue<std::string>(key,std::string("Rainbow"));
    reload();
    auto previous=m->getSavedValue<std::vector<int>>("echo-last-run");
    haveTrace=decodeTrace(previous,lastTrace);
    listenForAllSettingChanges([](auto,auto){reload();});
}
#include "PlayerHooks.hpp"
#include "Panel.hpp"
#include "PaletteBar.hpp"
#ifdef _WIN32
#include "QuickSwitch.hpp"
#endif
#include "GarageHooks.hpp"
#include "RenderPass.hpp"
#include "SpriteDraw.hpp"
#include "NativeTrails.hpp"
#include <Geode/modify/CCTextureAtlas.hpp>
#include "Batch.hpp"
