#pragma once
// 纯逻辑与命令注册表用例：不创建窗口、不打开音频设备。入口 --self-test（workbench.cpp）。
static void editPolicyTest(Session& original){
    int checks=0;
    auto check=[&](bool okay,const char* text){require(okay,text);++checks;};

    // T1 · 命令注册表是唯一真源
    const auto& specs=MainPanel::commandSpecs();
    check(int(specs.size())==int(MainPanel::prevBoundary)+1,"Command registry does not cover every command");
    for(int i=0;i<int(specs.size());++i){
        check(int(specs[i].cmd)==i,"Command registry order differs from enum value");
        check(specs[i].name!=nullptr&&juce::String::fromUTF8(specs[i].name).isNotEmpty(),"Command spec has empty name");
        check(specs[i].category!=nullptr&&juce::String::fromUTF8(specs[i].category).isNotEmpty(),"Command spec has empty category");
        check(MainPanel::findCommand(specs[i].cmd)==&specs[i],"findCommand did not round-trip");
        for(const auto* key:{&specs[i].key,specs[i].altKey?&*specs[i].altKey:nullptr}){
            if(key==nullptr||key->getKeyCode()<=0)continue;
            check(MainPanel::findCommandForKey(*key)==&specs[i],"findCommandForKey did not round-trip");
        }
    }
    check(MainPanel::commandSpecs().size()==MainPanel::commandSpecs().size(),"Command registry unstable");
    check(MainPanel::findCommandForKey(juce::KeyPress('S',juce::ModifierKeys::ctrlModifier,0))==MainPanel::findCommand(MainPanel::saveProject),"Ctrl+S lookup failed");
    check(MainPanel::findCommandForKey(juce::KeyPress('s',juce::ModifierKeys::ctrlModifier,0))==MainPanel::findCommand(MainPanel::saveProject),"Lower-case Ctrl+s lookup failed");
    check(MainPanel::findCommandForKey(juce::KeyPress('S',juce::ModifierKeys::shiftModifier,0))==nullptr,"Shift+S must not map to save");
    check(MainPanel::findCommandForKey(juce::KeyPress(juce::KeyPress::F1Key))==MainPanel::findCommand(MainPanel::modeShuffle),"F1 lookup failed");
    check(MainPanel::findCommandForKey(juce::KeyPress(juce::KeyPress::F4Key,juce::ModifierKeys::shiftModifier,0))==nullptr,"Shift+F4 must stay free for temporary snap");
    check(MainPanel::shortcutText(MainPanel::findCommand(MainPanel::saveProject)->key)=="Ctrl+S","Shortcut text for save");
    check(MainPanel::shortcutText(MainPanel::findCommand(MainPanel::removeClip)->key)=="Delete","Shortcut text for delete");
    check(MainPanel::shortcutText(MainPanel::findCommand(MainPanel::modeShuffle)->key)=="F1","Shortcut text for F1");
    check(MainPanel::shortcutText(MainPanel::findCommand(MainPanel::modeShuffle)->altKey.value())=="Alt+1","Shortcut text for Alt+1");
    check(MainPanel::shortcutText(MainPanel::findCommand(MainPanel::redoEdit)->key)=="Ctrl+Shift+Z","Shortcut text for redo");

    // T2 · TimeRange
    {TimeRange range;check(!range.valid(),"Empty TimeRange must be invalid");range.start=4800;range.end=4800;check(!range.valid(),"Zero-length TimeRange must be invalid");range.end=4801;check(range.valid(),"Non-empty TimeRange must be valid");}

    auto* result=new juce::DynamicObject;result->setProperty("checks",checks);result->setProperty("scope","command registry and pure edit policy helpers");
    original.root.getChildFile("edit-policy-result.json").replaceWithText(juce::JSON::toString(juce::var(result)));
}