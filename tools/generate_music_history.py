"""Regenerate native-cpp/music_history.hpp from the historical research record."""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def render(data, native):
    rows = data["rows"]
    assert len(rows) == len(native["roster"]) == 56
    assert [(r["code"], r["name"]) for r in rows] == [(r["code"], r["name"]) for r in native["roster"]]
    assert data["audio_verified"] is False
    def mask(indices):
        assert len(indices) == len(set(indices))
        assert all(0 <= i < 26 for i in indices)
        return sum(1 << i for i in indices)
    header = ['#pragma once', '#include <array>', '#include <cstdint>', 'namespace mayhem {',
              '// Same ordering as musicRosterContext; sourced historical theme families only, not audio matches.',
              'struct HistoricalMusicContext { std::uint32_t themes, hypotheses; };',
              'inline constexpr std::array<HistoricalMusicContext,56> historicalMusicContext{{']
    for r in rows:
        assert all(str(i) in data["theme_families"] for i in r["historical_theme_family_indices"])
        assert all(str(i) in data["hypothesis_titles"] for i in r["hypothesis_indices"])
        assert all(s in data["sources"] for s in r["sources"])
        header.append(f' {{0x{mask(r["historical_theme_family_indices"]):x}u,0x{mask(r["hypothesis_indices"]):x}u}}, // {r["code"]}')
    header.append('}};')
    for key, label in [('theme_families', 'historicalThemeTitles'), ('hypothesis_titles', 'hypotheticalThemeTitles')]:
        header.append('inline constexpr std::array<const char*,26> '+label+'{{')
        for i in range(26): header.append(' '+json.dumps(data[key].get(str(i),''))+',')
        header.append('}};')
    header.append('}')
    return '\n'.join(header)+'\n'

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--check', action='store_true')
    a=p.parse_args()
    out=ROOT/'native-cpp/music_history.hpp'
    data=json.loads((ROOT/'research/asf-real-life-history.json').read_text(encoding='utf-8'))
    native=json.loads((ROOT/'research/asf-faction-team-music.json').read_text(encoding='utf-8'))
    rendered=render(data,native)
    if a.check:
        if out.read_text(encoding='utf-8')!=rendered: raise SystemExit('history header out of date')
        print('56 historical rows and generated index verified')
    else: out.write_text(rendered,encoding='utf-8')

if __name__=='__main__': main()
