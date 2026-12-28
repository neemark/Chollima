#include <filesystem>
#include <fstream>
#include <cassert>
#include <iostream>
namespace fs=std::filesystem;
constexpr int slotCount=6;
struct Mod {
    fs::path root;
    int loads=0;
    fs::path getSaveDir(){return root/"saves/vxmdq.chollima";}
    fs::path getConfigDir(){return root/"config/vxmdq.chollima";}
    bool loadData(){++loads;return true;}
};
struct LogStub {static void warn(char const*,std::string const& ={}){assert(false);}};
fs::path nativePath(std::string const& s){return fs::path(s);}
#define log LogStub
#include "Migration.hpp"
#undef log
int main(int argc,char** argv){
    assert(argc==2);
    Mod m{argv[1]};
    assert(!fs::exists(m.root));
    importPreviousID(&m);
    assert(m.loads==0);
    auto saves=m.root/"saves/vxmdq.chroma", cfg=m.root/"config/vxmdq.chroma";
    fs::create_directories(saves);fs::create_directories(cfg);
    std::ofstream(saves/"settings.json")<<"{}";
    std::ofstream(saves/"saved.json")<<"{123}";
    std::ofstream(cfg/"layer.png")<<"abc";
    std::ofstream(cfg/"f-2.png")<<"end";
    std::ofstream(cfg/"other.png")<<"ignore";
    importPreviousID(&m);
    assert(m.loads==1 && fs::file_size(m.getSaveDir()/"saved.json")==5);
    assert(fs::file_size(m.getSaveDir()/"settings.json")==2);
    assert(fs::file_size(m.getConfigDir()/"layer.png")==3 && fs::file_size(m.getConfigDir()/"f-2.png")==3);
    assert(!fs::exists(m.getConfigDir()/"other.png"));
    std::ofstream(m.getSaveDir()/"saved.json")<<"{}";
    importPreviousID(&m);
    assert(m.loads==1 && fs::file_size(m.getSaveDir()/"saved.json")==2);
    assert(fs::file_size(saves/"saved.json")==5);
    Mod recent{m.root/"recent"};
    for(auto name:{"vxmdq.chroma","vxmdq.chromium"}){
        auto from=recent.root/"saves"/name;
        fs::create_directories(from);
        std::ofstream(from/"saved.json")<<name;
    }
    importPreviousID(&recent);
    std::string source;
    std::ifstream(recent.getSaveDir()/"saved.json")>>source;
    assert(recent.loads==1 && source=="vxmdq.chromium");
    std::cout<<"ID migration: clean install, settings, palettes, photo, repeat launch OK\n";
}
