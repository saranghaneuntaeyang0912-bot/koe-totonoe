#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
using namespace juce;

class VoiceProcessor final : public AudioProcessor {
    using State = AudioProcessorValueTreeState;
    static String jp(const char* value) { return String::fromUTF8(value); }
    static State::ParameterLayout layout() {
        State::ParameterLayout p;
        p.add(std::make_unique<AudioParameterChoice>(ParameterID{"mode",1}, jp("収録モード"),
            StringArray{jp("自然"), jp("スタジオ"), jp("屋外")}, 0));
        p.add(std::make_unique<AudioParameterChoice>(ParameterID{"profile",1}, jp("声とマイク"),
            StringArray{jp("標準"), jp("近接・低い声"), jp("近接・高い声"), jp("繊細・低い声"), jp("繊細・高い声"), jp("会場収録")}, 0));
        auto knob = [&](const char* id,const char* name,float lo,float hi,float value){
            p.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},jp(name),NormalisableRange<float>{lo,hi,0.1f},value));
        };
        knob("noise","雑音を抑える (%)",0,100,45);
        knob("level","声の強弱を整える (%)",0,100,40);
        knob("trim","出力 (dB)",-18,18,0);
        auto toggle = [&](const char* id,const char* name){
            p.add(std::make_unique<AudioParameterBool>(ParameterID{id,1},jp(name),false));
        };
        toggle("gate","発話の間を静かに"); toggle("center","対談を中央に"); toggle("dry","原音を聴く");
        return p;
    }
    State state{*this,nullptr,"VoiceState",layout()};
    float previous[2]{}, highpass[2]{}, power[2]{};
    float level=0, gain=1, mix=1, center=0, attack=0, release=0, smooth=0;
    double rate=48000;
    float param(const char* id) const { return state.getRawParameterValue(id)->load(); }
public:
    VoiceProcessor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){}
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        auto c=b.getMainInputChannelSet();
        return c==b.getMainOutputChannelSet() && (c==AudioChannelSet::mono() || c==AudioChannelSet::stereo());
    }
    void prepareToPlay(double sr,int) override {
        rate=sr; attack=float(1-std::exp(-1/(sr*.004))); release=float(1-std::exp(-1/(sr*.14)));
        smooth=float(1-std::exp(-1/(sr*.012)));
        for(int c=0;c<2;++c) previous[c]=highpass[c]=power[c]=0;
        gain=1; level=0; mix=1-param("dry"); center=param("center");
    }
    void processBlock(AudioBuffer<float>& b,MidiBuffer&) override {
        ScopedNoDenormals noDenormals;
        const int channels=b.getNumChannels(), mode=int(param("mode")), profile=int(param("profile"));
        const float cutoff[]={60,95,65,82,58,125};
        const float pole=float(std::exp(-2*MathConstants<double>::pi*(cutoff[profile]+mode*22)/rate));
        const float noise=param("noise")*.01f, comp=param("level")*.01f;
        const float threshold=.006f+.006f*mode+((profile>=3)?.003f:0.f);
        const float depth=jmin(.98f,noise*.80f+param("gate")*.32f);
        const float makeup=Decibels::decibelsToGain(param("trim")+comp*5);
        const float wet=1-param("dry"), mono=param("center");
        for(int i=0;i<b.getNumSamples();++i){
            float dry[2]{}, sample[2]{}, peak=0;
            for(int c=0;c<channels;++c){
                dry[c]=b.getSample(c,i);
                sample[c]=highpass[c]=pole*(highpass[c]+dry[c]-previous[c]);
                previous[c]=dry[c]; peak=jmax(peak,std::abs(sample[c]));
                power[c]+=release*(sample[c]*sample[c]-power[c]);
            }
            level+=(peak>level?attack:release)*(peak-level);
            float expansion=1-depth*(1-jlimit(0.f,1.f,level/threshold));
            float compression=std::pow(jmax(1.f,level/.14f),-.72f*comp);
            gain+=smooth*(expansion*compression*makeup-gain);
            mix+=smooth*(wet-mix); center+=smooth*(mono-center);
            float weight=(power[0]+1.e-10f)/(power[0]+power[1]+2.e-10f);
            float mid=sample[0]*weight+sample[1]*(1-weight);
            for(int c=0;c<channels;++c){
                float processed=(channels==2?sample[c]+center*(mid-sample[c]):sample[c])*gain;
                processed=jlimit(-.89125f,.89125f,processed);
                b.setSample(c,i,dry[c]+mix*(processed-dry[c]));
            }
        }
    }
    void getStateInformation(MemoryBlock& data) override { if(auto xml=state.copyState().createXml()) copyXmlToBinary(*xml,data); }
    void setStateInformation(const void* data,int size) override { if(auto xml=getXmlFromBinary(data,size); xml && xml->hasTagName("VoiceState")) state.replaceState(ValueTree::fromXml(*xml)); }
    AudioProcessorEditor* createEditor() override { return new GenericAudioProcessorEditor(*this); }
    bool hasEditor() const override { return true; }
    const String getName() const override { return "Koe Totonoe"; }
    void releaseResources() override {}
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int,const String&) override {}
};
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new VoiceProcessor; }
