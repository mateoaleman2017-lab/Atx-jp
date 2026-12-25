#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "BinaryData.h"
#include "Presets.h"
using namespace juce;

static const float lfHz[]={40,50,100,150,200,300}, mfHz[]={400,800,1500,3000,5000},
  hfHz[]={2500,5000,7000,10000,12500,15000,20000}, gHz[]={31,63,125,250,500,1000,2000,4000,8000,16000};
// Parameter order: EQ A 0-9, EQ B 10-19, 560 20-30, comp1 31-40, comp2 41-50
enum { GEQ=20, C1=31, C2=41, NUM=51 };
enum { LG,MG,HG,LF,MF,HF,FLTR,LSH,HSH,EQIN };
enum { CIN,COUT,COMP,WARM,BUSS,GP,SPANK,TRK,LINK,PWR };

static String pid(int i){ return "p"+String(i); }
static AudioProcessorValueTreeState::ParameterLayout layout(){
  AudioProcessorValueTreeState::ParameterLayout l;
  auto add=[&](int i,String n,float lo,float hi,float step,float def){
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{pid(i),1},n,NormalisableRange<float>(lo,hi,step),def)); };
  for(int e=0;e<2;++e){ const char* n[]={"LF Gain","MF Gain","HF Gain","LF Freq","MF Freq","HF Freq","FLTR","LF Shelf","HF Shelf","IN"};
    const float hi[]={12,12,12,5,4,6,1,1,1,1}, def[]={0,0,0,2,2,3,0,1,1,1};
    for(int k=0;k<10;++k) add(e*10+k,String(e?"EQ B ":"EQ A ")+n[k],k<3?-12.f:0.f,hi[k],k<3?0.5f:1.f,def[k]); }
  for(int b=0;b<10;++b) add(GEQ+b,"560 "+String((int)gHz[b])+" Hz",-12,12,0.5f,0);
  add(GEQ+10,"560 IN",0,1,1,1);
  for(int c=0;c<2;++c){ const char* n[]={"Input","Output","Comp","Warmth","Buss","GP","Spank","Tracking","Link","Power"};
    const float lo[]={-24,-24,0,0,0,0,0,0,0,0}, hi[]={24,24,10,7,1,1,1,1,1,1}, def[]={0,0,0,0,1,0,0,0,1,1};
    for(int k=0;k<10;++k) add((c?C2:C1)+k,String(c?"Fatso Jr ":"ATX Comp ")+n[k],lo[k],hi[k],k<3?0.1f:1.f,def[k]); }
  return l;
}

