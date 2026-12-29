#include "asf_audio.hpp"
#include "resource_tree.hpp"
#include <array>
#include <cassert>
#include <vector>
int main(){
    assert(mayhem::asf_extension("WCW_MUSIC.ASF"));
    assert(mayhem::asf_extension("foo.asf"));
    assert(!mayhem::asf_extension("foo.psh"));
    const std::array<std::uint8_t,12> schl{'S','C','H','l',12,0,0,0,0xFF,0,0,0};
    assert(mayhem::ea_schl_header(schl));
    wcw::TraversalBudget budget;
    auto node=wcw::resource_tree("test.ASF",schl,budget);
    assert(node.method=="EA SCHl ASF audio"&&node.children.empty());
    auto invalid=schl;
    invalid[0]='x';assert(!mayhem::ea_schl_header(invalid));
    invalid=schl;invalid[4]=13;assert(!mayhem::ea_schl_header(invalid));
    invalid=schl;invalid[4]=7;assert(!mayhem::ea_schl_header(invalid));
    std::vector<std::uint8_t> wav{
        'R','I','F','F',36,0,0,0,'W','A','V','E',
        'f','m','t',' ',16,0,0,0,1,0,2,0,0x22,0x56,0,0,
        0x88,0x58,1,0,4,0,16,0,
        'd','a','t','a',0,0,0,0};
    auto fmt=mayhem::wav_format(wav);
    assert(fmt.channels==2&&fmt.sampleRate==22050&&fmt.bits==16);
    wav[0]='X';assert(mayhem::wav_format(wav).sampleRate==0);
    return 0;
}
