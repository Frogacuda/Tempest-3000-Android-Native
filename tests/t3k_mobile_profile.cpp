#include "../src/android/performance_report.h"
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <filesystem>
using namespace tempest_native;
static void need(bool ok,const char* why){if(!ok){std::fprintf(stderr,"live profile: %s\n",why);std::exit(1);}}
int main(int argc,char** argv){
    need(argc==2,"output directory argument");std::filesystem::path folder=argv[1];std::filesystem::create_directories(folder);
    profiling::LiveCapture capture;need(!capture.recording()&&!profiling::enabled(),"capture disabled by default");
    capture.start("# Test device\n");need(capture.recording()&&profiling::enabled()&&!profiling::detailed(),"light capture without detailed counters");
    for(unsigned i=0;i<=profiling::LiveCapture::capacity+5;++i){profiling::LiveCapture::Sample s;s.frame=i;s.caller=0x8001E66E;s.costs.ns[profiling::audio]=1234000;capture.append(s,1000+uint64_t(i)*8333333);}
    need(capture.size()==profiling::LiveCapture::capacity,"bounded capture ring");capture.stop();auto text=capture.report();
    need(!profiling::enabled()&&text.find("\n6,2147608174,")!=std::string::npos&&text.find("\n8197,2147608174,")!=std::string::npos,"chronological recent updates exported after wrap");
    size_t before=capture.size();capture.append({},999999999999);need(capture.size()==before,"stopped report retained without collecting");
    auto state=std::make_shared<mobile::PerformanceReport::Export>();state->csv=text;auto file=(folder/"performance.csv").string();const char* paths[]{file.c_str(),nullptr};
    mobile::PerformanceReport::selected(new std::shared_ptr<mobile::PerformanceReport::Export>(state),paths,0);
    need(state->complete&&state->status=="PERFORMANCE REPORT SAVED","export callback success");std::ifstream input(file,std::ios::binary);std::string actual((std::istreambuf_iterator<char>(input)),{});need(actual==text,"export writes exact snapshot");
    auto cancelled=std::make_shared<mobile::PerformanceReport::Export>();cancelled->csv=text;const char* empty[]{nullptr};
    mobile::PerformanceReport::selected(new std::shared_ptr<mobile::PerformanceReport::Export>(cancelled),empty,0);need(cancelled->complete&&cancelled->csv==text&&cancelled->status.find("CANCELLED")!=std::string::npos,"cancel preserves snapshot");
    auto failed=std::make_shared<mobile::PerformanceReport::Export>();failed->csv=text;auto bad=(folder/"missing"/"report.csv").string();const char* invalid[]{bad.c_str(),nullptr};
    mobile::PerformanceReport::selected(new std::shared_ptr<mobile::PerformanceReport::Export>(failed),invalid,0);need(failed->complete&&failed->csv==text&&failed->status.find("FAILED")!=std::string::npos,"write failure retains report");
    capture.start("# Fresh session\n");need(capture.size()==0,"new capture clears old session");profiling::excludedPause=0;capture.append({},1000);profiling::exclude_pause(1000000000);capture.append({},1001001000);capture.stop();need(capture.report().find(",1.000000,")!=std::string::npos,"menu pause excluded from interval");
    std::puts("Optional live capture: disabled default, bounded chronological ring, pause exclusion, exact export, cancellation and failure passed");
}