struct Proc : AudioProcessor {
  AudioProcessorValueTreeState state{*this,nullptr,"ATXJP",layout()};
  std::atomic<float>* raw[NUM]; float cur[NUM]{}, env[2][2]{};
  dsp::IIR::Filter<float> flt[20][2];   // 0-4 EQ A, 5-9 EQ B, 10-19 graphic
  std::atomic<float> gr[2]{}, level[2]{}; int program=0; double sr=44100;
  Proc():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo()).withOutput("Out",AudioChannelSet::stereo())){
    for(int i=0;i<NUM;++i) raw[i]=state.getRawParameterValue(pid(i));
    for(auto& f:flt){ f[0].coefficients=new dsp::IIR::Coefficients<float>(1,0,0,1,0,0); f[1].coefficients=f[0].coefficients; }
  }
  bool isBusesLayoutSupported(const BusesLayout& b) const override {
    return b.getMainInputChannelSet()==AudioChannelSet::stereo() && b.getMainOutputChannelSet()==AudioChannelSet::stereo(); }
  void prepareToPlay(double s,int) override { sr=s; for(int i=0;i<NUM;++i) cur[i]=*raw[i];
    for(auto& f:flt) for(auto& c:f) c.reset(); zeromem(env,sizeof(env)); }
  void releaseResources() override {}
  void coefs(){
    using A=dsp::IIR::ArrayCoefficients<float>;
    auto G=[](float db){ return Decibels::decibelsToGain(db); };
    for(int e=0;e<2;++e){ float* p=cur+e*10; int o=e*5;
      float fl=lfHz[(int)*raw[e*10+LF]], fm=mfHz[(int)*raw[e*10+MF]], fh=hfHz[(int)*raw[e*10+HF]];
      *flt[o][0].coefficients = *raw[e*10+LSH]>0.5f ? A::makeLowShelf(sr,fl,0.7f,G(p[LG])) : A::makePeakFilter(sr,fl,0.9f,G(p[LG]));
      *flt[o+1][0].coefficients = A::makePeakFilter(sr,fm,1.0f,G(p[MG]));
      *flt[o+2][0].coefficients = *raw[e*10+HSH]>0.5f ? A::makeHighShelf(sr,fh,0.7f,G(p[HG])) : A::makePeakFilter(sr,fh,0.9f,G(p[HG]));
      *flt[o+3][0].coefficients = A::makeHighPass(sr,50.0f);
      *flt[o+4][0].coefficients = A::makeLowPass(sr,15000.0f);
    }
    for(int b=0;b<10;++b) *flt[10+b][0].coefficients = A::makePeakFilter(sr,gHz[b],1.4f,G(cur[GEQ+b]));
  }
  void compress(int n,float& L,float& R){
    int base=n?C2:C1; const float* p=cur+base; auto on=[&](int k){ return *raw[base+k]>0.5f; };
    float ratio=1.f, att=10, rel=200;
    if(on(BUSS)){ratio=2;att=30;rel=300;} if(on(GP)){ratio=3;att=10;rel=180;}
    if(on(TRK)){ratio=4;att=2;rel=100;}   if(on(SPANK)){ratio=10;att=25;rel=55;}
    float in=Decibels::decibelsToGain(p[CIN]), x[2]={L*in,R*in}, y[2], most=0;
    float aa=std::exp(-1.f/(float)(att*0.001*sr)), ar=std::exp(-1.f/(float)(rel*0.001*sr));
    for(int c=0;c<2;++c){
      float det=on(LINK)?jmax(std::abs(x[0]),std::abs(x[1])):std::abs(x[c]);
      float over=Decibels::gainToDecibels(det)+p[COMP]*3.0f+6.0f*(1.f-jmin(1.f,p[COMP]));
      float knee=6, t = over<=-knee/2?0.f : over>=knee/2?over : square(over+knee/2)/(2*knee);
      float target=t*(1.f-1.f/ratio)*jmin(1.f,p[COMP]);
      float& e=env[n][c]; e=target+(target>e?aa:ar)*(e-target);
      float v=x[c]*Decibels::decibelsToGain(-e+p[COMP]*(on(SPANK)?1.2f:0.8f));
      float d=1.f+p[WARM]*0.35f, sat=(std::tanh(d*v+0.15f)-std::tanh(0.15f))/d, mix=jmin(1.f,p[WARM]);
      y[c]=(v+mix*(sat-v))*Decibels::decibelsToGain(p[COUT]); most=jmax(most,e);
    }
    L+=p[PWR]*(y[0]-L); R+=p[PWR]*(y[1]-R);
    gr[n]=jmax(gr[n].load()*0.999f,most*p[PWR]);
    level[n]=jmax(level[n].load()*0.9995f,std::abs(L),std::abs(R));
  }
  void processBlock(AudioBuffer<float>& buf,MidiBuffer&) override {
    ScopedNoDenormals nd; float* d[2]={buf.getWritePointer(0),buf.getWritePointer(1)};
    for(int s=0;s<buf.getNumSamples();++s){
      if(s%32==0){ for(int i=0;i<NUM;++i) cur[i]+=0.15f*(*raw[i]-cur[i]); coefs(); }
      float x[2]={d[0][s],d[1][s]};
      for(int c=0;c<2;++c){
        for(int e=0;e<2;++e){ int o=e*5; float v=x[c];
          for(int k=0;k<3;++k) v=flt[o+k][c].processSample(v);
          float f=flt[o+4][c].processSample(flt[o+3][c].processSample(v));
          v+=cur[e*10+FLTR]*(f-v); x[c]+=cur[e*10+EQIN]*(v-x[c]); }
        float v=x[c]; for(int b=10;b<20;++b) v=flt[b][c].processSample(v);
        x[c]+=cur[GEQ+10]*(v-x[c]);
      }
      compress(0,x[0],x[1]); compress(1,x[0],x[1]);
      d[0][s]=x[0]; d[1][s]=x[1];
    }
  }
  void set(int i,float v){ auto* p=state.getParameter(pid(i)); p->setValueNotifyingHost(p->convertTo0to1(v)); }
  void load(int n){
    program=n; auto& q=presets[n];
    for(int i=0;i<NUM;++i){ auto* p=state.getParameter(pid(i)); p->setValueNotifyingHost(p->getDefaultValue()); }
    set(LG,(float)q.l); set(MG,(float)q.m); set(HG,(float)q.h);
    for(int k=0;k<3;++k) set(LF+k,(float)(q.f[k]-'0'));
    for(int b=0;b<10;++b) set(GEQ+b,(float)(q.g[b]-'m'));
    for(int c=0;c<2;++c){ int b=c?C2:C1, amt=c?q.c2:q.c1, mode=c?q.s2:q.s1;
      set(b+COMP,(float)amt); set(b+WARM,(float)(c?q.w2:q.w1)); set(b+COUT,-0.3f*amt);
      for(int k=0;k<4;++k) set(b+BUSS+k,k==mode?1.f:0.f); }
  }
  int getNumPrograms() override { return 50; }
  int getCurrentProgram() override { return program; }
  void setCurrentProgram(int i) override { if(i!=program && isPositiveAndBelow(i,50)) load(i); }
  const String getProgramName(int i) override { return presets[jlimit(0,49,i)].name; }
  void changeProgramName(int,const String&) override {}
  void getStateInformation(MemoryBlock& m) override { auto t=state.copyState(); t.setProperty("program",program,nullptr);
    if(auto x=t.createXml()) copyXmlToBinary(*x,m); }
  void setStateInformation(const void* data,int size) override { if(auto x=getXmlFromBinary(data,size)){
    auto t=ValueTree::fromXml(*x); program=t.getProperty("program",0); state.replaceState(t); } }
  const String getName() const override { return "ATX JP LUNCHBOX PRO"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 0; }
  bool hasEditor() const override { return true; }
  AudioProcessorEditor* createEditor() override;
};

