#include "cdvd.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
void reoRetailMark(const char* m){ puts(m); }
int main(){
    reo::CDVD disc("ux0:data/REOXRT001/file2/data");
    uint32_t lba=0, size=0; std::array<unsigned char,4096> b{};
    for(auto name:{"0FLIST.DIR","NETBIO00.DAT","BIN/05.DAT"}) {
        if(!disc.search_file(name,lba,size) || !size || !disc.read_sectors(lba,2,b.data())) return 1;
        std::ifstream f(disc.resolve_path(name),std::ios::binary);
        std::array<unsigned char,4096> expected{};
        f.read(reinterpret_cast<char*>(expected.data()),std::min<size_t>(size,expected.size()));
        if(!f || expected!=b) return 2;
    }
    puts("Matched two-sector reads against all three files, including 0FLIST zero padding");
}
