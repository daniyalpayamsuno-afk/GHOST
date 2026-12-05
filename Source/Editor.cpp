#include "Plugin.h"
#include <BinaryData.h>
namespace {
using namespace juce;
using R=Rectangle<float>;
Image art(const char* key){int n=0;auto data=BinaryData::getNamedResource(key,n);return data?ImageCache::getFromMemory(data,n):Image();}
void put(Graphics& g,const Image& img,R r){g.setColour(Colours::white);g.drawImage(img,r,RectanglePlacement::stretchToFit);}
void label(Graphics& g,String text,R box,float height,float tracking=.05f){
 Font f{FontOptions(height)};f.setExtraKerningFactor(tracking);g.setFont(f);g.setColour(Colour(0xffdadcde));g.drawText(text,box,Justification::centred,false);
}
struct Dial final:Slider{
 Image cap,socket,pointer;
 void prepare(bool big){cap=art(big?"primarycap_png":"secondarycap_png");socket=art(big?"primarysocket_png":"secondarysocket_png");pointer=art(big?"primarypointer_png":"secondarypointer_png");}
 void paint(Graphics& g)override{
  auto bounds=getLocalBounds().toFloat();auto centre=bounds.getCentre();float size=bounds.getWidth()/(bounds.getWidth()>200?1.20f:1.26f);
  auto face=R(size,size).withCentre(centre);float radius=bounds.getWidth()*.48f;
  const float pi=MathConstants<float>::pi,start=-140*pi/180,end=140*pi/180;
  float angle=start+(end-start)*float(valueToProportionOfLength(getValue()));
  auto arc=[&](float a,Colour c){Path path;path.addCentredArc(centre.x,centre.y,radius,radius,0,start,a,true);g.setColour(c);g.strokePath(path,PathStrokeType(size>200?9.f:4.f));};
  arc(end,Colour(0xff3a3b3d));arc(angle,isMouseOverOrDragging()?Colours::white:Colour(0xffd5d6d8));
  put(g,socket,face.expanded(size*.02f));put(g,cap,face);
  {Graphics::ScopedSaveState keep(g);g.addTransform(AffineTransform::rotation(angle,centre.x,centre.y));put(g,pointer,face);}
  if(hasKeyboardFocus(false)){g.setColour(Colours::lightgrey);g.drawRoundedRectangle(bounds.reduced(2),8,2);}
 }
};
class Key final:public Button{
public:
 Key():Button("key"){}
 Image off,on;
 void paintButton(Graphics& g,bool hover,bool pressed)override{
  put(g,getToggleState()&&on.isValid()?on:off,getLocalBounds().toFloat());
  if(hover||pressed||hasKeyboardFocus(false)){g.setColour(Colours::white.withAlpha(pressed?.22f:.11f));g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(2),8);}
 }
};
class Panel final:public Component,private Timer{
 Ghost& p;Image background=art("panelclean_png"),mist=art("mist_png");
 std::array<Dial,8> knob;
 std::array<std::unique_ptr<Ghost::AP::SliderAttachment>,8> link;
 Key freeze,bypass,previous,next,preset,save;
 std::unique_ptr<Ghost::AP::ButtonAttachment> freezeLink,bypassLink;
 const int xs[8]={291,703,945,1180,1414,703,945,1414},ys[8]={490,549,549,549,549,789,789,789};
 const char* names[8]={"Ghost Density","Trail Length","Spectral Spread","Blur","Tone","Pitch Drift","Motion","Mix"};
 std::array<std::array<float,96>,4> trails{};int frames=0;
 static File userFile(){return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("D.A Production/Ghost/Absence.preset");}
 void timerCallback()override{
  if(++frames%3==0&&!freeze.getToggleState()){for(int j=3;j>0;--j)trails[j]=trails[j-1];for(int i=0;i<96;i++)trails[0][i]=p.residual[i].load();}
  repaint();
 }
 void trace(Graphics& g,const std::array<float,96>& values,int age,Colour colour){
  Path path;for(int i=0;i<96;i++){float db=Decibels::gainToDecibels(values[i]/160.f,-80.f);
   float x=593.f+923.f*i/95.f,y=393.f-207.f*jlimit(0.f,1.f,(db+80)/80.f)*std::pow(.87f,float(age));
   if(i==0)path.startNewSubPath(x,y);else path.lineTo(x,y);}
  g.setColour(colour);g.strokePath(path,PathStrokeType(age==0?1.6f:1.1f));
 }
 void key(Key& b,const String& title,const char* image,Rectangle<int> r){
  b.setName(title);b.setTitle(title);b.off=art(image);addAndMakeVisible(b);b.setBounds(r);
 }
public:
 explicit Panel(Ghost& g):p(g){
  setSize(1536,960);
  for(int i=0;i<8;i++){auto& k=knob[i];k.setName(names[i]);k.setTitle(names[i]);k.prepare(i==0);
   k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);k.setTextBoxStyle(Slider::NoTextBox,false,0,0);
   k.setWantsKeyboardFocus(true);addAndMakeVisible(k);int w=i==0?470:130;k.setBounds(xs[i]-w/2,ys[i]-w/2,w,w);
   link[i]=std::make_unique<Ghost::AP::SliderAttachment>(p.state,Ghost::ids[i],k);k.setDoubleClickReturnValue(true,factory[1].values[i]);}
  key(freeze,"Freeze","freezeoff_png",{1115,765,129,46});freeze.on=art("freezeon_png");freeze.setClickingTogglesState(true);
  key(bypass,"Bypass","bypassoff_png",{1358,32,147,46});bypass.on=art("bypasson_png");bypass.setClickingTogglesState(true);
  freezeLink=std::make_unique<Ghost::AP::ButtonAttachment>(p.state,"freeze",freeze);
  bypassLink=std::make_unique<Ghost::AP::ButtonAttachment>(p.state,"bypass",bypass);
  key(previous,"Previous preset","previous_png",{748,32,59,45});key(next,"Next preset","next_png",{1145,32,59,45});
  key(preset,"Preset menu","preset_png",{824,32,306,45});key(save,"Save user settings","save_png",{1222,32,115,45});
  previous.onClick=[this]{p.setCurrentProgram((p.getCurrentProgram()+5)%6);};next.onClick=[this]{p.setCurrentProgram((p.getCurrentProgram()+1)%6);};
  preset.onClick=[this]{PopupMenu menu;for(int i=0;i<6;i++)menu.addItem(i+1,factory[i].name,true,i==p.getCurrentProgram());
   menu.addSeparator();menu.addItem(7,"Recall saved settings",userFile().existsAsFile());
   menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&preset),[safe=Component::SafePointer<Panel>(this)](int id){
    if(!safe)return;if(id>=1&&id<=6)safe->p.setCurrentProgram(id-1);
    if(id==7){MemoryBlock b;if(userFile().loadFileAsData(b))safe->p.setStateInformation(b.getData(),int(b.getSize()));}
   });};
  save.onClick=[this]{MemoryBlock b;p.getStateInformation(b);auto f=userFile();
   if(f.getParentDirectory().createDirectory().failed()||!f.replaceWithData(b.getData(),b.getSize()))AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"GHOST","Could not save your preset.");};
  for(auto& row:trails)for(int i=0;i<96;i++)row[i]=p.residual[i].load();
  startTimerHz(30);
 }
 void paint(Graphics& g)override{
  put(g,background,{0,0,1536,960});put(g,mist,{16,635,548,247});
  for(int i=0;i<8;i++){float x=float(xs[i]),y=float(ys[i]);
   label(g,String(names[i]).toUpperCase(),{x-(i==0?230.f:110.f),(i==0?216.f:y-86)-18,i==0?460.f:220.f,36},i==0?28.f:19.f,.13f);
   float v=p.raw[i]->load();String value=String(v,std::abs(v-std::round(v))>.04f?1:0)+(i==1?" s":i==5?" cents":"%");
   label(g,value,{x-120,(i==0?739.f:y+82)-30,240,60},i==0?46.f:25.f);}
  label(g,"FREEZE",{1095,687,170,34},19,.13f);
  std::array<float,96> src{},wet{};for(int k=0;k<96;k++){src[k]=p.source[k].load();wet[k]=p.residual[k].load();}
  for(int i=3;i>=0;i--)trace(g,trails[i],i+2,Colours::grey.withAlpha(.18f+.08f*(3-i)));
  trace(g,wet,1,Colour(0xff77797a));trace(g,src,0,Colour(0xffdedfe0));
 }
 void paintOverChildren(Graphics& g)override{label(g,factory[p.getCurrentProgram()].name,{824,32,306,45},18,.12f);}
};
class Editor final:public AudioProcessorEditor{
 Panel panel;
public:
 explicit Editor(Ghost& p):AudioProcessorEditor(p),panel(p){addAndMakeVisible(panel);setResizable(true,true);setResizeLimits(640,400,1600,1000);getConstrainer()->setFixedAspectRatio(1.6);setSize(960,600);}
 void resized()override{panel.setTransform(AffineTransform::scale(getWidth()/1536.f,getHeight()/960.f));}
};
}
juce::AudioProcessorEditor* Ghost::createEditor(){return new Editor(*this);}