static void led(Graphics& g,Point<float> c,Colour col,bool on){
  if(on){ g.setColour(col.withAlpha(0.35f)); g.fillEllipse(Rectangle<float>(24,24).withCentre(c)); }
  g.setColour(on?col:col.darker(2.2f)); g.fillEllipse(Rectangle<float>(15,15).withCentre(c)); }

struct Look : LookAndFeel_V4 {
  void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float a0,float a1,Slider& s) override {
    auto r=Rectangle<int>(x,y,w,h).toFloat().reduced(3); auto c=r.getCentre(); float rad=r.getWidth()/2, a=a0+pos*(a1-a0);
    bool gold=s.getName()=="gold", ring=s.getName()=="ring";
    g.setGradientFill(ColourGradient(ring?Colour(0xff35a8ff):Colour(0xfff2eee4),r.getTopLeft(),ring?Colour(0xff06356b):Colour(0xff77736c),r.getBottomRight(),false));
    g.fillEllipse(r); g.setColour(gold?Colour(0xffd6a62c):Colours::black); g.drawEllipse(r,gold?5.f:2.f);
    g.setColour(ring?Colours::white:Colour(0xff0b2440));
    g.drawLine(Line<float>(c.getPointOnCircumference(rad*(ring?0.68f:0.3f),a),c.getPointOnCircumference(rad*0.95f,a)),5);
  }
  int getSliderThumbRadius(Slider&) override { return 15; }
  void drawLinearSlider(Graphics& g,int,int y,int,int h,float pos,float,float,Slider::SliderStyle,Slider& s) override {
    float cy=y+h*0.5f; g.setColour(Colour(0xff08090b)); g.fillRoundedRectangle(0,cy-11,(float)s.getWidth(),22,9);
    g.setColour(Colours::grey); g.fillRect(85.f,cy-14,2.f,28.f);
    g.setColour(std::abs(s.getValue())>0.1?Colour(0xff35a8ff):Colour(0xffe8e2d4)); g.fillRoundedRectangle(pos-15,cy-9,30,18,7);
  }
};

struct Knob : Slider { Knob():Slider(RotaryHorizontalVerticalDrag,NoTextBox){}
  bool hitTest(int x,int y) override { return Point<int>(x,y).getDistanceFrom(getLocalBounds().getCentre())<=getWidth()/2; } };

