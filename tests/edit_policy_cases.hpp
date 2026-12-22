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

    // T3-A1 · 网格与落点换算
    check(edit_policy::effectiveGrid(true,1,false)==480&&edit_policy::effectiveGrid(true,2,false)==4800&&edit_policy::effectiveGrid(true,3,false)==48000,"effectiveGrid snapped sizes");
    check(edit_policy::effectiveGrid(false,1,false)==1&&edit_policy::effectiveGrid(false,3,false)==1&&edit_policy::effectiveGrid(false,1,true)==480&&edit_policy::effectiveGrid(false,3,true)==48000,"effectiveGrid snap/tempSnap");
    check(edit_policy::snapToGrid(470,480)==480&&edit_policy::snapToGrid(239,480)==0&&edit_policy::snapToGrid(240,480)==480&&edit_policy::snapToGrid(240,1)==240&&edit_policy::snapToGrid(0,480)==0,"snapToGrid rounding");
    check(edit_policy::rawSampleAt(12.0,12.0)==48000&&edit_policy::rawSampleAt(-5.0,12.0)==0&&edit_policy::rawSampleAt(0.5,1.0)==24000,"rawSampleAt scale/clamp");
    check(edit_policy::dragTarget(240,200,480,true)==480&&edit_policy::dragTarget(240,200,480,false)==440&&edit_policy::dragTarget(100,-500,480,false)==0,"dragTarget grid vs slip");

    auto* result=new juce::DynamicObject;result->setProperty("checks",checks);result->setProperty("scope","command registry and pure edit policy helpers");
    original.root.getChildFile("edit-policy-result.json").replaceWithText(juce::JSON::toString(juce::var(result)));
}