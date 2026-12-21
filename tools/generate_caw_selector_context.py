#!/usr/bin/env python3
"""Generate scoped category and preset-key metadata from trace_caw_labels.py JSON."""
import argparse, collections, json
from pathlib import Path

def context(trace):
    assert not trace['trace_errors'] and len(trace['menu_texture_refs'])==7352
    categories=collections.defaultdict(set); presets=collections.defaultdict(set)
    for row in trace['menu_texture_refs']:
        categories[(row['archive'].lower(),row['key'].rstrip().lower())].add(row['category'])
    for p in trace['preset_traces']:
        if p['name']=='NONE':continue # depends on previously selected base
        for row in p['active_keys']:
            k=row['key'].rstrip().lower()
            presets[(row['archive'].lower(),k)].add(p['name'])
            # Resolver traces use shared group names; only the candidate skin
            # with the preset's known package is cross-referenced here.
            presets[(f"skin{p['skin_package']}.psh",k)].add(p['name'])
    return categories,presets

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('trace',type=Path);parser.add_argument('header',type=Path);a=parser.parse_args()
    categories,presets=context(json.loads(a.trace.read_text()))
    out=['// Generated from exact retail selector replay; metadata only.','#pragma once','namespace wcw {','struct CawSelectorContext {const char* package; const char* key; const char* categories; const char* preset_refs;};','inline constexpr CawSelectorContext caw_selector_contexts[] = {']
    for p,k in sorted(set(categories)|set(presets)):
        vals=[p,k,' / '.join(sorted(categories[p,k])),' / '.join(sorted(presets[p,k]))]
        out.append('    {'+', '.join(json.dumps(v) for v in vals)+'},')
    out+=['};','}'];a.header.write_text('\n'.join(out)+'\n')
if __name__=='__main__':main()