struct Toggle : Button {
  int style; Colour col;   // 0 LED, 1 cap, 2 power rocker
  Toggle(int st,Colour c):Button({}),style(st),col(c){ setClickingTogglesState(true); }
  void paintButton(Graphics& g,bool,bool) override {
    auto r=getLocalBounds().toFloat(); bool on=getToggleState();
    if(style==0) led(g,{r.getRight()-12,r.getCentreY()},col,on);
    else if(style==1){ g.setColour(Colour(0xffe8e2d4)); g.fillRoundedRectangle(r.reduced(2),r.getWidth()*0.4f);
      led(g,r.getCentre(),col,on); }
    else { g.setColour(Colour(0xff15161a)); g.fillRoundedRectangle(r,6); g.setColour(Colour(0xff3a3d44));
      g.fillRect(r.reduced(10).withTrimmedBottom(on?35.f:0.f).withTrimmedTop(on?0.f:35.f));
      led(g,{r.getCentreX(),on?r.getY()+20:r.getBottom()-20},col,on); }
  }
};

struct Rack : Component, ListBoxModel, Timer {
  Proc& p; Look look; Image bg=ImageCache::getFromMemory(BinaryData::rack_png,BinaryData::rack_pngSize);
  OwnedArray<Slider> sliders; OwnedArray<Button> buttons;
  OwnedArray<AudioProcessorValueTreeState::SliderAttachment> sa; OwnedArray<AudioProcessorValueTreeState::ButtonAttachment> ba;
  ListBox list{{},this}; TextButton prev{"<"}, next{">"}, warm[2]{TextButton("WARMTH"),TextButton("WARMTH")}; int shown=-1;

  Slider* slider(int i,Slider* s,Rectangle<int> b,const String& kind={}){
    sliders.add(s); s->setName(kind); s->setBounds(b); addAndMakeVisible(s);
    sa.add(new AudioProcessorValueTreeState::SliderAttachment(p.state,pid(i),*s));
    s->setPopupDisplayEnabled(true,true,this); return s; }
  void toggle(int i,int style,Colour c,Rectangle<int> b){
    auto* t=buttons.add(new Toggle(style,c)); t->setBounds(b); addAndMakeVisible(t);
    ba.add(new AudioProcessorValueTreeState::ButtonAttachment(p.state,pid(i),*t)); }

