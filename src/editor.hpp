#pragma once
#include <map>
#include <array>
#include <charconv>
#include <optional>
#include <vector>
#include "i18n.hpp"
#include "edit_policy.hpp"
#include "version.hpp"
// 界面文字统一入口：中文为源，英文按语言表查；调用处不再直接构造字符串。
inline juce::String zh(const char* text){return i18n::tr(text);}
#include "plugin_panel.hpp"
#include "BinaryData.h"
// Some Windows accessibility/remote input delivers C0 editing characters without scan codes.
// Keep Tab, Backspace, Return and Escape unchanged; normal physical shortcuts already pass through.
inline juce::KeyPress editInputKey(const juce::KeyPress& key){
#if JUCE_WINDOWS
 const int code=key.getKeyCode();if(code==1||code==3||code==15||code==19||code==22||code==24||code==25||code==26)return juce::KeyPress('A'+code-1,key.getModifiers().withFlags(juce::ModifierKeys::ctrlModifier),0);
#endif
 return key;
}
inline int64_t editSampleValue(const juce::TextEditor& field){auto text=field.getText().trim();auto utf=text.toStdString();int64_t value=0;auto result=std::from_chars(utf.data(),utf.data()+utf.size(),value);require(!utf.empty()&&result.ec==std::errc{}&&result.ptr==utf.data()+utf.size()&&value>=0,"Sample position must be a non-negative integer");return value;}
inline double editNumberValue(const juce::TextEditor& field){auto utf=field.getText().trim().toStdString();double value=0;auto result=std::from_chars(utf.data(),utf.data()+utf.size(),value);require(!utf.empty()&&result.ec==std::errc{}&&result.ptr==utf.data()+utf.size()&&std::isfinite(value),"Enter a valid finite number");return value;}
class EditTextEditor final:public juce::TextEditor {public:bool keyPressed(const juce::KeyPress& key)override{return juce::TextEditor::keyPressed(editInputKey(key));}};
namespace EditStyle {
// 美术基线：Pro Tools 编辑窗口实测色板。中性灰阶 + 近黑 LCD + 亮绿读数 + 蓝色激活态，不引入额外色相。
static juce::Colour bg{0xff1a1a1a},panel{0xff262626},panelHi{0xff323232},edge{0xff0a0a0a},text{0xffd1d1d1},muted{0xff8a8a8a},accent{0xff2a7fb0},accentHi{0xff3b93c6},green{0xff28e17b};
static juce::Colour button{0xff454545},buttonHi{0xff525252},buttonDown{0xff383838},lcd{0xff030300},header{0xff2c2c2c},plate{0xff3a3a3a},plateSel{0xffadadad},slot{0xff1e1e1e};
static juce::Colour insertion{0xff1f6f8b},rowOdd{0xff2b2b2b},rowEven{0xff2e2e2e},rowSelected{0xff343c44},ruler{0xff252525},grid{0xff3a3a3a},cursor{0xff7fc4f0};
static juce::Colour solo{0xffe3c955},record{0xffd0342c},master{0xffba7694};
// 布局尺寸：单一来源，改一处即全局生效。行高可运行时调整（见 MainPanel::setRowHeight）。
static int topHeight=106,rulerHeight=34,rowHeight=84,controlWidth=380,statusHeight=36;
static constexpr int rowHeightMin=84,rowHeightMax=140,rowHeightStep=8;
static constexpr int row1Y=50,row1H=26,row2Y=84,row2H=20;
static juce::Colour trackColour(int index){const juce::uint32 colours[]={0xff3b82c4,0xff2aa198,0xff8e5bb5,0xffc9a227,0xff3fa35f,0xffc8643c};return juce::Colour(colours[unsigned(index)%6]);}
static juce::String clock(int64_t n){auto ms=std::max<int64_t>(0,n)*1000/48000;return juce::String(ms/60000)+":"+juce::String((ms/1000)%60).paddedLeft('0',2)+"."+juce::String(ms%1000).paddedLeft('0',3);}
static juce::String timecode(int64_t n){auto f=std::max<int64_t>(0,n)*30/48000;return juce::String(f/108000).paddedLeft('0',2)+":"+juce::String((f/1800)%60).paddedLeft('0',2)+":"+juce::String((f/30)%60).paddedLeft('0',2)+":"+juce::String(f%30).paddedLeft('0',2);}
class Look final:public juce::LookAndFeel_V4 {
public:
 Look(){setColour(juce::PopupMenu::backgroundColourId,panel);setColour(juce::PopupMenu::textColourId,text);setColour(juce::PopupMenu::highlightedBackgroundColourId,accent);setColour(juce::PopupMenu::highlightedTextColourId,juce::Colours::white);setColour(juce::ComboBox::backgroundColourId,button);setColour(juce::ComboBox::textColourId,text);setColour(juce::ComboBox::outlineColourId,edge);setColour(juce::ComboBox::arrowColourId,muted);setColour(juce::TextButton::textColourOffId,text);setColour(juce::TextButton::textColourOnId,juce::Colours::white);setColour(juce::Label::textColourId,text);setColour(juce::Slider::thumbColourId,text);setColour(juce::Slider::trackColourId,button);setColour(juce::Slider::textBoxTextColourId,green);setColour(juce::Slider::textBoxBackgroundColourId,lcd);setColour(juce::Slider::textBoxOutlineColourId,edge);setColour(juce::Slider::textBoxHighlightColourId,accent);setColour(juce::Slider::rotarySliderFillColourId,accent);setColour(juce::Slider::rotarySliderOutlineColourId,edge);setColour(juce::ScrollBar::thumbColourId,juce::Colour(0xff4a4a4a));setColour(juce::TextEditor::backgroundColourId,lcd);setColour(juce::TextEditor::textColourId,green);setColour(juce::TextEditor::outlineColourId,edge);setColour(juce::TextEditor::focusedOutlineColourId,accent);setColour(juce::ToggleButton::textColourId,text);setColour(juce::ToggleButton::tickColourId,accent);setColour(juce::ToggleButton::tickDisabledColourId,muted);setColour(juce::TooltipWindow::backgroundColourId,panel);setColour(juce::TooltipWindow::textColourId,text);setColour(juce::TooltipWindow::outlineColourId,edge);}
 // Pro Tools 按钮：2.5px 圆角、上下微弱渐变、1px 近黑描边、顶部一线高光；激活态按语义取色（静音蓝 / 独奏黄 / 录音红）。
 void drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool over,bool down)override{
  auto box=b.getLocalBounds().toFloat().reduced(0.5f);const auto id=b.getComponentID();const bool on=b.getToggleState();
  auto base=on?accent:(down?buttonDown:(over?buttonHi:button));
  if(on&&id.startsWith("solo"))base=solo;
  if(on&&id.startsWith("record"))base=record;
  if(!on&&!down&&id.startsWith("ins-slot"))base=over?juce::Colour(0xff2c2c2c):juce::Colour(0xff242424);
  if(!b.isEnabled())base=juce::Colour(0xff333333);
  juce::ColourGradient grad(base.brighter(0.10f),box.getX(),box.getY(),base.darker(0.12f),box.getX(),box.getBottom(),false);
  g.setGradientFill(grad);g.fillRoundedRectangle(box,2.5f);
  g.setColour(edge);g.drawRoundedRectangle(box,2.5f,1.0f);
  g.setColour(juce::Colours::white.withAlpha(b.isEnabled()?0.07f:0.03f));g.drawHorizontalLine(int(box.getY())+1,float(box.getX()+2),float(box.getRight()-2));
 }
 void drawButtonText(juce::Graphics& g,juce::TextButton& b,bool,bool)override{
  const auto id=b.getComponentID();const bool on=b.getToggleState();
  auto colour=on?juce::Colours::white:text;if(on&&id.startsWith("solo"))colour=juce::Colour(0xff1a1a1a);
  if(!on&&id.startsWith("ins-slot"))colour=juce::Colour(0xffb4b4b4);
  if(!b.isEnabled())colour=muted.withAlpha(0.55f);
  g.setColour(colour);g.setFont(getTextButtonFont(b,b.getHeight()));
  g.drawText(b.getButtonText(),b.getLocalBounds().reduced(2,0),juce::Justification::centred,true);
 }
 juce::Font getTextButtonFont(juce::TextButton& b,int h)override{const auto id=b.getComponentID();if(id.startsWith("ins-slot"))return juce::Font(juce::FontOptions(9.0f));if(id.startsWith("transport"))return juce::Font(juce::FontOptions(11.0f));
if(id.startsWith("cmd"))return juce::Font(juce::FontOptions(b.getWidth()<70?9.5f:(b.getWidth()<80?11.0f:12.0f)));return juce::Font(juce::FontOptions(float(std::min(13,h-5))));}
 // 小尺寸旋钮：默认 V4 只画细弧，缩到 24px 后几乎不可见，这里改为深色实心盘 + 浅色指针。
 void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&)override{
  auto area=juce::Rectangle<int>(x,y,w,h).toFloat().reduced(1.0f);
  const float radius=juce::jmin(area.getWidth(),area.getHeight())*0.5f-0.5f;
  const auto centre=area.getCentre();
  g.setColour(juce::Colour(0xff2a2a2a));g.fillEllipse(centre.x-radius,centre.y-radius,radius*2.0f,radius*2.0f);
  g.setColour(edge);g.drawEllipse(centre.x-radius,centre.y-radius,radius*2.0f,radius*2.0f,1.0f);
  g.setColour(juce::Colours::white.withAlpha(0.10f));g.drawEllipse(centre.x-radius+1.0f,centre.y-radius+1.0f,radius*2.0f-2.0f,radius*2.0f-2.0f,1.0f);
  const float angle=start+pos*(end-start);
  g.setColour(text);g.drawLine(centre.x,centre.y,centre.x+std::sin(angle)*radius*0.80f,centre.y-std::cos(angle)*radius*0.80f,1.6f);
 }
 // 水平推子：深色细槽 + 蓝色已行程 + 浅色方头，贴近 Pro Tools 推子观感。
 void drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float min,float max,const juce::Slider::SliderStyle style,juce::Slider& s)override{
  if(style!=juce::Slider::LinearHorizontal){juce::LookAndFeel_V4::drawLinearSlider(g,x,y,w,h,pos,min,max,style,s);return;}
  auto area=juce::Rectangle<int>(x,y,w,h).toFloat();if(area.getWidth()<4.0f)return;
  auto track=area.withSizeKeepingCentre(area.getWidth(),4.0f);
  g.setColour(juce::Colour(0xff141414));g.fillRoundedRectangle(track,2.0f);
  g.setColour(edge);g.drawRoundedRectangle(track,2.0f,1.0f);
  g.setColour(accent);g.fillRoundedRectangle(track.withWidth(std::max(2.0f,track.getWidth()*pos)),2.0f);
  const float tw=7.0f,th=std::max(6.0f,area.getHeight()-4.0f);
  auto thumb=juce::Rectangle<float>(area.getX()+pos*(area.getWidth()-tw),area.getCentreY()-th*0.5f,tw,th);
  g.setColour(text);g.fillRoundedRectangle(thumb,1.5f);g.setColour(edge);g.drawRoundedRectangle(thumb,1.5f,1.0f);
 }
};
}
class SyncViewport final:public juce::Viewport {public:std::function<void(juce::Rectangle<int>)> moved;void visibleAreaChanged(const juce::Rectangle<int>& a)override{if(moved)moved(a);}};
// 时间范围（采样）：编辑选区与播放/循环范围分开存放，后续自动化/导出区间各自取用。
struct TimeRange{int64_t start=0,end=0;bool valid()const{return end>start;}};
class Timeline final:public juce::Component,private juce::ChangeListener {
public:
  Session& session;int selected=-1,selectedTrack=0;int64_t cursor=0,grid=480;TimeRange editSelection,playRange;double scale=12;int tool=0;bool dragging=false;EditMode mode=EditMode::Grid;bool shuffleLocked=false,tempSnap=false;edit_policy::ToolZone zone=edit_policy::ToolZone::None,hoverZone=edit_policy::ToolZone::None;
 std::function<void()> changed;std::function<void(std::function<void()>)> execute;
 juce::AudioFormatManager formats;juce::AudioThumbnailCache cache{24};std::map<juce::String,std::unique_ptr<juce::AudioThumbnail>> thumbnails;
 explicit Timeline(Session& s):session(s){formats.registerBasicFormats();}
 ~Timeline()override{for(auto& item:thumbnails)item.second->removeChangeListener(this);}
 int x(int64_t n)const{return int(std::llround(double(n)*scale/48000.0));}
 int64_t atRaw(float px)const{return edit_policy::rawSampleAt(px,scale);}
 int64_t at(float px)const{auto n=atRaw(px);return grid>1?edit_policy::snapToGrid(n,grid):n;}
 te::Clip* selection()const{auto clips=session.clips();return selected>=0&&selected<clips.size()?clips[selected]:nullptr;}
 struct TrackLayout{std::vector<te::Clip*> clips;std::vector<edit_policy::ClipSpan> spans;};
 TrackLayout layoutOf(te::Clip& target)const{TrackLayout out;auto* track=target.getClipTrack();if(track==nullptr)return out;for(auto* clip:track->getClips()){out.spans.push_back({Session::samples(clip->getPosition().getStart()),Session::samples(clip->getPosition().getEnd()),int(out.clips.size())});out.clips.push_back(clip);}return out;}
 std::vector<std::pair<te::Clip*,int64_t>> shuffleRemovePlan(te::Clip& target)const{auto layout=layoutOf(target);int removeIndex=-1;for(size_t i=0;i<layout.clips.size();++i)if(layout.clips[i]==&target)removeIndex=int(i);auto plan=edit_policy::planShuffleRemove(layout.spans,removeIndex,shuffleLocked);std::vector<std::pair<te::Clip*,int64_t>> moves;if(!plan)return moves;for(size_t i=0;i<layout.clips.size();++i)if(int(i)!=removeIndex&&(*plan)[i]!=layout.spans[i].start)moves.push_back({layout.clips[i],(*plan)[i]});return moves;}
 std::vector<std::pair<te::Clip*,int64_t>> shuffleMovePlan(te::Clip& target,int64_t dropSample)const{auto layout=layoutOf(target);int moving=-1;for(size_t i=0;i<layout.clips.size();++i)if(layout.clips[i]==&target)moving=int(i);auto plan=edit_policy::planShuffleMove(layout.spans,moving,dropSample,shuffleLocked);std::vector<std::pair<te::Clip*,int64_t>> moves;if(!plan)return moves;for(size_t i=0;i<layout.clips.size();++i)if((*plan)[i]!=layout.spans[i].start)moves.push_back({layout.clips[i],(*plan)[i]});return moves;}
 // 定点模式：解析并提交落点。输入非法/片段失效时拒绝（不进入事务，状态栏由 onSpotRejected 提示）。
 std::function<void()> onSpotRejected;
 bool commitSpot(te::Clip* clip,const juce::String& text){
  if(clip==nullptr||!session.contains(*clip)){if(onSpotRejected)onSpotRejected();return false;}
  auto value=edit_policy::parseSpotStart(text);
  if(!value){if(onSpotRejected)onSpotRejected();return false;}
  auto task=[this,clip,target=*value]{session.move(*clip,target);};
  if(execute)execute(task);else task();
  return true;
 }
 void promptSpotStart(te::Clip* clip,int64_t proposed){
  auto* window=new juce::AlertWindow(zh("定点模式 · 起点"),zh("输入起点采样（非负整数）"),juce::MessageBoxIconType::NoIcon);
  window->addTextEditor("start",juce::String(proposed),zh("起点 · 采样"));
  window->addButton(zh("确定"),1,juce::KeyPress(juce::KeyPress::returnKey));
  window->addButton(zh("取消"),0,juce::KeyPress(juce::KeyPress::escapeKey));
  juce::Component::SafePointer<Timeline> safe(this);
  window->enterModalState(true,juce::ModalCallbackFunction::create([safe,window,clip](int result){
   if(safe&&result==1&&clip!=nullptr)safe->commitSpot(clip,window->getTextEditorContents("start"));
  }),true);
 }
 int minHeight=500;
 void setMinHeight(int h){h=std::max(240,h);if(h==minHeight)return;minHeight=h;refresh();}
 void refresh(){setSize(std::max(1200,x(std::max<int64_t>(2880000,Session::samples(tracktion::TimePosition::fromSeconds(session.edit->getLength().inSeconds()))+480000))),std::max(minHeight,(te::getAudioTracks(*session.edit).size()+1)*EditStyle::rowHeight));repaint();}
 juce::Rectangle<int> bounds(te::Clip& c,int row)const{auto p=c.getPosition();return {x(Session::samples(p.getStart())),row*EditStyle::rowHeight+3,std::max(3,x(Session::samples(p.getEnd()))-x(Session::samples(p.getStart()))),EditStyle::rowHeight-6};}
 void paint(juce::Graphics& g)override{
  g.fillAll(EditStyle::bg);auto area=g.getClipBounds();auto tracks=te::getAudioTracks(*session.edit);
  // 轨道行：深灰行 + 1px 近黑分隔，选中行略带蓝灰。
  for(int row=0;row<=tracks.size();++row){g.setColour(row==selectedTrack?EditStyle::rowSelected:(row%2?EditStyle::rowOdd:EditStyle::rowEven));g.fillRect(0,row*EditStyle::rowHeight,getWidth(),EditStyle::rowHeight);g.setColour(EditStyle::edge);g.drawHorizontalLine((row+1)*EditStyle::rowHeight-1,0,float(getWidth()));}
  // 网格：整秒加亮，其余细线。
  double step=scale<20?10:scale<60?5:scale<180?1:0.25;for(double t=std::max(0.0,std::floor(area.getX()/scale/step)*step);t*scale<area.getRight();t+=step){const bool major=std::floor(t)==t;g.setColour(major?EditStyle::grid.brighter(0.18f):EditStyle::grid);g.drawVerticalLine(int(t*scale),float(area.getY()),float(area.getBottom()));}
  if(editSelection.valid()){auto sel=juce::Rectangle<int>(x(editSelection.start),0,std::max(1,x(editSelection.end)-x(editSelection.start)),getHeight());g.setColour(EditStyle::accent.withAlpha(0.16f));g.fillRect(sel);g.setColour(EditStyle::accent.withAlpha(0.55f));g.drawVerticalLine(sel.getX(),0,float(getHeight()));g.drawVerticalLine(sel.getRight()-1,0,float(getHeight()));}
  int index=0;for(int row=0;row<tracks.size();++row)for(auto* clip:tracks[row]->getClips()){
   const auto frame=bounds(*clip,row).toFloat();auto box=frame;auto colour=EditStyle::trackColour(row);const bool on=index==selected;
   g.setColour(colour.darker(0.62f));g.fillRoundedRectangle(box,2.0f);
   if(auto* audio=dynamic_cast<te::WaveAudioClip*>(clip)){
    auto file=audio->getAudioFile().getFile();auto key=file.getFullPathName();
    if(!thumbnails.contains(key)&&file.existsAsFile()){auto thumb=std::make_unique<juce::AudioThumbnail>(128,formats,cache);thumb->addChangeListener(this);thumb->setSource(new juce::FileInputSource(file));thumbnails[key]=std::move(thumb);}
    if(auto it=thumbnails.find(key);it!=thumbnails.end()){g.setColour(colour.brighter(0.38f));auto wave=box.reduced(3.0f,3.0f);wave.removeFromTop(18.0f);auto p=clip->getPosition();it->second->drawChannels(g,wave.toNearestInt(),p.getOffset().inSeconds(),p.getOffset().inSeconds()+p.getLength().inSeconds(),0.88f);}
    // 淡化：角部三角压暗 + 斜线，对应 Pro Tools 的淡入淡出画法。
    const float fi=float(audio->getFadeIn().inSeconds())*float(scale),fo=float(audio->getFadeOut().inSeconds())*float(scale);
    if(fi>1.5f){juce::Path p;p.addTriangle(box.getX(),box.getY(),box.getX()+fi,box.getY(),box.getX(),box.getBottom());g.setColour(juce::Colours::black.withAlpha(0.35f));g.fillPath(p);g.setColour(EditStyle::text.withAlpha(0.55f));g.drawLine(box.getX(),box.getBottom(),box.getX()+fi,box.getY(),1.0f);}
    if(fo>1.5f){juce::Path p;p.addTriangle(box.getRight(),box.getY(),box.getRight()-fo,box.getY(),box.getRight(),box.getBottom());g.setColour(juce::Colours::black.withAlpha(0.35f));g.fillPath(p);g.setColour(EditStyle::text.withAlpha(0.55f));g.drawLine(box.getRight(),box.getBottom(),box.getRight()-fo,box.getY(),1.0f);}
   }
   auto bar=box.removeFromTop(18.0f);
   g.setColour(on?colour.brighter(0.18f):colour);g.fillRoundedRectangle(bar,2.0f);
   g.setColour(colour.getPerceivedBrightness()>0.6f?juce::Colour(0xff141414):juce::Colours::white);g.setFont(11);g.drawText(clip->getName(),bar.reduced(5.0f,0.0f),juce::Justification::centredLeft,true);
   g.setColour(on?juce::Colours::white:EditStyle::edge);g.drawRoundedRectangle(frame,2.0f,on?2.0f:1.0f);
   ++index;
  }
  if(tracks.isEmpty()){g.setColour(EditStyle::muted);g.setFont(13);g.drawText(zh("空白工程 · 双击空白区域新建轨道，或拖入音频"),28,135,700,30,juce::Justification::left);}
  g.setColour(EditStyle::cursor);g.drawVerticalLine(x(cursor),0,float(getHeight()));
 }
 void cancelDrag(){dragging=false;}
 void setTimeSelection(int64_t a,int64_t b){editSelection.start=std::max<int64_t>(0,std::min(a,b));editSelection.end=std::max<int64_t>(0,std::max(a,b));}
 void clearTimeSelection(){editSelection={cursor,cursor};}
 void setPlayRange(int64_t a,int64_t b){playRange.start=std::max<int64_t>(0,std::min(a,b));playRange.end=std::max<int64_t>(0,std::max(a,b));}
 void clearPlayRange(){playRange={};}
 void resetView(){cancelDrag();selected=-1;selectedTrack=te::getAudioTracks(*session.edit).isEmpty()?-1:0;cursor=0;editSelection={};playRange={};for(auto& entry:thumbnails)entry.second->removeChangeListener(this);thumbnails.clear();}
 void mouseDown(const juce::MouseEvent& e)override{
  dragging=true;zone=edit_policy::ToolZone::None;auto tracks=te::getAudioTracks(*session.edit);int row=e.y/EditStyle::rowHeight;selectedTrack=row<tracks.size()?row:-1;cursor=at(e.position.x);editSelection={cursor,cursor};selected=-1;auto clips=session.clips();if(selectedTrack>=0)for(int i=clips.size();--i>=0;)if(clips[i]->getTrack()==tracks[selectedTrack]&&bounds(*clips[i],selectedTrack).contains(e.getPosition())){selected=i;break;}
  dragX=e.x;if(auto* c=selection()){const auto box=bounds(*c,selectedTrack);dragStart=Session::samples(c->getPosition().getStart());dragEnd=Session::samples(c->getPosition().getEnd());trimLeft=e.x<box.getCentreX();if(tool==3){zone=edit_policy::zoneFor(box.getX(),box.getY(),box.getWidth(),box.getHeight(),e.x,e.y);trimLeft=zone==edit_policy::ToolZone::TrimmerLeft;}}
  repaint();if(changed)changed();
 }
 void mouseDoubleClick(const juce::MouseEvent& e)override{dragging=false;const int row=e.y/EditStyle::rowHeight;if(row<int(te::getAudioTracks(*session.edit).size()))return;if(execute)execute([this]{session.begin("Add track");session.addTrack();});}
 void mouseDrag(const juce::MouseEvent& e)override{
  const bool selecting=tool==0||(tool==3&&(zone==edit_policy::ToolZone::None||zone==edit_policy::ToolZone::Selector));
  if(dragging&&selecting){setTimeSelection(at(float(dragX)),at(e.position.x));repaint();if(changed)changed();}
 }
 edit_policy::ToolZone zoneAt(int px,int py)const{
  auto tracks=te::getAudioTracks(*session.edit);const int row=py/EditStyle::rowHeight;if(row<0||row>=tracks.size())return edit_policy::ToolZone::None;
  auto clips=session.clips();for(int i=clips.size();--i>=0;)if(clips[i]->getTrack()==tracks[row]){const auto box=bounds(*clips[i],row);if(box.contains(px,py))return edit_policy::zoneFor(box.getX(),box.getY(),box.getWidth(),box.getHeight(),px,py);}
  return edit_policy::ToolZone::None;
 }
 void mouseMove(const juce::MouseEvent& e)override{
  if(tool!=3)return;hoverZone=zoneAt(e.x,e.y);
  setMouseCursor(hoverZone==edit_policy::ToolZone::Grabber?juce::MouseCursor::DraggingHandCursor:(hoverZone==edit_policy::ToolZone::TrimmerLeft||hoverZone==edit_policy::ToolZone::TrimmerRight)?juce::MouseCursor::LeftRightResizeCursor:juce::MouseCursor::IBeamCursor);
 }
 void mouseUp(const juce::MouseEvent& e)override{
  if(!dragging)return;dragging=false;
  auto* c=selection();if(!c||std::abs(e.x-dragX)<=3)return;
  const int active=tool==3?edit_policy::zoneTool(zone):tool;
  if(active==0)return;
  const int64_t delta=std::llround((e.x-dragX)*48000.0/scale);
  if(active==2){
   if(mode==EditMode::Shuffle&&!shuffleLocked){
    auto moves=shuffleMovePlan(*c,atRaw(e.position.x));
    if(!moves.empty())execute([this,moves]{session.applyShuffle(moves);});
    return;
   }
   if(mode==EditMode::Spot){promptSpotStart(c,std::max<int64_t>(0,dragStart+delta));return;}
   const int64_t target=edit_policy::dragTarget(dragStart,delta,grid,mode==EditMode::Grid);
   execute([this,c,target]{session.move(*c,target);});
   return;
  }
  const int64_t edge=at(e.position.x);
  execute([this,c,edge]{session.trim(*c,trimLeft?edge:dragStart,trimLeft?dragEnd:edge);});
 }
private:int dragX=0;int64_t dragStart=0,dragEnd=0;bool trimLeft=false;void changeListenerCallback(juce::ChangeBroadcaster*)override{repaint();}
};
class TimeRuler final:public juce::Component {
public:Timeline& timeline;int scrollX=0;explicit TimeRuler(Timeline& t):timeline(t){}
 void paint(juce::Graphics& g)override{
  g.fillAll(EditStyle::ruler);const int rowH=EditStyle::rulerHeight/2;
  g.setColour(EditStyle::edge);g.drawHorizontalLine(rowH-1,0,float(getWidth()));g.drawHorizontalLine(EditStyle::rulerHeight-1,0,float(getWidth()));
  double step=timeline.scale<20?10:timeline.scale<60?5:timeline.scale<180?1:0.25;g.setFont(10);
  for(double t=std::max(0.0,std::floor(scrollX/timeline.scale/step)*step);t*timeline.scale-scrollX<getWidth();t+=step){
   const int px=int(t*timeline.scale)-scrollX;const bool major=std::floor(t)==t;auto samples=int64_t(t*48000);
   g.setColour(major?EditStyle::text.withAlpha(0.60f):EditStyle::grid.brighter(0.25f));
   g.drawVerticalLine(px,float(rowH-7),float(rowH-1));g.drawVerticalLine(px,float(2*rowH-7),float(2*rowH-1));
   g.setColour(EditStyle::text);g.drawText(EditStyle::timecode(samples),px+4,0,90,rowH-2,juce::Justification::centredLeft);
   g.setColour(EditStyle::muted);g.drawText(EditStyle::clock(samples),px+4,rowH,90,rowH-2,juce::Justification::centredLeft);
  }
  // 光标：贯穿标尺的细线 + 顶部三角游标，Pro Tools 的播放头画法。
  const int cx=timeline.x(timeline.cursor)-scrollX;g.setColour(EditStyle::cursor);g.drawVerticalLine(cx,0,float(getHeight()));
  juce::Path mark;mark.addTriangle(float(cx-5),0.0f,float(cx+5),0.0f,float(cx),7.0f);g.fillPath(mark);
 }
 void mouseDown(const juce::MouseEvent& e)override{timeline.cursor=timeline.at(float(e.x+scrollX));timeline.repaint();if(timeline.changed)timeline.changed();}
};
class TrackStrip final:public juce::Component {
public:
 Session& s;int index;std::function<void(const juce::String&)> trace;std::function<void(std::function<void()>)> act;std::function<void(int)> select;std::function<void(int,int)> insert;
 EditTextEditor name;juce::Label mode;juce::TextButton mute{"M"},solo{"S"},output,send{"+"};juce::Slider volume,pan;std::array<juce::TextButton,5> slots;bool syncing=false,selected=false;
 TrackStrip(Session& session,int i):s(session),index(i){setComponentID("track-strip-"+juce::String(i));name.setComponentID("track-name-"+juce::String(i));name.setTitle(i<0?zh("主输出名称"):zh("轨道名称 ")+juce::String(i+1));
  for(auto* c:std::initializer_list<juce::Component*>{&name,&mode,&mute,&solo,&output,&send,&volume,&pan})addAndMakeVisible(*c);
  name.setFont(juce::FontOptions(12).withStyle("Bold"));name.setReadOnly(index<0);name.setMultiLine(false);name.setColour(juce::TextEditor::backgroundColourId,EditStyle::plate);name.setColour(juce::TextEditor::outlineColourId,juce::Colours::transparentBlack);name.setColour(juce::TextEditor::focusedOutlineColourId,EditStyle::accent);name.setColour(juce::TextEditor::textColourId,EditStyle::text);name.setTooltip(zh("轨道名称 · Enter确认"));name.onTextChange=[this]{if(trace)trace("track-name-edit-"+juce::String(index));};name.onReturnKey=[this]{if(trace)trace("track-name-return-"+juce::String(index));if(syncing||index<0)return;auto value=name.getText().trim();act([this,value]{require(value.isNotEmpty(),"Track name cannot be empty");s.begin("Rename track");s.trackAt(index).setName(value);});};name.onEscapeKey=[this]{if(index>=0)name.setText(s.trackAt(index).getName(),false);};
  mode.setText(index<0?zh("主输出"):zh("波形"),juce::dontSendNotification);mode.setFont(juce::FontOptions(11));
  for(auto* b:{&mute,&solo}){b->setClickingTogglesState(true);b->setWantsKeyboardFocus(false);}mute.setComponentID("mute-"+juce::String(i));solo.setComponentID("solo-"+juce::String(i));mute.onClick=[this]{applyMix();};solo.onClick=[this]{applyMix();};mute.setEnabled(index>=0);solo.setEnabled(index>=0);
  volume.setRange(-120,24,0.1);volume.setSliderStyle(juce::Slider::LinearHorizontal);volume.setTextBoxStyle(juce::Slider::TextBoxRight,false,30,16);volume.setTooltip(zh("音量 · dB；双击归零"));volume.setDoubleClickReturnValue(true,0);volume.onDragEnd=[this]{applyMix();};volume.onValueChange=[this]{if(!syncing&&!volume.isMouseButtonDown())applyMix();};pan.setRange(-1,1,0.01);pan.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);pan.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);pan.setDoubleClickReturnValue(true,0);pan.setTooltip(zh("声像；双击居中"));pan.onDragEnd=[this]{applyMix();};pan.onValueChange=[this]{if(!syncing&&!pan.isMouseButtonDown())applyMix();};pan.setEnabled(index>=0);
  for(int j=0;j<5;++j){auto& b=slots[size_t(j)];b.setComponentID("ins-slot-"+juce::String(j));addAndMakeVisible(b);b.setWantsKeyboardFocus(false);b.onClick=[this,j]{if(select)select(index);if(insert)insert(index,j);};}output.setWantsKeyboardFocus(false);send.setWantsKeyboardFocus(false);output.onClick=[this]{routeMenu(false);};send.onClick=[this]{routeMenu(true);};output.setEnabled(index>=0);send.setEnabled(index>=0);sync();
 }
 void applyMix(){if(syncing)return;act([this]{if(index<0)s.setMaster(float(volume.getValue()));else s.setMix(index,float(volume.getValue()),float(pan.getValue()),mute.getToggleState(),solo.getToggleState());});}
 void sync(){syncing=true;name.setColour(juce::TextEditor::backgroundColourId,selected?EditStyle::plateSel:EditStyle::plate);name.setColour(juce::TextEditor::textColourId,selected?juce::Colour(0xff141414):EditStyle::text);te::VolumeAndPanPlugin* v=index<0?s.edit->getMasterVolumePlugin().get():s.trackAt(index).getVolumePlugin();if(!name.hasKeyboardFocus(true))name.setText(index<0?zh("主输出"):s.trackAt(index).getName(),juce::dontSendNotification);name.applyColourToAllText(selected?juce::Colour(0xff141414):EditStyle::text,true);if(!volume.isMouseButtonDown()&&!volume.hasKeyboardFocus(true))volume.setValue(v->getVolumeDb(),juce::dontSendNotification);if(!pan.isMouseButtonDown())pan.setValue(v->getPan(),juce::dontSendNotification);
  if(index>=0){send.setEnabled(te::getAudioTracks(*s.edit).size()>1);auto& t=s.trackAt(index);mute.setToggleState(t.isMuted(false),juce::dontSendNotification);solo.setToggleState(t.isSolo(false),juce::dontSendNotification);auto* target=t.getOutput().getDestinationTrack();output.setButtonText(target?target->getName():zh("主输出"));output.setTooltip(zh("主输出：")+output.getButtonText());auto sends=t.pluginList.getPluginsOfType<te::AuxSendPlugin>();send.setButtonText(sends.isEmpty()?zh("+ 发送"):juce::String(sends.size())+zh(" 发送"));}else output.setButtonText(zh("主输出"));auto chain=PluginChain::external(s,index);for(int j=0;j<5;++j){auto& b=slots[size_t(j)];b.setButtonText(j<chain.size()?chain[j]->getName()+(!chain[j]->getAudioPluginInstance()?zh(" [缺失]"):chain[j]->isEnabled()?"":zh(" [旁通]")):juce::String::charToString(juce::juce_wchar('A'+j))+"   ·");b.setTooltip(j<chain.size()?chain[j]->getName()+zh(" · 点击打开编辑器"):zh("插入插件"));}syncing=false;repaint();
 }
 void routeMenu(bool isSend){juce::PopupMenu menu;if(!isSend)menu.addItem(1,"Master");auto tracks=te::getAudioTracks(*s.edit);for(int j=0;j<tracks.size();++j)if(j!=index){if(isSend){juce::PopupMenu mode;mode.addItem(100+j*2,zh("推子后 · 0 dB"));mode.addItem(101+j*2,zh("推子前 · 0 dB"));menu.addSubMenu(tracks[j]->getName(),mode);}else menu.addItem(j+2,tracks[j]->getName());}menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(isSend?&send:&output),[safe=juce::Component::SafePointer<TrackStrip>(this),isSend](int result){if(!safe||result==0)return;safe->act([safe,result,isSend]{if(isSend)safe->s.addSend(safe->index,(result-100)/2,0,(result-100)%2!=0);else safe->s.route(safe->index,result-2);});});}
 void resized()override{const int w=getWidth(),h=getHeight();const int slotH=std::max(9,(h-6)/5);name.setBounds(10,3,124,20);mute.setBounds(10,28,24,18);solo.setBounds(36,28,24,18);mode.setBounds(64,28,68,18);pan.setBounds(10,h-30,24,24);volume.setBounds(38,h-27,96,18);output.setBounds(142,3,70,20);send.setBounds(142,28,70,20);for(int j=0;j<5;++j)slots[size_t(j)].setBounds(220,3+j*slotH,std::max(40,w-224),slotH-1);}
 void paint(juce::Graphics& g)override{
  const int h=getHeight(),w=getWidth();
  g.fillAll(selected?EditStyle::header.brighter(0.06f):EditStyle::header);
  // 左侧轨道色条：Pro Tools 用它标识轨道归属，主输出用固定色。
  g.setColour(index<0?EditStyle::master:EditStyle::trackColour(index));g.fillRect(0,0,6,h-1);
  auto plate=juce::Rectangle<float>(9.0f,2.0f,126.0f,22.0f);
  g.setColour(selected?EditStyle::plateSel:EditStyle::plate);g.fillRoundedRectangle(plate,2.5f);
  g.setColour(EditStyle::edge);g.drawRoundedRectangle(plate,2.5f,1.0f);
  for(int j=0;j<5;++j){auto b=slots[size_t(j)].getBounds().toFloat().reduced(0.5f,0.5f);g.setColour(EditStyle::slot);g.fillRoundedRectangle(b,2.0f);}
  g.setColour(EditStyle::edge);g.drawVerticalLine(138,0,float(h));g.drawVerticalLine(216,0,float(h));g.drawHorizontalLine(h-1,0,float(w));
 }
 void mouseDown(const juce::MouseEvent&)override{if(select)select(index);}
};
class SideList final:public juce::Component {
public:Session& s;bool clips;int selected=-1;std::function<void(int)> chosen;explicit SideList(Session& session,bool isClips):s(session),clips(isClips){}
 static constexpr int rowH=25;void paint(juce::Graphics& g)override{g.fillAll(EditStyle::bg);g.setFont(11);int n=clips?s.clips().size():te::getAudioTracks(*s.edit).size()+1;auto tracks=te::getAudioTracks(*s.edit);for(int i=0;i<n;++i){const int y=i*rowH;if(i==selected){g.setColour(EditStyle::accent.darker(0.45f));g.fillRect(0,y,getWidth(),rowH);}else if(i%2){g.setColour(EditStyle::rowOdd);g.fillRect(0,y,getWidth(),rowH);}g.setColour(EditStyle::edge);g.drawHorizontalLine(y+rowH-1,0,float(getWidth()));g.setColour(!clips&&i==tracks.size()?EditStyle::master:EditStyle::trackColour(i));g.fillRect(5,y+5,4,rowH-10);g.setColour(EditStyle::text);juce::String text=clips?s.clips()[i]->getName():i<tracks.size()?tracks[i]->getName():zh("主输出");g.drawText(text,16,y,std::max(10,getWidth()-22),rowH,juce::Justification::centredLeft,true);}}
 void refresh(){setSize(std::max(100,getWidth()),std::max(150,(clips?s.clips().size():te::getAudioTracks(*s.edit).size()+1)*rowH));repaint();}
 void mouseDown(const juce::MouseEvent& e)override{int n=clips?s.clips().size():te::getAudioTracks(*s.edit).size()+1;int i=e.y/rowH;if(i<n&&chosen)chosen(i);}
};
class MainPanel final:public juce::Component,public juce::FileDragAndDropTarget,private juce::Timer,private juce::MenuBarModel {
public:
 enum Command {addTrack,importFile,saveProject,openProject,saveCopy,undoEdit,redoEdit,splitClip,copyClip,removeClip,moveClip,trimClip,envelope,exportWave,saveUserTemplate,openUserTemplate,relinkMedia,crossfadeClips,recovery,plugins,
  // 追加命令只能放在末尾：既有 0..19 与 buttons[] 下标一一对应。
  modeShuffle,modeSlip,modeSpot,modeGrid,toolSelector,toolTrimmer,toolGrabber,toolSmart,cycleEditMode,healClip,nextBoundary,prevBoundary};
 // 命令注册表（唯一真源）：按钮文字、菜单名、默认键位都取自这里。
 struct CommandSpec{Command cmd;const char* name;const char* category;juce::KeyPress key;std::optional<juce::KeyPress> altKey;};
 static juce::KeyPress specKey(int code,int mods=0){return juce::KeyPress(code,juce::ModifierKeys(mods),0);}
 static const std::vector<CommandSpec>& commandSpecs(){
  static const std::vector<CommandSpec> specs={
   {addTrack,"添加轨道","轨道",{},{}},
   {importFile,"导入音频","文件",specKey('I',juce::ModifierKeys::ctrlModifier),{}},
   {saveProject,"保存","文件",specKey('S',juce::ModifierKeys::ctrlModifier),{}},
   {openProject,"打开","文件",specKey('O',juce::ModifierKeys::ctrlModifier),{}},
   {saveCopy,"另存为","文件",{},{}},
   {undoEdit,"撤销","编辑",specKey('Z',juce::ModifierKeys::ctrlModifier),{}},
   {redoEdit,"重做","编辑",specKey('Z',juce::ModifierKeys::ctrlModifier|juce::ModifierKeys::shiftModifier),specKey('Y',juce::ModifierKeys::ctrlModifier)},
   {splitClip,"切分","片段",specKey('E',juce::ModifierKeys::ctrlModifier),{}},
   {copyClip,"复制","片段",{},{}},
   {removeClip,"删除片段","片段",specKey(juce::KeyPress::deleteKey),{}},
   {moveClip,"移动","片段",{},{}},
   {trimClip,"裁剪","片段",{},{}},
   {envelope,"应用增益/淡化","片段",{},{}},
   {exportWave,"导出 WAV","文件",{},{}},
   {saveUserTemplate,"保存自定模板","文件",{},{}},
   {openUserTemplate,"从模板新建","文件",{},{}},
   {relinkMedia,"重定位素材","片段",{},{}},
   {crossfadeClips,"交叉淡化","片段",{},{}},
   {recovery,"保存恢复点","文件",{},{}},
   {plugins,"插件链","轨道",{},{}},
   {modeShuffle,"拖曳","编辑模式",specKey(juce::KeyPress::F1Key),specKey('1',juce::ModifierKeys::altModifier)},
   {modeSlip,"滑动","编辑模式",specKey(juce::KeyPress::F2Key),specKey('2',juce::ModifierKeys::altModifier)},
   {modeSpot,"定点","编辑模式",specKey(juce::KeyPress::F3Key),specKey('3',juce::ModifierKeys::altModifier)},
   {modeGrid,"网格","编辑模式",specKey(juce::KeyPress::F4Key),specKey('4',juce::ModifierKeys::altModifier)},
   {toolSelector,"选择","工具",specKey(juce::KeyPress::F7Key),{}},
   {toolTrimmer,"裁剪","工具",specKey(juce::KeyPress::F6Key),{}},
   {toolGrabber,"抓取","工具",specKey(juce::KeyPress::F8Key),{}},
   {toolSmart,"智能","工具",specKey('7',juce::ModifierKeys::ctrlModifier),{}},
   {cycleEditMode,"循环编辑模式","编辑模式",specKey('\''),{}},
   {healClip,"复原切分","片段",specKey('H',juce::ModifierKeys::ctrlModifier),{}},
   {nextBoundary,"下一片段边界","导航",specKey(juce::KeyPress::tabKey),{}},
   {prevBoundary,"上一片段边界","导航",specKey(juce::KeyPress::tabKey,juce::ModifierKeys::shiftModifier),{}},
  };
  return specs;
 }
 static const CommandSpec* findCommand(Command cmd){for(auto& s:commandSpecs())if(s.cmd==cmd)return &s;return nullptr;}
 static const CommandSpec* findCommandForKey(const juce::KeyPress& key){
  const int mask=juce::ModifierKeys::allKeyboardModifiers,mods=key.getModifiers().getRawFlags()&mask;
  for(auto& s:commandSpecs())for(const auto* candidate:{&s.key,s.altKey?&*s.altKey:nullptr}){
   if(candidate==nullptr||candidate->getKeyCode()<=0)continue;
   if((candidate->getModifiers().getRawFlags()&mask)!=mods)continue;
   const int a=candidate->getKeyCode(),b=key.getKeyCode();
   if(a==b||(a<256&&b<256&&std::tolower(a)==std::tolower(b)))return &s;
  }
  return nullptr;
 }
 static juce::String shortcutText(const juce::KeyPress& key){
  if(key.getKeyCode()<=0)return {};
  juce::String text;
  if(key.getModifiers().isCtrlDown())text<<"Ctrl+";
  if(key.getModifiers().isShiftDown())text<<"Shift+";
  if(key.getModifiers().isAltDown())text<<"Alt+";
  const int code=key.getKeyCode();
  if(code>=juce::KeyPress::F1Key&&code<=juce::KeyPress::F12Key)text<<"F"<<juce::String(1+code-juce::KeyPress::F1Key);
  else if(code==juce::KeyPress::deleteKey)text<<"Delete";
  else if(code==juce::KeyPress::tabKey)text<<"Tab";
  else if(code==juce::KeyPress::escapeKey)text<<"Esc";
  else if(code>32&&code<127)text<<juce::String::charToString(juce::juce_wchar(std::toupper(code)));
  else text<<key.getTextDescription();
  return text;
 }
 EditStyle::Look look;juce::TooltipWindow tips{this,650};ExportJob exportJob;juce::TextButton cancelExport{zh("取消导出")};juce::ComboBox exportDepth;
 Session& session;Timeline timeline;TimeRuler ruler;SyncViewport viewport,trackViewport;juce::Component strips;juce::Viewport navViewport,clipViewport;SideList nav,clipList;
 juce::MenuBarComponent menu{this};juce::Label title,status,help,counter,version;juce::Image brandImage;juce::ImageComponent brandComp;juce::Rectangle<int> brandBounds;std::array<juce::Label,10> fieldLabels;juce::Label clipHeading,mixHeading;
 EditTextEditor start,end,cursor,gain,fadeIn,fadeOut,trackDb,trackPan,masterDb,sendDb;juce::ToggleButton mute{zh("静音")},solo{zh("独奏")},preSend{zh("推子前")};juce::ComboBox outputTrack;juce::Label mixHelp;
 juce::TextButton applyMix{zh("应用混音")},busButton{zh("添加总线")},routeButton{zh("设置输出")},sendButton{zh("添加发送")};juce::Slider zoom;juce::ToggleButton snap{zh("吸附")};
 std::vector<std::unique_ptr<juce::TextButton>> buttons;std::unique_ptr<juce::FileChooser> chooser;std::unique_ptr<PluginsWindow> pluginWindow;std::unique_ptr<HostedPluginWindow> inlineEditor;
 std::array<juce::TextButton,4> modes;std::array<juce::TextButton,4> tools;std::array<juce::TextButton,5> transport;std::vector<int> groupDividers;juce::TextButton rowMinus{zh("−")},rowPlus{zh("+")};juce::TextButton properties{zh("片段属性")},tasks{zh("任务")},routing{zh("路由属性")};juce::ComboBox gridSize;
 std::vector<std::unique_ptr<TrackStrip>> rows;bool syncingScroll=false,showLeft=true,showRight=true,persist=false,zoomGesture=false;double zoomAnchorSample=0;int zoomAnchorPixel=0;int leftWidth=165,rightWidth=190,controlWidth=480,bottomMode=0;int dragDivider=0;te::Edit* rowEdit=nullptr;int rowCount=-1;int64_t lastSnapshot=0;int snapshotTicks=0;
 explicit MainPanel(Session& s,bool keepLayout=false):session(s),timeline(s),ruler(timeline),nav(s,false),clipList(s,true),persist(keepLayout){
  setComponentID("edit-workspace");setTitle(zh("编辑工作区"));timeline.setComponentID("timeline");nav.setComponentID("track-navigation");clipList.setComponentID("clip-list");setLookAndFeel(&look);setWantsKeyboardFocus(true);viewport.setViewedComponent(&timeline,false);trackViewport.setViewedComponent(&strips,false);trackViewport.setScrollBarsShown(false,false);navViewport.setViewedComponent(&nav,false);clipViewport.setViewedComponent(&clipList,false);navViewport.setScrollBarsShown(true,false);clipViewport.setScrollBarsShown(true,false);
  for(auto* c:std::initializer_list<juce::Component*>{&menu,&viewport,&trackViewport,&ruler,&navViewport,&clipViewport,&status,&version,&counter,&zoom,&snap,&properties,&tasks,&routing,&gridSize,&rowMinus,&rowPlus,&brandComp})addAndMakeVisible(*c);
  viewport.moved=[this](auto a){if(!syncingScroll){syncingScroll=true;trackViewport.setViewPosition(0,a.getY());syncingScroll=false;}ruler.scrollX=a.getX();ruler.repaint();};trackViewport.moved=[this](auto a){if(!syncingScroll){syncingScroll=true;viewport.setViewPosition(viewport.getViewPositionX(),a.getY());syncingScroll=false;}};
  nav.chosen=[this](int i){selectTrack(i<te::getAudioTracks(*session.edit).size()?i:-1,true);};clipList.chosen=[this](int i){timeline.cancelDrag();timeline.clearTimeSelection();timeline.selected=i;auto* c=session.clips()[i];timeline.selectedTrack=te::getAudioTracks(*session.edit).indexOf(dynamic_cast<te::AudioTrack*>(c->getTrack()));timeline.cursor=Session::samples(c->getPosition().getStart());viewport.setViewPosition(std::max(0,timeline.x(timeline.cursor)-40),timeline.selectedTrack*EditStyle::rowHeight);syncInspector();};
  for(auto& spec:commandSpecs()){auto b=std::make_unique<juce::TextButton>(zh(spec.name));b->setWantsKeyboardFocus(false);b->onClick=[this,cmd=spec.cmd]{perform(cmd);};addChildComponent(*b);buttons.push_back(std::move(b));}
  const char* modesText[]={"拖曳","滑动","定点","网格"};const char* modeTips[]={"拖曳模式（Shuffle）：移动或删除后同轨片段自动闭合空档；Ctrl+单击切换锁定","滑动模式（Slip）：拖动片段不吸附网格","定点模式（Spot）：松开后输入起点采样，确认才移动","网格模式（Grid）：拖动按网格吸附"};for(int i=0;i<4;++i){auto& b=modes[size_t(i)];b.setButtonText(zh(modesText[i]));b.setWantsKeyboardFocus(false);addAndMakeVisible(b);b.setTooltip(zh(modeTips[i]));b.onClick=[this,i]{if(i==0&&juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown()){toggleShuffleLock();return;}setEditMode(EditMode(i));};}setEditMode(EditMode::Grid);
  const char* toolText[]={"选择","裁剪","抓取","智能"};const char* toolTips[]={"选择工具（F7）：框选时间选区","裁剪工具（F6）：拖片段左/右边缘修整","抓取工具（F8）：拖动片段整体移动","智能工具（Ctrl+7）：上 1/3 选择 · 中 1/3 抓取 · 下 1/3 靠边修整"};for(int i=0;i<4;++i){auto& b=tools[size_t(i)];b.setButtonText(zh(toolText[i]));b.setWantsKeyboardFocus(false);b.setTooltip(zh(toolTips[i]));addAndMakeVisible(b);b.onClick=[this,i]{setTool(i);};}setTool(0);rowMinus.setWantsKeyboardFocus(false);rowPlus.setWantsKeyboardFocus(false);rowMinus.setTooltip(zh("行高：变窄"));rowPlus.setTooltip(zh("行高：变宽"));rowMinus.onClick=[this]{setRowHeight(EditStyle::rowHeight-EditStyle::rowHeightStep);};rowPlus.onClick=[this]{setRowHeight(EditStyle::rowHeight+EditStyle::rowHeightStep);};
  const char* transportText[]={"|<","<<",">", "■", "录音"};for(int i=0;i<5;++i){auto& b=transport[size_t(i)];b.setButtonText(i==4?zh(transportText[i]):juce::String(transportText[i]));b.setWantsKeyboardFocus(false);addAndMakeVisible(b);b.setEnabled(i==0);b.setTooltip(i==0?zh("定位到工程开头"):i==4?zh("录音工作流暂缓"):zh("设备播放尚未接入此编辑窗口"));}transport[0].onClick=[this]{timeline.cursor=0;viewport.setViewPosition(0,viewport.getViewPositionY());cursor.setText("0",false);updateCounter();timeline.repaint();ruler.repaint();};

  for(auto* field:{&start,&end,&cursor,&gain,&fadeIn,&fadeOut,&trackDb,&trackPan,&masterDb,&sendDb}){field->setInputRestrictions(18,"0123456789.-");field->setText("0");field->setColour(juce::TextEditor::backgroundColourId,EditStyle::lcd);field->setColour(juce::TextEditor::outlineColourId,EditStyle::edge);field->setColour(juce::TextEditor::textColourId,EditStyle::green);field->setColour(juce::TextEditor::focusedOutlineColourId,EditStyle::accent);addChildComponent(field);}end.setText("48000");cursor.onReturnKey=[this]{action([this]{timeline.cursor=editSampleValue(cursor);updateCounter();timeline.repaint();ruler.repaint();});};
  const char* fieldIds[]={"selection-start","selection-end","edit-cursor","clip-gain","clip-fade-in","clip-fade-out","track-volume","track-pan","master-volume","send-volume"};juce::TextEditor* fields[]={&start,&end,&cursor,&gain,&fadeIn,&fadeOut,&trackDb,&trackPan,&masterDb,&sendDb};for(int i=0;i<10;++i){fields[i]->setComponentID(fieldIds[i]);fields[i]->setTitle(fieldIds[i]);fields[i]->onTextChange=[this,i]{inputEvent("field-edit-"+juce::String(i));};}
  const char* captions[]={"起点 · 采样","终点 · 采样","光标 · 采样","增益 · dB","淡入 · 采样","淡出 · 采样","推子 · dB","声像 · -1..1","Master · dB","发送 · dB"};for(int i=0;i<10;++i){fields[i]->setTitle(zh(captions[i]));fieldLabels[size_t(i)].setText(zh(captions[i]),juce::dontSendNotification);fieldLabels[size_t(i)].setFont(juce::FontOptions(11));addChildComponent(fieldLabels[size_t(i)]);}
  zoom.setRange(5,1000,0.1);zoom.setSkewFactorFromMidPoint(60);zoom.setValue(timeline.scale);zoom.setSliderStyle(juce::Slider::LinearHorizontal);zoom.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);zoom.setTooltip(zh("时间线水平缩放"));zoom.onDragStart=[this]{captureZoomAnchor();zoomGesture=true;};zoom.onDragEnd=[this]{zoomGesture=false;};zoom.onValueChange=[this]{setTimelineZoom(zoom.getValue());};
  gridSize.addItem(zh("10 毫秒"),1);gridSize.addItem(zh("100 毫秒"),2);gridSize.addItem(zh("1 秒"),3);gridSize.setSelectedId(1,juce::dontSendNotification);gridSize.setTooltip(zh("绝对时间网格；音乐节拍网格后续接入"));gridSize.onChange=[this]{setGrid();};snap.setToggleState(true,juce::dontSendNotification);snap.onClick=[this]{setGrid();};setGrid();
  for(auto* c:std::initializer_list<juce::Component*>{&mute,&solo,&preSend,&outputTrack,&applyMix,&busButton,&routeButton,&sendButton,&exportDepth,&cancelExport})addChildComponent(c);
  applyMix.onClick=[this]{action([this]{if(timeline.selectedTrack>=0)session.setMix(timeline.selectedTrack,float(editNumberValue(trackDb)),float(editNumberValue(trackPan)),mute.getToggleState(),solo.getToggleState());session.setMaster(float(editNumberValue(masterDb)));});};busButton.onClick=[this]{action([this]{timeline.selectedTrack=session.addBus();});};routeButton.onClick=[this]{action([this]{session.route(timeline.selectedTrack,outputTrack.getSelectedId()-2);});};sendButton.onClick=[this]{action([this]{session.addSend(timeline.selectedTrack,outputTrack.getSelectedId()-2,float(editNumberValue(sendDb)),preSend.getToggleState());});};
  exportDepth.addItem(zh("PCM 24 位"),24);exportDepth.addItem(zh("浮点 32 位"),32);exportDepth.setSelectedId(24);cancelExport.onClick=[this]{action([this]{exportJob.cancel();});};properties.onClick=[this]{bottomMode=bottomMode==1?0:1;resized();};tasks.onClick=[this]{bottomMode=bottomMode==2?0:2;resized();};routing.onClick=[this]{bottomMode=bottomMode==3?0:3;syncMixer();resized();};
  timeline.changed=[this]{grabKeyboardFocus();syncInspector();};timeline.execute=[this](auto fn){action([this,fn]{fn();syncInspector();});};timeline.onSpotRejected=[this]{status.setText(zh("未执行：定点起点需为非负整数采样"),juce::dontSendNotification);};counter.setColour(juce::Label::backgroundColourId,EditStyle::lcd);counter.setColour(juce::Label::textColourId,EditStyle::green);counter.setFont(juce::Font(juce::FontOptions(15).withStyle("Bold")));counter.setJustificationType(juce::Justification::centredLeft);counter.setBorderSize(juce::BorderSize<int>(4,10,4,6));counter.setMinimumHorizontalScale(1.0f);counter.setTooltip(zh("光标时间码 · 30fps显示基准；下行为分秒，不代表视频同步已接入"));status.setFont(juce::FontOptions(11));status.setText(zh("就绪 · 离线编辑"),juce::dontSendNotification);version.setFont(juce::FontOptions(11));version.setColour(juce::Label::textColourId,EditStyle::muted);version.setJustificationType(juce::Justification::right);version.setText(juce::String::fromUTF8("DAW 工作站 | v")+juce::String(kAppVersion),juce::dontSendNotification);
  brandImage=juce::ImageCache::getFromMemory(BinaryData::brand_png,BinaryData::brand_pngSize);
  brandComp.setImage(brandImage);brandComp.setInterceptsMouseClicks(false,false);brandComp.setBufferedToImage(true);
  if(persist)if(auto xml=juce::XmlDocument::parse(layoutFile())){leftWidth=std::clamp(xml->getIntAttribute("left",165),130,260);rightWidth=std::clamp(xml->getIntAttribute("right",190),145,320);showLeft=xml->getBoolAttribute("showLeft",true);showRight=xml->getBoolAttribute("showRight",true);timeline.scale=std::clamp(xml->getDoubleAttribute("zoom",12),5.0,1000.0);zoom.setValue(timeline.scale,juce::dontSendNotification);EditStyle::rowHeight=std::clamp(xml->getIntAttribute("rowHeight",64),EditStyle::rowHeightMin,EditStyle::rowHeightMax);}
  setSize(1600,900);refresh();startTimer(200);
 }
 ~MainPanel()override{stopTimer();viewport.moved=nullptr;trackViewport.moved=nullptr;if(persist){juce::XmlElement xml("LAYOUT");xml.setAttribute("left",leftWidth);xml.setAttribute("right",rightWidth);xml.setAttribute("showLeft",showLeft);xml.setAttribute("showRight",showRight);xml.setAttribute("zoom",timeline.scale);xml.setAttribute("rowHeight",EditStyle::rowHeight);xml.writeTo(layoutFile());}inlineEditor.reset();pluginWindow.reset();setLookAndFeel(nullptr);}
 juce::File layoutFile()const{return juce::File(STUDIO_DATA_ROOT).getChildFile("user-gui-layout.xml");}
 void setRowHeight(int value){EditStyle::rowHeight=std::clamp(value,EditStyle::rowHeightMin,EditStyle::rowHeightMax);resized();timeline.refresh();repaint();}
 void setTool(int i){i=std::clamp(i,0,3);timeline.cancelDrag();timeline.tool=i;timeline.hoverZone=edit_policy::ToolZone::None;for(int j=0;j<4;++j)tools[size_t(j)].setToggleState(i==j,juce::dontSendNotification);timeline.setMouseCursor(i==2?juce::MouseCursor::DraggingHandCursor:i==1?juce::MouseCursor::LeftRightResizeCursor:i==3?juce::MouseCursor::NormalCursor:juce::MouseCursor::IBeamCursor);}
 void setEditMode(EditMode m){timeline.cancelDrag();timeline.mode=m;for(int i=0;i<4;++i)modes[size_t(i)].setToggleState(i==int(m),juce::dontSendNotification);}
 void toggleShuffleLock(){timeline.shuffleLocked=!timeline.shuffleLocked;modes[0].setTooltip(zh(timeline.shuffleLocked?"拖曳模式（Shuffle）：已锁定，移动/删除不自动闭合空档；Ctrl+单击解锁":"拖曳模式（Shuffle）：移动或删除后同轨片段自动闭合空档；Ctrl+单击切换锁定"));status.setText(zh(timeline.shuffleLocked?"拖曳模式已锁定":"拖曳模式已解锁"),juce::dontSendNotification);}
 void setGrid(){timeline.grid=edit_policy::effectiveGrid(snap.getToggleState(),gridSize.getSelectedId(),timeline.tempSnap);}
 void updateCounter(){counter.setText(EditStyle::timecode(timeline.cursor)+"\n"+EditStyle::clock(timeline.cursor),juce::dontSendNotification);ruler.repaint();}
 void selectTrack(int index,bool reveal){timeline.cancelDrag();timeline.selectedTrack=index;timeline.selected=-1;if(reveal)viewport.setViewPosition(viewport.getViewPositionX(),(index<0?te::getAudioTracks(*session.edit).size():index)*EditStyle::rowHeight);syncInspector();grabKeyboardFocus();}
 void showPlugins(int index){inlineEditor.reset();pluginWindow=std::make_unique<PluginsWindow>(session,index);}
 void slotClicked(int index,int slot){action([this,index,slot]{auto chain=PluginChain::external(session,index);if(slot<chain.size()){chain[slot]->initialiseFully();if(!chain[slot]->getAudioPluginInstance()){showPlugins(index);return;}pluginWindow.reset();inlineEditor=std::make_unique<HostedPluginWindow>(*chain[slot]);}else showPlugins(index);});}
 void action(std::function<void()> fn){try{fn();status.setText(zh("操作完成 · 离线编辑"),juce::dontSendNotification);refresh();}catch(const std::exception& e){status.setText(zh("未执行：")+juce::String::fromUTF8(e.what()),juce::dontSendNotification);}}
 void syncRows(){auto tracks=te::getAudioTracks(*session.edit);if(rowEdit!=session.edit.get()||rowCount!=tracks.size()){rows.clear();rowEdit=session.edit.get();rowCount=tracks.size();for(int i=0;i<=tracks.size();++i){auto row=std::make_unique<TrackStrip>(session,i==tracks.size()?-1:i);row->trace=[this](const auto& event){inputEvent(event);};row->act=[this](auto fn){action(fn);};row->select=[this](int index){selectTrack(index,false);};row->insert=[this](int index,int slot){slotClicked(index,slot);};strips.addAndMakeVisible(*row);rows.push_back(std::move(row));}strips.setSize(controlWidth,timeline.getHeight()+(viewport.getHorizontalScrollBar().isVisible()?viewport.getScrollBarThickness():0));for(int i=0;i<int(rows.size());++i)rows[size_t(i)]->setBounds(0,i*EditStyle::rowHeight,controlWidth,EditStyle::rowHeight);}for(int i=0;i<int(rows.size());++i){auto& row=*rows[size_t(i)];row.selected=(i<tracks.size())?(i==timeline.selectedTrack):(timeline.selectedTrack<0);row.sync();}nav.selected=timeline.selectedTrack<0?tracks.size():timeline.selectedTrack;nav.repaint();clipList.selected=timeline.selected;clipList.repaint();}
 void refresh(){auto count=te::getAudioTracks(*session.edit).size();if(timeline.selectedTrack>=count)timeline.selectedTrack=count>0?count-1:-1;timeline.refresh();syncRows();syncMixer();nav.refresh();clipList.refresh();updateCounter();auto missing=session.missingMedia();if(!missing.isEmpty())status.setText(zh("缺失素材：")+juce::String(missing.size())+zh(" 个 · 文件菜单可重定位"),juce::dontSendNotification);repaint();}
 void syncInspector(){syncRows();syncMixer();cursor.setText(juce::String(timeline.cursor),false);if(auto* c=timeline.selection()){start.setText(juce::String(Session::samples(c->getPosition().getStart())),false);end.setText(juce::String(Session::samples(c->getPosition().getEnd())),false);if(auto* a=dynamic_cast<te::WaveAudioClip*>(c)){gain.setText(juce::String(a->getGainDB()),false);fadeIn.setText(juce::String(std::llround(a->getFadeIn().inSeconds()*48000)),false);fadeOut.setText(juce::String(std::llround(a->getFadeOut().inSeconds()*48000)),false);}}if(timeline.editSelection.valid()){start.setText(juce::String(timeline.editSelection.start),false);end.setText(juce::String(timeline.editSelection.end),false);}updateCounter();timeline.repaint();}
 void syncMixer(){auto tracks=te::getAudioTracks(*session.edit);outputTrack.clear(juce::dontSendNotification);outputTrack.addItem("Master",1);for(int i=0;i<tracks.size();++i)outputTrack.addItem(tracks[i]->getName(),i+2);if(timeline.selectedTrack>=0&&timeline.selectedTrack<tracks.size()){auto* t=tracks[timeline.selectedTrack];auto* v=t->getVolumePlugin();trackDb.setText(juce::String(v->getVolumeDb(),2),false);trackPan.setText(juce::String(v->getPan(),3),false);mute.setToggleState(t->isMuted(false),juce::dontSendNotification);solo.setToggleState(t->isSolo(false),juce::dontSendNotification);auto* target=t->getOutput().getDestinationTrack();outputTrack.setSelectedId(target?tracks.indexOf(target)+2:1,juce::dontSendNotification);}else outputTrack.setSelectedId(1,juce::dontSendNotification);masterDb.setText(juce::String(session.edit->getMasterVolumePlugin()->getVolumeDb(),2),false);}
 void captureZoomAnchor(){int oldX=viewport.getViewPositionX(),cursorX=timeline.x(timeline.cursor);bool visible=cursorX>=oldX&&cursorX<oldX+viewport.getViewWidth();zoomAnchorSample=visible?double(timeline.cursor):double(oldX)*48000.0/timeline.scale;zoomAnchorPixel=visible?cursorX-oldX:0;}
 void setTimelineZoom(double value){timeline.cancelDrag();int oldY=viewport.getViewPositionY();if(!zoomGesture)captureZoomAnchor();timeline.scale=value;timeline.refresh();strips.setSize(controlWidth,timeline.getHeight()+(viewport.getHorizontalScrollBar().isVisible()?viewport.getScrollBarThickness():0));viewport.setViewPosition(std::max(0,int(std::llround(zoomAnchorSample*value/48000.0))-zoomAnchorPixel),oldY);trackViewport.setViewPosition(0,viewport.getViewPositionY());ruler.scrollX=viewport.getViewPositionX();ruler.repaint();}
 void resetEditView(){timeline.resetView();viewport.setViewPosition(0,0);start.setText("0",false);end.setText(juce::String(std::max<int64_t>(48000,Session::samples(tracktion::TimePosition::fromSeconds(session.edit->getLength().inSeconds())))),false);cursor.setText("0",false);for(auto* field:{&gain,&fadeIn,&fadeOut})field->setText("0",false);updateCounter();}
 void loadProjectForUi(const juce::File& file,bool isTemplate){inlineEditor.reset();pluginWindow.reset();require(!session.edit->hasChangedSinceSaved(),"Save the current project before opening another");if(isTemplate)session.loadTemplate(file);else session.openProject(file);resetEditView();}
    void choose(Command command){

        auto mode=(command==saveCopy||command==exportWave||command==saveUserTemplate)?juce::FileBrowserComponent::saveMode:juce::FileBrowserComponent::openMode;
        auto pattern=(command==importFile||command==relinkMedia)?"*.wav;*.bwf;*.aif;*.aiff;*.flac":command==exportWave?"*.wav":(command==saveUserTemplate||command==openUserTemplate)?"*.swtemplate":"*.tracktionedit";
        chooser=std::make_unique<juce::FileChooser>(zh("选择文件"),session.root,pattern);
        chooser->launchAsync(mode|juce::FileBrowserComponent::canSelectFiles,[safe=juce::Component::SafePointer<MainPanel>(this),command](const juce::FileChooser& f){if(!safe)return;auto file=f.getResult();if(file==juce::File())return;safe->action([safe,file,command]{
            if(command==importFile)safe->import(file);
            if(command==saveUserTemplate)safe->session.saveTemplate(file.withFileExtension("swtemplate"));
            if(command==openUserTemplate)safe->loadProjectForUi(file,true);
            if(command==relinkMedia){auto* audio=dynamic_cast<te::WaveAudioClip*>(safe->timeline.selection());require(audio!=nullptr,"Select an audio clip");safe->session.relink(*audio,file);}
            if(command==saveCopy)safe->session.saveAs(file.withFileExtension("tracktionedit"));
            if(command==openProject)safe->loadProjectForUi(file,false);
            if(command==exportWave)safe->exportJob.start(safe->session,file.withFileExtension("wav"),editSampleValue(safe->start),editSampleValue(safe->end),safe->exportDepth.getSelectedId());
        });});
    }
    void import(const juce::File& f){int track=std::clamp(timeline.selectedTrack,0,te::getAudioTracks(*session.edit).size());auto* imported=session.importAudio(f,track,timeline.cursor);timeline.cancelDrag();timeline.clearTimeSelection();timeline.selected=session.clips().indexOf(imported);timeline.selectedTrack=te::getAudioTracks(*session.edit).indexOf(dynamic_cast<te::AudioTrack*>(imported->getTrack()));syncInspector();}
    void perform(Command command){
        timeline.cancelDrag();
        if(command==nextBoundary||command==prevBoundary){
            const auto bounds=session.clipBoundaries(timeline.selectedTrack);
            if(auto next=edit_policy::nextBoundary(bounds,timeline.cursor,command==nextBoundary?1:-1)){
                timeline.cursor=*next;const int cx=timeline.x(timeline.cursor),vx=viewport.getViewPositionX();
                if(cx<vx||cx>vx+viewport.getViewWidth()-20)viewport.setViewPosition(std::max(0,cx-40),viewport.getViewPositionY());
                syncInspector();
            }
            return;
        }
        if(command==modeShuffle||command==modeSlip||command==modeSpot||command==modeGrid){setEditMode(command==modeShuffle?EditMode::Shuffle:command==modeSlip?EditMode::Slip:command==modeSpot?EditMode::Spot:EditMode::Grid);return;}
        if(command==toolSelector||command==toolTrimmer||command==toolGrabber||command==toolSmart){setTool(command==toolSelector?0:command==toolTrimmer?1:command==toolGrabber?2:3);return;}
        if(command==cycleEditMode){setEditMode(EditMode((int(timeline.mode)+1)%4));return;}
        if(command==plugins){action([this]{showPlugins(timeline.selectedTrack);});return;}
        if(command==importFile||command==openProject||command==saveCopy||command==exportWave||command==saveUserTemplate||command==openUserTemplate||command==relinkMedia){choose(command);return;}
        action([this,command]{
            if(command==addTrack){session.begin("Add track");session.addTrack();return;}
            if(command==saveProject){session.save();return;}
            if(command==undoEdit||command==redoEdit){juce::var selectedId;if(auto* clip=timeline.selection())selectedId=clip->state.getProperty("id");if(command==undoEdit)session.undo();else session.redo();timeline.selected=-1;if(!selectedId.isVoid()){auto clips=session.clips();for(int i=0;i<clips.size();++i)if(clips[i]->state.getProperty("id")==selectedId){timeline.selected=i;break;}}syncInspector();return;}
            if(command==recovery){session.checkpoint();return;}
            auto* c=timeline.selection();require(c!=nullptr,"Select a clip first");
            if(command==healClip){auto* merged=session.heal(*c);timeline.selected=-1;if(merged!=nullptr){auto clips=session.clips();for(int i=0;i<clips.size();++i)if(clips[i]==merged){timeline.selected=i;break;}}syncInspector();return;}
            auto pos=editSampleValue(cursor);
            if(command==splitClip)session.split(*c,pos);
            if(command==copyClip)session.duplicate(*c,pos);
            if(command==removeClip){if(timeline.mode==EditMode::Shuffle){auto moves=timeline.shuffleRemovePlan(*c);if(!moves.empty())session.removeWithRipple(*c,moves);else session.erase(*c);}else session.erase(*c);timeline.selected=-1;}
            if(command==moveClip)session.move(*c,editSampleValue(start));
            if(command==trimClip)session.trim(*c,editSampleValue(start),editSampleValue(end));
            if(command==envelope){auto* audio=dynamic_cast<te::WaveAudioClip*>(c);require(audio!=nullptr,"Select audio clip");session.setEnvelope(*audio,float(editNumberValue(gain)),editSampleValue(fadeIn),editSampleValue(fadeOut));}
            if(command==crossfadeClips){auto* left=dynamic_cast<te::WaveAudioClip*>(c);require(left!=nullptr,"Select left audio clip");te::WaveAudioClip* right=nullptr;for(auto* item:session.clips())if(item!=left&&item->getTrack()==left->getTrack()&&item->getPosition().getStart()>left->getPosition().getStart()&&item->getPosition().getStart()<left->getPosition().getEnd()){right=dynamic_cast<te::WaveAudioClip*>(item);break;}require(right!=nullptr,"No overlapping right clip");session.crossfade(*left,*right);}
            syncInspector();
        });
    }

 bool inputProbe=false;juce::String lastInputEvent;int inputEventCount=0;
 void inputEvent(const juce::String& event){if(!inputProbe)return;lastInputEvent=event;++inputEventCount;session.root.getChildFile("gui-input-events.log").appendText(event+"\n");writeInputProbe();}
 void writeInputProbe(){auto* out=new juce::DynamicObject;auto* focus=juce::Component::getCurrentlyFocusedComponent();juce::String focusId;for(auto* c=focus;c&&focusId.isEmpty();c=c->getParentComponent())focusId=c->getComponentID();out->setProperty("focus",focusId);out->setProperty("last_event",lastInputEvent);out->setProperty("event_count",inputEventCount);out->setProperty("start",start.getText());out->setProperty("end",end.getText());out->setProperty("cursor_text",cursor.getText());out->setProperty("cursor",double(timeline.cursor));out->setProperty("selected_track",timeline.selectedTrack);out->setProperty("scale",timeline.scale);out->setProperty("zoom_anchor_sample",zoomAnchorSample);out->setProperty("zoom_anchor_pixel",zoomAnchorPixel);out->setProperty("scroll_x",viewport.getViewPositionX());out->setProperty("scroll_y",viewport.getViewPositionY());out->setProperty("ruler_x",ruler.scrollX);out->setProperty("time_start",double(timeline.editSelection.start));out->setProperty("time_end",double(timeline.editSelection.end));juce::Array<juce::var> names,editors,clips;for(auto* t:te::getAudioTracks(*session.edit))names.add(t->getName());for(auto& row:rows)editors.add(row->name.getText());for(auto* c:session.clips()){auto* item=new juce::DynamicObject;item->setProperty("start",double(Session::samples(c->getPosition().getStart())));item->setProperty("end",double(Session::samples(c->getPosition().getEnd())));clips.add(juce::var(item));}out->setProperty("track_names",names);out->setProperty("editor_names",editors);out->setProperty("clips",clips);session.root.getChildFile("gui-input-state.json").replaceWithText(juce::JSON::toString(juce::var(out)));}
 juce::StringArray getMenuBarNames()override{return {zh("文件"),zh("编辑"),zh("视图"),zh("轨道"),zh("片段"),zh("选项"),zh("窗口"),zh("帮助")};}
 juce::PopupMenu getMenuForIndex(int index,const juce::String&)override{
  juce::PopupMenu m;
  auto item=[&](Command c,const char* text=nullptr){
   auto* spec=findCommand(c);juce::PopupMenu::Item entry(zh(text?text:(spec?spec->name:"")));entry.itemID=100+int(c);
   if(spec)if(auto shortcut=shortcutText(spec->key);shortcut.isNotEmpty())entry.shortcutKeyDescription=shortcut;
   m.addItem(entry);
  };
  if(index==0){item(openProject,"打开工程…");item(importFile,"导入音频…");item(saveProject,"保存");item(saveCopy,"另存为…");m.addSeparator();item(recovery,"保存恢复点");item(saveUserTemplate,"保存用户模板…");item(openUserTemplate,"从用户模板新建…");item(relinkMedia,"重定位素材…");m.addSeparator();item(exportWave,"导出 WAV…");}
  if(index==1){item(undoEdit,"撤销");item(redoEdit,"重做");item(copyClip,"复制到光标");item(removeClip,"删除片段");}
  if(index==2){m.addItem(1,zh("轨道列表"),true,showLeft);m.addItem(2,zh("片段列表"),true,showRight);m.addItem(3,zh("片段属性"),true,bottomMode==1);m.addItem(4,zh("路由属性"),true,bottomMode==3);m.addSeparator();m.addItem(5,zh("恢复默认布局"));}
  if(index==3){item(addTrack,"新建音轨");m.addItem(6,zh("新建总线"));item(plugins,"插件链…");}
  if(index==4){item(splitClip,"在光标处切分");item(healClip,"复原切分");item(moveClip,"移动至属性起点");item(trimClip,"按属性范围裁剪");item(envelope,"应用增益与淡化");item(crossfadeClips,"交叉淡化");}
  if(index==5){m.addItem(7,zh("网格吸附"),true,snap.getToggleState());m.addItem(8,zh("时间码显示：30 fps"),false);}
  if(index==6){item(plugins,"当前轨道插件链…");m.addItem(9,zh("后台任务"));}
  if(index==7){m.addItem(10,zh("DAW 工作站"),false);m.addItem(11,zh("设备播放/录音尚未接入此窗口"),false);}
  return m;
 }
 void menuItemSelected(int id,int)override{if(id>=100){perform(Command(id-100));return;}if(id==1)showLeft=!showLeft;if(id==2)showRight=!showRight;if(id==3)bottomMode=bottomMode==1?0:1;if(id==4)bottomMode=bottomMode==3?0:3;if(id==5){showLeft=showRight=true;leftWidth=165;rightWidth=190;bottomMode=0;zoom.setValue(12);}if(id==6)busButton.onClick();if(id==7){snap.setToggleState(!snap.getToggleState(),juce::dontSendNotification);setGrid();}if(id==9)bottomMode=2;resized();}
 bool keyPressed(const juce::KeyPress& incoming)override{
  auto key=editInputKey(incoming);inputEvent("workspace-key-"+key.getTextDescription());
  // Ctrl+S 保持在焦点守卫之前：文本框内也能保存（与旧行为一致）。
  if(auto* spec=findCommandForKey(key);spec&&spec->cmd==saveProject){perform(saveProject);return true;}
  auto* focus=juce::Component::getCurrentlyFocusedComponent();for(auto* c=focus;c&&c!=this;c=c->getParentComponent())if(dynamic_cast<juce::TextEditor*>(c)||dynamic_cast<juce::ComboBox*>(c))return false;
  if(key.isKeyCode(juce::KeyPress::escapeKey)){if(timeline.dragging)timeline.cancelDrag();else setTool((timeline.tool+1)%4);return true;}
  // Shift+F4：按住期间临时吸附（松开在 keyStateChanged 里恢复）。
  if(key.getKeyCode()==juce::KeyPress::F4Key&&key.getModifiers().isShiftDown()){timeline.tempSnap=true;setGrid();return true;}
  // Smart Tool 组合键：F6+F7 / F7+F8（按住其一再按另一个）。
  {const int code=key.getKeyCode();if(!key.getModifiers().isAnyModifierKeyDown()&&(code==juce::KeyPress::F6Key||code==juce::KeyPress::F7Key||code==juce::KeyPress::F8Key)){const bool combo=(code==juce::KeyPress::F6Key&&juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::F7Key))||(code==juce::KeyPress::F7Key&&(juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::F6Key)||juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::F8Key)));if(combo){setTool(3);return true;}}}
  if(auto* spec=findCommandForKey(key)){perform(spec->cmd);return true;}
  return false;
 }
 bool keyStateChanged(bool)override{if(timeline.tempSnap&&(!juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::F4Key)||!juce::ModifierKeys::getCurrentModifiersRealtime().isShiftDown())){timeline.tempSnap=false;setGrid();}return false;}
 bool isInterestedInFileDrag(const juce::StringArray& files)override{for(auto f:files)if(juce::File(f).hasFileExtension("wav;bwf;aif;aiff;flac"))return true;return false;}
 void filesDropped(const juce::StringArray& files,int x,int y)override{action([this,files,x,y]{auto pos=timeline.getLocalPoint(this,juce::Point<int>{x,y});if(viewport.getBounds().contains(x,y)){timeline.cursor=timeline.at(float(pos.x));int row=pos.y/EditStyle::rowHeight;timeline.selectedTrack=std::min(row,te::getAudioTracks(*session.edit).size());}for(auto& f:files)import(juce::File(f));});}
 void timerCallback()override{syncRows();if(inputProbe)writeInputProbe();if(exportJob.active){try{juce::String result;if(exportJob.poll(result))status.setText(result=="cancelled"?zh("导出已取消；未生成目标文件"):zh("导出完成：")+result,juce::dontSendNotification);else status.setText(zh("后台导出：")+juce::String(int(exportJob.progress()*100))+"%",juce::dontSendNotification);}catch(const std::exception& e){status.setText(zh("导出失败：")+juce::String::fromUTF8(e.what()),juce::dontSendNotification);}}cancelExport.setEnabled(exportJob.active);if(++snapshotTicks<300)return;snapshotTicks=0;auto changed=session.edit->getTimeOfLastChange().toMilliseconds();if(session.edit->hasChangedSinceSaved()&&changed>lastSnapshot){action([this,changed]{session.checkpoint();lastSnapshot=changed;});}}
 void resized()override{
  const int w=getWidth(),h=getHeight(),left=showLeft?leftWidth:0,right=showRight?rightWidth:0;
  controlWidth=w<1400?340:380;
  const int timelineX=left+controlWidth+4,clipX=w-right;
  const int top=EditStyle::topHeight,head=EditStyle::rulerHeight;
  const int bottom=bottomMode?146:EditStyle::statusHeight;
  const int workH=std::max(120,h-top-head-bottom);
  menu.setBounds(0,26,w,20);
  groupDividers.clear();
  // 第一行：走带 | 计数器 | 网格 | 缩放 | 编辑模式 | 工具 | 行高
  const int r1=EditStyle::row1Y,rh=EditStyle::row1H;int x=6;
  for(int i=0;i<5;++i){auto& b=transport[size_t(i)];b.setComponentID("transport-"+juce::String(i));b.setBounds(x+i*36,r1,34,rh);}
  x+=5*36+2;groupDividers.push_back(x-2);x+=4;
  counter.setBounds(x,r1-2,176,32);x+=178;groupDividers.push_back(x-2);x+=2;
  gridSize.setBounds(x,r1,86,rh);snap.setBounds(x+90,r1,62,rh);x+=156;groupDividers.push_back(x-2);x+=2;
  const int zoomW=std::clamp(w-8-1016,52,132);
  zoom.setBounds(x,r1+2,zoomW,rh-4);x+=zoomW+6;groupDividers.push_back(x-2);x+=2;
  for(int i=0;i<4;++i)modes[size_t(i)].setBounds(x+i*56,r1,54,rh);
  x+=4*56+2;groupDividers.push_back(x-2);x+=4;
  for(int i=0;i<4;++i)tools[size_t(i)].setBounds(x+i*50,r1,48,rh);
  x+=4*50+2;groupDividers.push_back(x-2);x+=4;
  rowMinus.setBounds(x,r1,24,rh);rowPlus.setBounds(x+26,r1,24,rh);
  // 第二行：编辑命令 | 采样字段
  const int r2=EditStyle::row2Y,rh2=EditStyle::row2H;const bool narrow=w<1180;
  const int fieldsW=w>=1440?414:(w>=1180?360:318);const int step=fieldsW/3,labelW=narrow?26:48,fieldW=step-labelW-2;
  const int fx=w-fieldsW;int bx=372;const int cmdW=std::clamp((fx-bx-8)/8-2,42,76);const int cmdIds[]={5,6,0,1,2,3,4,13};
  for(int id:cmdIds){auto& b=*buttons[size_t(id)];b.setVisible(true);b.setComponentID("cmd-"+juce::String(id));b.setBounds(bx,r2,cmdW,rh2);bx+=cmdW+2;}
  const char* shortLabels[]={"起点","终点","光标"};const char* fullLabels[]={"起点 · 采样","终点 · 采样","光标 · 采样"};
  int fieldX=fx;
  for(int i=0;i<3;++i){auto* field=i==0?&start:i==1?&end:&cursor;field->setVisible(true);auto& lab=fieldLabels[size_t(i)];lab.setVisible(true);
   lab.setText(zh(narrow?shortLabels[i]:fullLabels[i]),juce::dontSendNotification);lab.setBounds(fieldX,r2+1,labelW,22);
   field->setBounds(fieldX+labelW+2,r2,fieldW,rh2);fieldX+=step;}
  // 主区
  trackViewport.setBounds(left+2,top+head,controlWidth,workH);
  viewport.setBounds(timelineX,top+head,std::max(200,clipX-timelineX-4),workH);
  timeline.setMinHeight(workH-(viewport.getHorizontalScrollBar().isVisible()?viewport.getScrollBarThickness():0));
  ruler.setBounds(timelineX,top,std::max(200,clipX-timelineX-4),head);
  strips.setSize(controlWidth,timeline.getHeight()+(viewport.getHorizontalScrollBar().isVisible()?viewport.getScrollBarThickness():0));
  for(int i=0;i<int(rows.size());++i)rows[size_t(i)]->setBounds(0,i*EditStyle::rowHeight,controlWidth,EditStyle::rowHeight);
  navViewport.setVisible(showLeft);navViewport.setBounds(3,top+28,std::max(0,left-7),std::max(120,workH-120));
  nav.setSize(std::max(100,left-22),nav.getHeight());
  clipViewport.setVisible(showRight);clipViewport.setBounds(clipX+5,top+28,std::max(0,right-10),head+workH-31);
  clipList.setSize(std::max(100,right-26),clipList.getHeight());
  // 底栏
  for(auto* c:std::initializer_list<juce::Component*>{&gain,&fadeIn,&fadeOut,&trackDb,&trackPan,&masterDb,&sendDb,&mute,&solo,&preSend,&outputTrack,&applyMix,&routeButton,&sendButton,&exportDepth,&cancelExport})c->setVisible(false);
  for(int i=3;i<10;++i)fieldLabels[size_t(i)].setVisible(false);
  for(int id:{10,11,12,17})buttons[size_t(id)]->setVisible(false);
  const int by=h-bottom;
  properties.setBounds(4,h-30,84,24);routing.setBounds(90,h-30,64,24);tasks.setBounds(156,h-30,54,24);
  status.setBounds(216,h-31,std::max(60,w-424),26);
  version.setBounds(w-176,h-31,168,26);
  properties.setToggleState(bottomMode==1,juce::dontSendNotification);
  routing.setToggleState(bottomMode==3,juce::dontSendNotification);
  tasks.setToggleState(bottomMode==2,juce::dontSendNotification);
  if(bottomMode==1){
    juce::TextEditor* f[]={&gain,&fadeIn,&fadeOut};const int fw=132;int x2=12;
    for(int i=0;i<3;++i){auto& lab=fieldLabels[size_t(i+3)];lab.setVisible(true);lab.setBounds(x2,by+10,fw,20);f[i]->setVisible(true);f[i]->setBounds(x2,by+32,fw,27);x2+=fw+10;}
    const int ids[]={10,11,12,17};int bx2=x2+10;int bw=std::clamp((w-bx2-12)/4-6,84,140);
    for(int i=0;i<4;++i){auto& b=*buttons[size_t(ids[i])];b.setVisible(true);b.setBounds(bx2+i*(bw+6),by+32,bw,27);}
  }
  if(bottomMode==2){exportDepth.setVisible(true);cancelExport.setVisible(true);exportDepth.setBounds(16,by+34,155,29);cancelExport.setBounds(185,by+34,130,29);}
  if(bottomMode==3){
    juce::TextEditor* f[]={&trackDb,&trackPan,&masterDb,&sendDb};const int fw=104;int x2=12;
    for(int i=0;i<4;++i){auto& lab=fieldLabels[size_t(i+6)];lab.setVisible(true);lab.setBounds(x2,by+8,fw,20);f[i]->setVisible(true);f[i]->setBounds(x2,by+30,fw,26);x2+=fw+8;}
    int bx2=x2+16;int bw=std::clamp((w-bx2-12)/7-6,70,120);
    for(auto* c:std::initializer_list<juce::Component*>{&mute,&solo,&preSend,&outputTrack,&applyMix,&routeButton,&sendButton}){
      const int cw=(c==&outputTrack)?std::min(150,bw+46):bw;
      c->setVisible(true);c->setBounds(bx2,by+30,cw,27);bx2+=cw+6;}
  }
  const int brandH=18,brandW=juce::jmax(30,juce::roundToInt(brandH*1337.0/160.0));
  brandBounds=juce::Rectangle<int>(w-10-brandW,3,brandW,brandH);brandComp.setBounds(brandBounds);
  ruler.scrollX=viewport.getViewPositionX();repaint();
 }

 void paint(juce::Graphics& g)override{
  const int w=getWidth(),h=getHeight(),left=showLeft?leftWidth:0,right=showRight?rightWidth:0;
  const int top=EditStyle::topHeight,head=EditStyle::rulerHeight;
  g.fillAll(EditStyle::bg);
  // 顶区：标题条保持近黑，菜单条下方为工具区，第二行略亮以区分两组；分区用近黑竖线 + 一线高光。
  g.setColour(EditStyle::panel);g.fillRect(0,26,w,top-26);
  g.setColour(EditStyle::panelHi);g.fillRect(0,EditStyle::row2Y-6,w,top-(EditStyle::row2Y-6));
  if(brandImage.isValid())g.drawImageWithin(brandImage,brandBounds.getX(),brandBounds.getY(),brandBounds.getWidth(),brandBounds.getHeight(),juce::RectanglePlacement::centred,true);
  g.setColour(EditStyle::edge);g.drawHorizontalLine(26,0,float(w));g.drawHorizontalLine(top-1,0,float(w));
  for(int x:groupDividers){g.setColour(EditStyle::edge);g.drawVerticalLine(x,EditStyle::row1Y-4,float(top-6));g.setColour(juce::Colours::white.withAlpha(0.05f));g.drawVerticalLine(x+1,EditStyle::row1Y-4,float(top-6));}
  // 计数器 LCD 外框
  {auto box=counter.getBounds().toFloat();g.setColour(EditStyle::edge);g.drawRect(box.expanded(1.0f),1.0f);g.setColour(juce::Colours::white.withAlpha(0.06f));g.drawHorizontalLine(int(box.getY()),float(box.getX()),float(box.getRight()));}
  // 轨道控制列表头：与轨道条同宽（成员 controlWidth），并与条内分区线对齐。
  g.setColour(EditStyle::header);g.fillRect(left+2,top,controlWidth,head);
  g.setColour(EditStyle::edge);g.drawHorizontalLine(top+head-1,float(left),float(left+2+controlWidth));
  g.drawVerticalLine(left+2+138,float(top),float(top+head));g.drawVerticalLine(left+2+216,float(top),float(top+head));
  g.setColour(EditStyle::muted);g.setFont(10);
  g.drawText(zh("轨道"),left+12,top,116,head,juce::Justification::centredLeft);
  g.drawText(zh("输入/输出"),left+144,top,72,head,juce::Justification::centredLeft);
  g.drawText(zh("插入 A–E"),left+222,top,controlWidth-226,head,juce::Justification::centredLeft);
  // 左侧面板标题
  if(showLeft){g.setColour(EditStyle::text);g.setFont(11);g.drawText(zh("轨道"),7,top,left-14,26,juce::Justification::centredLeft);
    const int gy=navViewport.getBottom()+6;g.setColour(EditStyle::header);g.fillRect(3,gy,left-6,22);
    g.setColour(EditStyle::edge);g.drawRect(juce::Rectangle<int>(3,gy,left-6,22),1);
    g.setColour(EditStyle::text);g.drawText(zh("编组"),9,gy,left-16,22,juce::Justification::centredLeft);
    g.setColour(EditStyle::muted);g.drawText(zh("无编组"),13,gy+26,left-22,22,juce::Justification::centredLeft);}
  // 右侧片段列表标题
  if(showRight){g.setColour(EditStyle::text);g.setFont(11);g.drawText(zh("片段"),w-right+8,top,right-16,26,juce::Justification::centredLeft);}
  // 面板分隔
  g.setColour(EditStyle::edge);
  if(showLeft)g.fillRect(left-1,top,3,h-top-EditStyle::statusHeight);
  if(showRight)g.fillRect(w-right-2,top,3,h-top-EditStyle::statusHeight);
  // 底栏
  g.setColour(EditStyle::panel);g.fillRect(0,h-EditStyle::statusHeight,w,EditStyle::statusHeight);
  g.setColour(EditStyle::edge);g.drawHorizontalLine(h-EditStyle::statusHeight,0,float(w));
  g.setColour(EditStyle::muted);g.setFont(10);
  g.drawText(zh("48 kHz · 24 bit · 离线编辑"),w-356,h-EditStyle::statusHeight,172,EditStyle::statusHeight,juce::Justification::centredRight);
  const int by=h-(bottomMode?146:EditStyle::statusHeight);
  if(bottomMode){g.setColour(EditStyle::panel);g.fillRect(0,by,w,146-EditStyle::statusHeight);g.setColour(EditStyle::edge);g.drawHorizontalLine(by,0,float(w));}
  if(bottomMode==2){g.setColour(EditStyle::text);g.drawText(exportJob.active?zh("后台任务正在执行，进度见状态栏"):zh("当前没有运行中的导出任务"),335,by+35,600,27,juce::Justification::centredLeft);}
 }

 void mouseMove(const juce::MouseEvent& e)override{bool divider=(showLeft&&std::abs(e.x-leftWidth)<5)||(showRight&&std::abs(e.x-(getWidth()-rightWidth))<5);setMouseCursor(divider?juce::MouseCursor::LeftRightResizeCursor:juce::MouseCursor::NormalCursor);}
 void mouseDown(const juce::MouseEvent& e)override{dragDivider=showLeft&&std::abs(e.x-leftWidth)<6?1:showRight&&std::abs(e.x-(getWidth()-rightWidth))<6?2:0;}
 void mouseDrag(const juce::MouseEvent& e)override{if(dragDivider==1)leftWidth=std::clamp(e.x,130,260);if(dragDivider==2)rightWidth=std::clamp(getWidth()-e.x,145,320);if(dragDivider)resized();}
};
