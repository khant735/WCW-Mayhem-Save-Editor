#!/usr/bin/env python3
"""Generate the scoped, retail-only asset-label lookup from a CAW trace JSON."""
import collections
import json
import sys
from pathlib import Path


def generate(data):
    if data['trace_errors']:
        raise ValueError('trace has errors; do not generate labels')
    scopes = collections.defaultdict(set)
    for row in data['menu_texture_refs']:
        if row['parameter'] == 6:  # style-only probe superseded by style+colour sweeps
            continue
        key = row['key'].lower()
        if not 2 <= len(key) <= 4 or not key.isascii() or not key.isalnum():
            raise ValueError(f'Unexpected key: {key!r}')
        scopes[row['archive'], key].add(row['label'].strip())
    # A skin package's name comes from the verified base selector; do not
    # claim that a generic base texture exclusively belongs to a template.
    packages = {f'skin{i}.psh': f'BARE {i}' for i in range(1, 8)}
    for p in data['preset_traces'][1:5]:
        packages[f"skin{p['skin_package']}.psh"] = p['name']
    if len(packages) != 11:
        raise ValueError('skin package mapping incomplete')
    lines = ['// Generated from exact USA retail CAW selector traces. Metadata only.',
             '// Do not edit manually. See tools/generate_caw_texture_labels.py.',
             '#pragma once', '#include <cstdint>', '#include <map>', '#include <span>', '#include <string>', '#include <string_view>', '#include <utility>',
             'namespace wcw {',
             'inline std::uint32_t caw_revision_crc(std::span<const std::uint8_t> bytes) {',
             '    std::uint32_t crc=0xffffffffu;',
             '    for(auto b:bytes){crc^=b;for(unsigned i=0;i<8;++i)crc=(crc>>1)^(0xedb88320u & (0u-(crc&1u)));}',
             '    return ~crc;', '}',
             'inline bool caw_retail_revision_matches(std::span<const std::uint8_t> exe,std::span<const std::uint8_t> fluff) {',
             '    return exe.size()==974848u && fluff.size()==314916u && caw_revision_crc(exe)==0x6c502eeau && caw_revision_crc(fluff)==0xa6195aebu;', '}',
             'inline std::string caw_label_fold(std::string_view s){std::string r(s);for(auto& c:r)if(c>=\'A\'&&c<=\'Z\')c=char(c-\'A\'+\'a\');return r;}',
             'inline std::string caw_texture_menu_label(std::string_view package,std::string_view key) {',
             '    static const std::map<std::pair<std::string,std::string>,std::string> labels={']
    lit=lambda s:json.dumps(s,ensure_ascii=True)
    for (pkg,key),labels in sorted(scopes.items()):
        lines.append('        {{'+lit(pkg)+','+lit(key)+'},'+lit(' / '.join(sorted(labels)))+'},')
    lines.extend(['    };','    const auto it=labels.find({caw_label_fold(package),caw_label_fold(key)});',
                  '    return it==labels.end()?std::string{}:it->second;', '}',
                  'inline std::string caw_skin_menu_label(std::string_view package){',
                  '    static const std::map<std::string,std::string> labels={'])
    for pkg,name in sorted(packages.items()):lines.append('        {'+lit(pkg)+','+lit(name)+'},')
    lines.extend(['    };','    const auto it=labels.find(caw_label_fold(package));','    return it==labels.end()?std::string{}:it->second;', '}', '}',''])
    return '\n'.join(lines),scopes


if __name__=='__main__':
    if len(sys.argv)!=3: raise SystemExit('Usage: generate_caw_texture_labels.py trace.json output.hpp')
    header,scopes=generate(json.loads(Path(sys.argv[1]).read_text()))
    Path(sys.argv[2]).write_text(header)
    print(f'{len(scopes)} scoped keys; {sum(len(x) for x in scopes.values())} distinct named associations; {sum(len(x)>1 for x in scopes.values())} with multiple names',file=sys.stderr)
