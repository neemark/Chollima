#pragma once


namespace {
void toggleChollima(){
    Mod::get()->setSettingValue<bool>("enabled",!cfg.on);
    reload();
}

}
$execute {
    listenForKeybindSettingPresses("toggle",[](Keybind const&,bool down,bool repeat,double){
        if(down && !repeat){
            toggleChollima();
            Notification::create(cfg.on?"Chollima ON":"Chollima OFF",NotificationIcon::None,.8f)->show();
        }
    });

}
