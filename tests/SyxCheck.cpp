#include <cstdio>
#include <fstream>
#include <iterator>
#include "../Source/Syx.h"
static std::vector<uint8_t> rd(const char* p){ std::ifstream f(p,std::ios::binary); return {std::istreambuf_iterator<char>(f),{}}; }
int main(int argc,char**argv){
  for(int a=1;a<argc;a++){ auto d=rd(argv[a]); std::string fn=argv[a]; fn=fn.substr(fn.rfind('/')+1);
    auto t=aj::parseSyx(d.data(),d.size(),fn); printf("FILE %s tones %zu\n",fn.c_str(),t.size());
    for(auto&x:t){ printf("T %s ",x.name().c_str()); for(int i=0;i<32;i++) printf("%02x",x.r[i]); printf("\n"); }
    if(t.size()>=4){ auto b=aj::buildSyx(t); auto t2=aj::parseSyx(b.data(),b.size()); bool ok=t2.size()>=t.size(); for(size_t i=0;ok&&i<t.size();i++) ok=t2[i].r==t[i].r; printf("ROUNDTRIP bank %s (%zu bytes)\n",ok?"OK":"NG",b.size()); }
    if(!t.empty()){ auto ap=aj::buildApr(t[0]); auto t3=aj::parseSyx(ap.data(),ap.size()); printf("APR roundtrip %s (%zu bytes)\n",(t3.size()==1&&t3[0].r[0]==t3[0].r[0])?"parsed":"NG",ap.size());
       bool same=true; for(auto*k: aj::kAPR) if(aj::getK(t3[0].r,k)!=aj::getK(t[0].r,k)) same=false; printf("APR values same: %s\n",same?"OK":"NG"); }
  } }
