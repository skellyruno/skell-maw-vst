#include "MawProcessorBase.h"
#include <chrono>
#include <iostream>
#include <cstring>
juce::AudioProcessor* baseFactory(); juce::AudioProcessor* optFactory();
using Clock=std::chrono::steady_clock;
int main(){
  for(double sr: {44100.,48000.,96000.,192000.}) for(int ch:{1,2}) {
    std::unique_ptr<juce::AudioProcessor> a(baseFactory()), b(optFactory());
    auto* x=dynamic_cast<MawProcessorBase*>(a.get());auto* y=dynamic_cast<MawProcessorBase*>(b.get());
    for(auto* p:{x,y}){p->set("amount",0.8f);p->prepareToPlay(sr,257);}
    juce::MidiBuffer m;double ta=0,tb=0;float delta=0;size_t total=0;int index=0;
    for(int j=0;j<2000;++j){int n= (j%3==0?17:j%3==1?257:512);juce::AudioBuffer<float> u(ch,n),v(ch,n);
       if(j%93==0)for(auto* p:{x,y}){p->set("freq",1000.f+float((j*153)%11001));p->set("drive",float(j%25));p->set("mix",float(j%9)/8.f);p->set("output",float(j%25)-12.f);}
       for(int c=0;c<ch;++c)for(int i=0;i<n;++i){float s=0.2f*std::sin(float(index+i)*0.13f+float(c)*0.57f)+0.11f*std::sin(float(index+i)*0.813f);u.d[c][i]=v.d[c][i]=s;}
       auto t=Clock::now(); x->processBlock(u,m);auto t2=Clock::now(); y->processBlock(v,m); auto t3=Clock::now();
       ta+=std::chrono::duration<double>(t2-t).count();tb+=std::chrono::duration<double>(t3-t2).count();
       for(int c=0;c<ch;++c)for(int i=0;i<n;++i){if(!std::isfinite(u.d[c][i])||!std::isfinite(v.d[c][i]))return 2;delta=std::max(delta,std::abs(u.d[c][i]-v.d[c][i])); if(std::memcmp(&u.d[c][i],&v.d[c][i],sizeof(float)))return 3;}
       total+=n*ch;index+=n;
    }std::cout<<sr<<" Hz "<<ch<<" ch "<<total<<" samples delta="<<delta<<" baseline_ms="<<ta*1000<<" candidate_ms="<<tb*1000<<"\n";
  }
}
