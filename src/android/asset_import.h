#pragma once
#include <functional>
#include <string>
namespace tempest_native::mobile {
// Importer's only outputs are a verified private asset pack and progress.
// Existing Vorbis packets are copied exactly; raw PCM is encoded once.
bool import_assets(const std::string& source,const std::string& destination,
                   std::string& error,const std::function<bool(float)>& progress={});
bool import_assets_descriptor(int descriptor,const std::string& destination,
                   std::string& error,const std::function<bool(float)>& progress={});
}
