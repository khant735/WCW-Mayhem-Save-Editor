#pragma once
#include <array>
#include <cstdint>
namespace mayhem {
// Same ordering as musicRosterContext; sourced historical theme families only, not audio matches.
struct HistoricalMusicContext { std::uint32_t themes, hypotheses; };
inline constexpr std::array<HistoricalMusicContext,56> historicalMusicContext{{
 {0x0u,0x0u}, // MG
 {0x0u,0x0u}, // AW
 {0x100000u,0x0u}, // AA
 {0x40u,0x0u}, // BB
 {0x800000u,0x0u}, // BW
 {0x0u,0x0u}, // BL
 {0x0u,0x0u}, // BD
 {0x0u,0x0u}, // BE
 {0x0u,0x80000u}, // BT
 {0x800000u,0x80000u}, // BH
 {0xa00400u,0x0u}, // MB
 {0x10u,0x0u}, // CG
 {0x108000u,0x0u}, // CB
 {0x0u,0x0u}, // CJ
 {0xa00000u,0x0u}, // CH
 {0x108400u,0x0u}, // DM
 {0x140u,0x0u}, // DP
 {0x200020u,0x0u}, // DI
 {0x0u,0x0u}, // DD
 {0x2010u,0x400000u}, // EG
 {0x800000u,0x0u}, // EB
 {0x40000u,0x0u}, // EM
 {0x80u,0x0u}, // GO
 {0xa00000u,0x0u}, // HH
 {0x800000u,0x0u}, // HO
 {0x0u,0x0u}, // JH
 {0x0u,0x400000u}, // JG
 {0x1140u,0x0u}, // KA
 {0x0u,0x0u}, // KZ
 {0x0u,0x0u}, // KK
 {0xa00000u,0x0u}, // KN
 {0x102010u,0x0u}, // BK
 {0xa02200u,0x0u}, // KO
 {0x400u,0x400000u}, // LP
 {0x0u,0x0u}, // LX
 {0x204000u,0x0u}, // LL
 {0x0u,0x0u}, // LJ
 {0x0u,0x0u}, // NS
 {0x0u,0x0u}, // PI
 {0x0u,0x400000u}, // PS
 {0xa00800u,0x0u}, // MM
 {0x1000u,0x0u}, // RA
 {0x3010u,0x400000u}, // RM
 {0x0u,0x0u}, // RF
 {0x204000u,0x0u}, // RS
 {0x9000u,0x0u}, // SA
 {0xa00000u,0x0u}, // SH
 {0x800000u,0x0u}, // SN
 {0xa00000u,0x0u}, // SS
 {0x0u,0x0u}, // SG
 {0x0u,0x0u}, // SO
 {0x100000u,0x0u}, // SM
 {0x800000u,0x0u}, // SY
 {0x210000u,0x0u}, // WS
 {0x210000u,0x0u}, // ST
 {0x20000u,0x0u}, // WR
}};
inline constexpr std::array<const char*,26> historicalThemeTitles{{
 "",
 "",
 "",
 "",
 "Kidman theme",
 "Disco Fever / Disco theme",
 "Self High Five",
 "Invasion",
 "Kanyon theme / Jersey Triad",
 "Bow Wow Wow / K-Dogg theme",
 "Buff Daddy",
 "What A Mach / What Up Mach",
 "What About Me / Raven theme",
 "Psycho / Filthy Animals",
 "Dog Pound",
 "Saturn theme",
 "Sting / Crow Sting theme",
 "Wrath theme",
 "Cat's the Greatest",
 "",
 "Four Horsemen / Horsemen theme",
 "Wolfpac / nWo Red and Black / nWo Elite",
 "",
 "Rockhouse / nWo Black and White / nWo Hollywood / Outsiders",
 "",
 "",
}};
inline constexpr std::array<const char*,26> hypotheticalThemeTitles{{
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "",
 "WCW Mayhem theme / Mayhem music (guide description; exact title unknown)",
 "",
 "",
 "LWO / Latino World Order",
 "",
 "",
 "",
}};
}