  Rack(Proc& pr):p(pr){
    setLookAndFeel(&look); setSize(1536,1024);
    const float* tables[]={lfHz,mfHz,hfHz}; const int ys[]={431,283,128};
    for(int e=0;e<2;++e){ int x=e?462:205, o=e*10, dx=e?255:0;
      for(int k=0;k<3;++k){
        auto* f=slider(o+LF+k,new Knob,{x-52,ys[k]-52,104,104},"ring");
        auto* t=tables[k]; f->textFromValueFunction=[t](double v){ return String(t[(int)v])+" Hz"; };
        auto* gn=slider(o+LG+k,new Knob,{x-34,ys[k]-34,68,68}); gn->textFromValueFunction=[](double v){ return String(v,1)+" dB"; };
      }
      toggle(o+FLTR,0,Colours::red,{135+dx,516,150,30});
      toggle(o+LSH,1,Colours::deepskyblue,{130+dx,560,34,34});
      toggle(o+HSH,1,Colours::deepskyblue,{196+dx,560,34,34});
      toggle(o+EQIN,1,Colours::red,{259+dx,560,34,34});
    }
    for(int b=0;b<10;++b){ const int gy[]={542,496,449,401,354,305,256,207,157,107};
      slider(GEQ+b,new Slider(Slider::LinearHorizontal,Slider::NoTextBox),{657,gy[b]-15,170,30}); }
    toggle(GEQ+10,1,Colours::red,{695,563,34,34});
    for(int c=0;c<2;++c){ int b=c?C2:C1, dy=c*183;
      slider(b+CIN,new Knob,{183,672+dy,104,104},"gold");
      slider(b+COUT,new Knob,{1136,672+dy,104,104},"gold");
      slider(b+COMP,new Knob,{356,722+dy,56,56},"gold");
      toggle(b+BUSS,0,Colours::lime,{445,672+dy,84,22});
      toggle(b+GP,0,Colours::lime,{445,697+dy,84,22});
      toggle(b+SPANK,0,Colours::red,{445,725+dy,84,22});
      toggle(b+TRK,0,Colours::lime,{540,691+dy,134,22});
      toggle(b+LINK,0,Colours::lime,{855,735+dy,91,22});
      toggle(b+PWR,2,Colours::lime,{1300,678+dy,62,96});
      warm[c].setBounds(680,731+dy,80,40); addAndMakeVisible(warm[c]);
      warm[c].onClick=[this,b]{ p.set(b+WARM,(float)(((int)*p.raw[b+WARM]+1)%8)); };
    }
    list.setBounds(893,101,328,468); list.setRowHeight(30); list.setColour(ListBox::backgroundColourId,Colour(0xff04101f)); addAndMakeVisible(list);
    prev.setBounds(1250,534,36,36); next.setBounds(1418,534,36,36); addAndMakeVisible(prev); addAndMakeVisible(next);
    prev.onClick=[this]{ p.load((p.program+49)%50); }; next.onClick=[this]{ p.load((p.program+1)%50); };
    startTimerHz(30);
  }
  ~Rack() override { setLookAndFeel(nullptr); }
  int getNumRows() override { return 50; }
  void paintListBoxItem(int i,Graphics& g,int w,int h,bool) override {
    if(i==p.program) g.fillAll(Colour(0xff35b4ff));
    g.setColour(i==p.program?Colours::black:Colour(0xff4cc3ff)); g.setFont(FontOptions(22.f,Font::bold));
    g.drawText(String(i+1).paddedLeft('0',2)+".  "+presets[i].name,10,0,w-10,h,Justification::centredLeft); }
  void listBoxItemClicked(int i,const MouseEvent&) override { p.load(i); }
  void timerCallback() override { if(shown!=p.program){ shown=p.program; list.scrollToEnsureRowIsOnscreen(shown); list.repaint(); } repaint(); }
  void paint(Graphics& g) override {
    g.drawImage(bg,getLocalBounds().toFloat());
    auto plate=[&](Rectangle<int> r,const String& t,Colour c){ g.setColour(Colour(0xff111216)); g.fillRect(r);
      g.setColour(c); g.setFont(FontOptions(24.f,Font::bold)); g.drawFittedText(t,r,Justification::centred,2); };
    for(int x:{112,362,615}) plate({x,10,56,46},"JP",Colour(0xff35b4ff));
    for(int c=0;c<2;++c){ int b=c?C2:C1; float dy=c*183.f; bool on=*p.raw[b+PWR]>0.5f;
      plate({52,716+c*183,86,42},"ATX",Colour(0xffe0b23c));
      plate({1372,682+c*183,132,74},c?"FATSO JR":"COMPRESSOR ATX JP",Colour(0xffe0b23c));
      const float gx[]={831,879,925,977};
      for(int i=0;i<4;++i) led(g,{gx[i],664+dy},Colours::lime,p.gr[c]>1.f+i*3);
      int w=(int)*p.raw[b+WARM];
      led(g,{705,686+dy},Colours::yellow,w>0); led(g,{761,686+dy},Colours::orange,w>3);
      g.setColour(Colours::white); g.setFont(FontOptions(17.f));
      g.drawText(String(w),770,740+(int)dy,30,22,Justification::centred);
      g.drawText("COMP",354,778+(int)dy,60,18,Justification::centred);
      led(g,{934,696+dy},Colours::lime,on && p.level[c]>0.89f);
      led(g,{934,721+dy},Colours::yellow,on && p.level[c]>0.126f);   // 0 VU = -18 dBFS
      led(g,{934,771+dy},Colours::red,p.gr[c]>0.5f);
    }
  }
};

struct Editor : AudioProcessorEditor {
  Rack rack;
  Editor(Proc& p):AudioProcessorEditor(p),rack(p){ addAndMakeVisible(rack); setResizable(true,true);
    setResizeLimits(768,512,1536,1024); getConstrainer()->setFixedAspectRatio(1.5); setSize(960,640); }
  void resized() override { rack.setTransform(AffineTransform::scale(getWidth()/1536.0f)); }
};
AudioProcessorEditor* Proc::createEditor(){ return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new Proc(); }
