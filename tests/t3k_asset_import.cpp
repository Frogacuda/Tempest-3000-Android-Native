#include "../src/android/asset_import.h"
#include "../src/t3k_runtime/native_frame_platform.h"
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
int main(int argc,char** argv){
    if(argc!=3){std::fprintf(stderr,"usage: asset_import_test input.iso/mdf/nuz/t3kpack output.t3kpack\n");return 2;}
    std::string error;int reported=-1;
    auto progress=[&](float f){int step=int(f*10);if(step!=reported){reported=step;std::printf("Import %d%%\n",step*10);}auto* cancel=std::getenv("T3K_IMPORT_CANCEL_AT");return !cancel||f<std::atof(cancel);};
    bool ok;
    if(std::getenv("T3K_IMPORT_DESCRIPTOR")){
#ifdef _WIN32
        int fd=_open(argv[1],_O_RDONLY|_O_BINARY);
        if(fd>=0){
            tempest_native::NativeDiscImage descriptor(fd),named(argv[1]);std::vector<uint8_t> a,b;
            for(unsigned block:{0u,1u,31u,32u,63u,64u})if(!descriptor.read("NUON.DAT",block,2048,a)||!named.read("NUON.DAT",block,2048,b)||a!=b){std::fprintf(stderr,"Descriptor/path sample disagreement\n");_close(fd);return 1;}
        }
        ok=fd>=0&&tempest_native::mobile::import_assets_descriptor(fd,argv[2],error,progress);
        if(fd>=0){if(_get_osfhandle(fd)==-1){std::fprintf(stderr,"Importer closed caller descriptor\n");return 1;}_close(fd);}
#else
        int fd=open(argv[1],O_RDONLY);ok=fd>=0&&tempest_native::mobile::import_assets_descriptor(fd,argv[2],error,progress);if(fd>=0)close(fd);
#endif
    }else ok=tempest_native::mobile::import_assets(argv[1],argv[2],error,progress);
    if(!ok){
        std::fprintf(stderr,"Asset import: %s\n",error.c_str());return 1;
    }
    std::puts("Asset import: program/data byte verification and all 19 Vorbis track endpoints passed");
}
