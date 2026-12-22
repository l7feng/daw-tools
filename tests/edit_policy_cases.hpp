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

    // T3-A2 · Shuffle（同轨 ripple）规划
    {
        const std::vector<edit_policy::ClipSpan> three={{0,48000,0},{48000,96000,1},{96000,144000,2}};
        auto front=edit_policy::planShuffleMove(three,2,0,false);check(front&&(*front)[0]==48000&&(*front)[1]==96000&&(*front)[2]==0,"Shuffle move clip to front");
        auto middle=edit_policy::planShuffleMove(three,2,48000,false);check(middle&&(*middle)[0]==0&&(*middle)[1]==96000&&(*middle)[2]==48000,"Shuffle move clip to middle");
        auto tail=edit_policy::planShuffleMove(three,0,200000,false);check(tail&&(*tail)[0]==96000&&(*tail)[1]==0&&(*tail)[2]==48000,"Shuffle move clip to tail");
        auto back=edit_policy::planShuffleMove(three,2,72001,false);check(back&&(*back)[0]==0&&(*back)[1]==48000&&(*back)[2]==96000,"Shuffle move clip back to tail slot");
        check(!edit_policy::planShuffleMove(three,2,0,true),"Shuffle locked must not plan moves");
        const std::vector<edit_policy::ClipSpan> shuffled={{96000,144000,0},{0,48000,1},{48000,96000,2}};
        auto unsorted=edit_policy::planShuffleMove(shuffled,0,0,false);check(unsorted&&(*unsorted)[0]==0&&(*unsorted)[1]==48000&&(*unsorted)[2]==96000,"Shuffle unsorted input");
        auto removeFirst=edit_policy::planShuffleRemove(three,0,false);check(removeFirst&&(*removeFirst)[1]==0&&(*removeFirst)[2]==48000,"Shuffle remove first");
        auto removeMiddle=edit_policy::planShuffleRemove(three,1,false);check(removeMiddle&&(*removeMiddle)[0]==0&&(*removeMiddle)[2]==48000,"Shuffle remove middle");
        auto removeLast=edit_policy::planShuffleRemove(three,2,false);check(removeLast&&(*removeLast)[0]==0&&(*removeLast)[1]==48000,"Shuffle remove last");
        check(!edit_policy::planShuffleRemove(three,1,true),"Shuffle locked must not plan removal");
    }

    // T3-A3 · Spot 起点解析
    check(edit_policy::parseSpotStart("0")==0&&edit_policy::parseSpotStart("96000")==96000&&edit_policy::parseSpotStart("9223372036854775807")==9223372036854775807LL,"parseSpotStart valid integers");
    check(!edit_policy::parseSpotStart("").has_value()&&!edit_policy::parseSpotStart(" ").has_value()&&!edit_policy::parseSpotStart(" 12").has_value()&&!edit_policy::parseSpotStart("12 ").has_value()&&!edit_policy::parseSpotStart("1 2").has_value(),"parseSpotStart must reject empty/whitespace");
    check(!edit_policy::parseSpotStart("-1").has_value()&&!edit_policy::parseSpotStart("+5").has_value()&&!edit_policy::parseSpotStart("1.5").has_value()&&!edit_policy::parseSpotStart("abc").has_value()&&!edit_policy::parseSpotStart("12a").has_value()&&!edit_policy::parseSpotStart("9223372036854775808").has_value(),"parseSpotStart must reject signs/decimals/letters/overflow");

    // T4 · Smart Tool 区域命中（box x=100..179, y=10..87, h=78 ⇒ 每段 26px，左右边 ≤8px）
    {
        using Z=edit_policy::ToolZone;
        check(edit_policy::zoneFor(100,10,80,78,120,10)==Z::Selector&&edit_policy::zoneFor(100,10,80,78,120,35)==Z::Selector,"zoneFor top third must be Selector");
        check(edit_policy::zoneFor(100,10,80,78,120,36)==Z::Grabber&&edit_policy::zoneFor(100,10,80,78,120,61)==Z::Grabber,"zoneFor middle third must be Grabber");
        check(edit_policy::zoneFor(100,10,80,78,120,62)==Z::Grabber&&edit_policy::zoneFor(100,10,80,78,120,87)==Z::Grabber,"zoneFor bottom third centre must be Grabber");
        check(edit_policy::zoneFor(100,10,80,78,100,62)==Z::TrimmerLeft&&edit_policy::zoneFor(100,10,80,78,108,87)==Z::TrimmerLeft,"zoneFor bottom-left ≤8px must be TrimmerLeft");
        check(edit_policy::zoneFor(100,10,80,78,179,62)==Z::TrimmerRight&&edit_policy::zoneFor(100,10,80,78,171,87)==Z::TrimmerRight,"zoneFor bottom-right ≤8px must be TrimmerRight");
        check(edit_policy::zoneFor(100,10,80,78,109,62)==Z::Grabber&&edit_policy::zoneFor(100,10,80,78,170,62)==Z::Grabber,"zoneFor bottom third outside edge must be Grabber");
        check(edit_policy::zoneFor(100,10,80,78,99,40)==Z::None&&edit_policy::zoneFor(100,10,80,78,180,40)==Z::None&&edit_policy::zoneFor(100,10,80,78,120,9)==Z::None&&edit_policy::zoneFor(100,10,80,78,120,88)==Z::None,"zoneFor outside box must be None");
        check(edit_policy::zoneTool(Z::Selector)==0&&edit_policy::zoneTool(Z::TrimmerLeft)==1&&edit_policy::zoneTool(Z::TrimmerRight)==1&&edit_policy::zoneTool(Z::Grabber)==2&&edit_policy::zoneTool(Z::None)==0,"zoneTool mapping");
    }

    // T5 · Tab/Shift+Tab 边界跳转（纯函数）
    {
        const std::vector<int64_t> bounds={0,48000,96000,144000};
        check(edit_policy::nextBoundary(bounds,0,1)==48000&&edit_policy::nextBoundary(bounds,48000,1)==96000&&edit_policy::nextBoundary(bounds,144000,1)==std::nullopt,"nextBoundary forward");
        check(edit_policy::nextBoundary(bounds,120000,1)==144000&&edit_policy::nextBoundary(bounds,48001,1)==96000,"nextBoundary between bounds");
        check(edit_policy::nextBoundary(bounds,144000,-1)==96000&&edit_policy::nextBoundary(bounds,96000,-1)==48000&&edit_policy::nextBoundary(bounds,0,-1)==std::nullopt,"nextBoundary backward");
        check(edit_policy::nextBoundary(bounds,120000,-1)==96000&&edit_policy::nextBoundary(bounds,1,-1)==0,"nextBoundary backward between bounds");
        check(!edit_policy::nextBoundary(bounds,48000,0).has_value(),"nextBoundary direction 0");
    }

    // T3-A2 · Shuffle 接入 Session：一次性落位 / 删除 ripple 都只占一步 undo
    {
        auto dir=original.root.getChildFile("edit-policy");require(dir.createDirectory().wasOk(),"edit-policy directory failed");Session s(dir);
        auto file=dir.getChildFile("ripple.wav");juce::AudioBuffer<float> tone(1,96000);for(int i=0;i<96000;++i)tone.setSample(0,i,0.25f*float(std::sin(i*0.05)));
        juce::WavAudioFormat wav;juce::AudioFormatWriter* raw=wav.createWriterFor(file.createOutputStream().release(),48000,1,24,{},0);require(raw!=nullptr,"ripple fixture writer failed");std::unique_ptr<juce::AudioFormatWriter> writer(raw);require(writer->writeFromAudioSampleBuffer(tone,0,96000),"ripple fixture write failed");writer.reset();
        s.addTrack();s.addTrack();s.importAudio(file,0,0);s.importAudio(file,0,96000);s.importAudio(file,0,192000);s.importAudio(file,1,0);
        auto ordered=[&](int trackIndex){std::vector<int64_t> v;for(auto* clip:te::getAudioTracks(*s.edit)[trackIndex]->getClips())v.push_back(Session::samples(clip->getPosition().getStart()));return v;};
        using V=std::vector<int64_t>;
        check(ordered(0)==V{0,96000,192000}&&ordered(1)==V{0},"Shuffle session fixture layout");
        auto clipsOf0=te::getAudioTracks(*s.edit)[0]->getClips();
        s.applyShuffle({{clipsOf0[2],0},{clipsOf0[0],96000},{clipsOf0[1],192000}});
        check(ordered(0)==V{96000,192000,0}&&ordered(1)==V{0},"applyShuffle did not reorder clips on its own track");
        s.undo();check(ordered(0)==V{0,96000,192000},"Shuffle move was not a single undo step");
        auto live=te::getAudioTracks(*s.edit)[0]->getClips();
        s.removeWithRipple(*live[1],{{live[2],96000}});
        check(s.clips().size()==3&&ordered(0)==V{0,96000}&&ordered(1)==V{0},"removeWithRipple did not close the gap");
        s.undo();check(s.clips().size()==4&&ordered(0)==V{0,96000,192000},"Shuffle remove was not a single undo step");
    }

    // T5 · Heal Separation（Ctrl+H）：校验 + 一步 undo + 渲染等价
    {
        using V=std::vector<int64_t>;
        auto dir=original.root.getChildFile("edit-policy-heal");require(dir.createDirectory().wasOk(),"heal directory failed");Session s(dir);
        auto file=dir.getChildFile("ramp.wav");juce::AudioBuffer<float> ramp(1,96000);for(int i=0;i<96000;++i)ramp.setSample(0,i,0.5f*float(i)/96000.0f-0.25f);
        juce::WavAudioFormat wav;juce::AudioFormatWriter* raw=wav.createWriterFor(file.createOutputStream().release(),48000,1,32,{},0);require(raw!=nullptr,"heal fixture writer failed");std::unique_ptr<juce::AudioFormatWriter> writer(raw);require(writer->writeFromAudioSampleBuffer(ramp,0,96000),"heal fixture write failed");writer.reset();
        s.addTrack();s.addTrack();s.importAudio(file,0,0);s.addTrack();
        auto* second=s.split(*s.clips()[0],48000);require(second!=nullptr&&s.clips().size()==2,"heal fixture split failed");
        check(s.clipBoundaries(0)==V{0,48000,96000}&&s.clipBoundaries(1)==V{0}&&s.clipBoundaries()==V{0,48000,96000}&&s.clipBoundaries(2)==V{0},"clipBoundaries per-track/all-track");
        auto startsOf=[&]{V v;for(auto* c:s.clips())v.push_back(Session::samples(c->getPosition().getStart()));return v;};
        check(startsOf()==V{0,48000},"heal fixture starts");
        // ① 非紧邻：移动右段后 heal 必须被拒
        s.move(*s.clips()[1],60000);bool rejected=false;try{s.heal(*s.clips()[1]);}catch(const std::exception&){rejected=true;}
        check(rejected&&s.clips().size()==2&&startsOf()==V{0,60000},"heal must reject non-adjacent clip");
        s.undo();check(startsOf()==V{0,48000},"undo after rejected move failed");
        // ② 同轨紧邻但源偏移不连续：裁前段右端并把后段挪到紧贴处 → 必须被拒
        s.trim(*s.clips()[0],0,24000);s.move(*s.clips()[1],24000);
        check(Session::samples(s.clips()[0]->getPosition().getEnd())==24000&&startsOf()==V{0,24000},"heal offset fixture wrong");
        rejected=false;try{s.heal(*s.clips()[1]);}catch(const std::exception&){rejected=true;}
        check(rejected&&s.clips().size()==2,"heal must reject discontinuous source offsets");
        s.undo();s.undo();check(s.clips().size()==2&&Session::samples(s.clips()[0]->getPosition().getEnd())==48000&&startsOf()==V{0,48000},"undo after offset fixture failed");
        // ③ 分两段渲染 vs 复原后单段渲染
        auto splitOut=dir.getChildFile("split.wav");s.render(splitOut,128,96000);auto splitAudio=readWave(splitOut,96000);
        auto* healed=s.heal(*s.clips()[1]);
        check(healed!=nullptr&&s.clips().size()==1,"heal did not merge clip pair");
        check(startsOf()==V{0}&&Session::samples(s.clips()[0]->getPosition().getEnd())==96000,"heal merged bounds wrong");
        check(std::llround(healed->getPosition().getOffset().inSeconds()*48000.0)==0,"heal must keep the preceding clip offset");
        auto healedOut=dir.getChildFile("healed.wav");s.render(healedOut,128,96000);auto healedAudio=readWave(healedOut,96000);
        float maxError=0;for(int c=0;c<splitAudio.getNumChannels();++c)for(int n=0;n<96000;++n)maxError=std::max(maxError,std::abs(splitAudio.getSample(c,n)-healedAudio.getSample(c,n)));
        check(splitAudio.getNumChannels()==healedAudio.getNumChannels()&&maxError<1e-6f,"healed render diverged from split render");
        // ④ 单步 undo 回到切分态
        s.undo();check(s.clips().size()==2&&startsOf()==V{0,48000}&&Session::samples(s.clips()[1]->getPosition().getEnd())==96000,"heal must undo in a single step");
    }

    auto* result=new juce::DynamicObject;result->setProperty("checks",checks);result->setProperty("scope","command registry and pure edit policy helpers");
    original.root.getChildFile("edit-policy-result.json").replaceWithText(juce::JSON::toString(juce::var(result)));
}