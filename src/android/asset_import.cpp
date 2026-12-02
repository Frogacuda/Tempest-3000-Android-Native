#include "asset_import.h"
#include "../t3k_runtime/native_frame_platform.h"
#include "../t3k_runtime/native_boot_image.h"
#include <vorbis/vorbisenc.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <cstring>
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
namespace tempest_native::mobile {
namespace {
void need(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void u32(std::ostream& out,uint32_t x){for(int i=0;i<4;++i)out.put(char(x>>(8*i)));}
void u64(std::ostream& out,uint64_t x){u32(out,uint32_t(x));u32(out,uint32_t(x>>32));}
uint32_t big(const uint8_t* p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];}
struct Encoder {
    vorbis_info info{};vorbis_comment comment{};vorbis_dsp_state dsp{};vorbis_block block{};ogg_stream_state stream{};
    bool infoReady=false,dspReady=false,blockReady=false,streamReady=false;
    explicit Encoder(unsigned track){
        vorbis_info_init(&info);infoReady=true;
        // libsndfile's compression level .2 means Vorbis quality .8. Retain
        // the existing NUZ baseline; these two scales run in opposite directions.
        if(vorbis_encode_init_vbr(&info,2,32000,.8f))return;
        vorbis_comment_init(&comment);vorbis_comment_add_tag(&comment,"ENCODER","Native T3K asset importer");
        if(vorbis_analysis_init(&dsp,&info))return;dspReady=true;
        if(vorbis_block_init(&dsp,&block))return;blockReady=true;
        streamReady=ogg_stream_init(&stream,int(0x54334B00+track))==0;
    }
    ~Encoder(){if(streamReady)ogg_stream_clear(&stream);if(blockReady)vorbis_block_clear(&block);if(dspReady)vorbis_dsp_clear(&dsp);vorbis_comment_clear(&comment);if(infoReady)vorbis_info_clear(&info);}
    void page(std::ostream& out,ogg_page& p){out.write(reinterpret_cast<char*>(p.header),p.header_len);out.write(reinterpret_cast<char*>(p.body),p.body_len);}
    void begin(std::ostream& out){need(streamReady,"Cannot initialize Vorbis encoder");ogg_packet a,b,c;need(vorbis_analysis_headerout(&dsp,&comment,&a,&b,&c)==0,"Cannot encode Vorbis headers");ogg_stream_packetin(&stream,&a);ogg_stream_packetin(&stream,&b);ogg_stream_packetin(&stream,&c);ogg_page p;while(ogg_stream_flush(&stream,&p))page(out,p);}
    void pcm(std::ostream& out,const std::vector<uint8_t>& bytes){
        int frames=int(bytes.size()/4);if(frames){float** buffer=vorbis_analysis_buffer(&dsp,frames);need(buffer,"Vorbis sample allocation failed");
            for(int i=0;i<frames;++i)for(int c=0;c<2;++c){uint16_t raw=uint16_t(bytes[4*i+2*c])<<8|bytes[4*i+2*c+1];buffer[c][i]=int16_t(raw)/32768.f;}}
        vorbis_analysis_wrote(&dsp,frames);ogg_packet packet;ogg_page p;
        while(vorbis_analysis_blockout(&dsp,&block)==1){vorbis_analysis(&block,nullptr);vorbis_bitrate_addblock(&block);
            while(vorbis_bitrate_flushpacket(&dsp,&packet)){ogg_stream_packetin(&stream,&packet);while(ogg_stream_pageout(&stream,&p))page(out,p);}}
    }
};
struct Segment {uint32_t first,count,kind;uint64_t offset=0,size=0;};
}
static bool import_assets_impl(const std::string& source,int descriptor,const std::string& destination,std::string& error,const std::function<bool(float)>& progress){
    namespace fs=std::filesystem;fs::path temp=fs::path(destination).concat(".importing");
    try{
        NativeDiscImage disc=descriptor>=0?NativeDiscImage(descriptor):NativeDiscImage(source);std::vector<uint8_t> program,n16;
        need(disc.error().empty(),disc.error().c_str());
        need(disc.read_file("NUON.RUN",program),"Disc directory has no readable NUON.RUN");
        uint32_t auxiliarySize=0;bool hasAuxiliary=disc.file_size("NUON.N16",auxiliarySize)&&auxiliarySize>0;
        if(hasAuxiliary)need(disc.read_file("NUON.N16",n16),"Cannot read optional NUON.N16 file");
        unsigned rawCount=hasAuxiliary?2:1,fileCount=rawCount+1;
        NativeBootImage boot;need(load_native_boot_image(program,boot,error),"Unsupported or damaged game program");
        uint32_t dataBytes=0;need(disc.file_size("NUON.DAT",dataBytes)&&dataBytes%2048==0&&program.size()>=0x104340+19*8,"Invalid music data/track table");
        uint32_t programSectors=uint32_t((program.size()+2047)/2048),n16Sectors=uint32_t((n16.size()+2047)/2048),musicAt=programSectors+n16Sectors;
        std::vector<Segment> segments{{0,programSectors,0}};if(hasAuxiliary)segments.push_back({programSectors,n16Sectors,0});
        for(unsigned i=0;i<19;++i){auto* p=program.data()+0x104340+i*8;uint32_t a=big(p),b=big(p+4);
            need(b>a&&b<=dataBytes/2048,"Invalid music track range");segments.push_back({musicAt+a,b-a,1});}
        // Logical track IDs are deliberately NOT in disc order. Keep their
        // original table untouched; sort only the physical storage segments.
        std::sort(segments.begin()+rawCount,segments.end(),[](const Segment& a,const Segment& b){return a.first<b.first;});
        uint32_t next=0;for(size_t i=rawCount;i<segments.size();++i){const auto& s=segments[i];need(s.first-musicAt==next,"Music tracks overlap or leave a gap");next+=s.count;}
        need(next==dataBytes/2048,"Music table leaves unclassified data");
        std::ofstream out(temp,std::ios::binary|std::ios::trunc);need(bool(out),"Cannot create private asset pack");
        uint64_t metadata=32+fileCount*48+segments.size()*32;std::vector<char> zeros(size_t(metadata),0);out.write(zeros.data(),zeros.size());
        auto raw=[&](unsigned i,const std::vector<uint8_t>& bytes){auto& s=segments[i];s.offset=uint64_t(out.tellp());out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());std::vector<char> padding(size_t(s.count)*2048-bytes.size(),0);out.write(padding.data(),padding.size());s.size=uint64_t(out.tellp())-s.offset;};
        raw(0,program);if(hasAuxiliary)raw(1,n16);
        std::vector<uint8_t> bytes;
        for(unsigned track=0;track<19;++track){auto& s=segments[track+rawCount];s.offset=uint64_t(out.tellp());
            if(disc.vorbis_track("NUON.DAT",s.first-musicAt,s.count,bytes))out.write(reinterpret_cast<char*>(bytes.data()),bytes.size());
            else{Encoder encoder(track);encoder.begin(out);for(uint32_t at=0;at<s.count;){uint32_t blocks=std::min(32u,s.count-at);
                    need(disc.read("NUON.DAT",s.first-musicAt+at,blocks*2048,bytes),"Cannot read source music");encoder.pcm(out,bytes);at+=blocks;
                    if(progress)need(progress((track+float(at)/s.count)/19),"Import cancelled");}
                bytes.clear();encoder.pcm(out,bytes);}
            s.size=uint64_t(out.tellp())-s.offset;need(bool(out)&&s.size>0,"Cannot write compressed music");
            if(progress)need(progress(float(track+1)/19),"Import cancelled");
        }
        out.seekp(0);out.write("T3KPACK1",8);u32(out,1);u32(out,musicAt+dataBytes/2048);u32(out,uint32_t(segments.size()));u32(out,fileCount);u32(out,0);u32(out,0);
        auto file=[&](const char* name,uint32_t first,uint32_t size){char path[32]{};std::strncpy(path,name,31);out.write(path,32);u32(out,first);u32(out,size);u64(out,0);};
        file("NUON/NUON.RUN",0,uint32_t(program.size()));if(hasAuxiliary)file("NUON/NUON.N16",programSectors,uint32_t(n16.size()));file("NUON/NUON.DAT",musicAt,dataBytes);
        for(const auto& s:segments){u32(out,s.first);u32(out,s.count);u32(out,s.kind);u32(out,0);u64(out,s.offset);u64(out,s.size);}out.close();need(!out.fail(),"Cannot finalize asset pack");
        {NativeDiscImage verify(temp.string());need(verify.read_file("NUON.RUN",bytes)&&bytes==program,"Program verification failed");if(hasAuxiliary)need(verify.read_file("NUON.N16",bytes)&&bytes==n16,"Auxiliary data verification failed");
            for(const auto& s:segments)if(s.kind==1){need(verify.read("NUON.DAT",s.first-musicAt,2048,bytes),"Music start verification failed");need(verify.read("NUON.DAT",s.first-musicAt+s.count-1,2048,bytes),"Music end verification failed");}}
#ifdef _WIN32
        need(MoveFileExW(temp.c_str(),fs::path(destination).c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0,"Cannot install verified asset pack");
#else
        need(std::rename(temp.c_str(),destination.c_str())==0,"Cannot install verified asset pack");
#endif
        error.clear();return true;
    }catch(const std::exception& e){error=e.what();std::error_code ec;fs::remove(temp,ec);return false;}
}
bool import_assets(const std::string& source,const std::string& destination,std::string& error,const std::function<bool(float)>& progress){return import_assets_impl(source,-1,destination,error,progress);}
bool import_assets_descriptor(int descriptor,const std::string& destination,std::string& error,const std::function<bool(float)>& progress){return import_assets_impl("",descriptor,destination,error,progress);}
}
