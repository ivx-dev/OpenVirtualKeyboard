#!/usr/bin/env python3
# The alphabet layouts: the built-in one (en_US, OpenVirtualKeyboard/qml/layouts/alphabet.json) and one folder per
# language in layouts/<locale>/ (installed beside the plugin; its other layouts fall back to the built-in ones).
# Each key offers only its own accented letters on a long press (the shift key makes them capitals); every
# alphabet has the voice key. Run from the repository: tools/make-layouts.py
import json, os

LANGS = {  # rows of letters; alternatives per letter
    "en_US": (["qwertyuiop", "asdfghjkl", "zxcvbnm"],
              dict(e="éèêë", a="àáâäå", u="úùûü", i="íìîï", o="óòôöø", c="ç", n="ñ", y="ý")),
    "de_DE": (["qwertzuiopü", "asdfghjklöä", "yxcvbnm"],
              dict(s="ß", e="éè", a="àá", o="óò", u="úù", i="íì")),
    "fr_FR": (["azertyuiop", "qsdfghjklm", "wxcvbn"],
              dict(e="éèêë", a="àâæ", u="ùûü", i="îï", o="ôœ", c="ç", y="ÿ")),
    "es_ES": (["qwertyuiop", "asdfghjklñ", "zxcvbnm"],
              dict(a="á", e="é", i="í", o="ó", u="úü", n="ñ")),
    "it_IT": (["qwertyuiop", "asdfghjkl", "zxcvbnm"],
              dict(a="à", e="èé", i="ìí", o="òó", u="ùú")),
    "ro_RO": (["qwertyuiopă", "asdfghjklșț", "zxcvbnm"],
              dict(a="ăâ", i="î", s="ș", t="ț")),
    "ru_RU": (["йцукенгшщзх", "фывапролджэ", "ячсмитьбю"],
              {"е": "ё", "ь": "ъ"}),
    "uk_UA": (["йцукенгшщзх", "фівапролджє", "ячсмитьбю"],
              {"і": "ї", "г": "ґ", "ь": "'"}),
}
PUNCT = {",": "!?;:", ".": "…-"}
EMOJI = {"type": "key", "text": ":-)", "alternatives": [";-)", ":-)", ":-D", ":-(", "<3"]}

def key(ch, alts):
    k = {"type": "key", "text": ch}
    if alts.get(ch):
        k["alternatives"] = alts[ch]
    return k

def alphabet(rows, alts):
    r1, r2, r3 = rows
    third = [key(c, alts) for c in r3] + [{"type": "key", "text": c, "alternatives": PUNCT[c]} for c in ",."] \
        if len(r3) < 9 else [key(c, alts) for c in r3]
    return [[
        [key(c, alts) for c in r1] + [{"type": "backspace"}],
        ([{"type": "filler", "stretch": 0.32}] if len(r2) < len(r1) else []) + [key(c, alts) for c in r2]
        + [{"type": "enter", "stretch": 1.8 if len(r2) < len(r1) else 1.4}],
        [{"type": "shift", "stretch": 1.15}] + third + [{"type": "shift", "stretch": 1.3}],
        [{"type": "symbol", "text": "&123"}, {"type": "language"}, {"type": "voice"},
         {"type": "space", "stretch": 4}, EMOJI, {"type": "hide"}],
    ]]

def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write(json.dumps(data, ensure_ascii=False, indent=1) + "\n")

for loc, (rows, alts) in LANGS.items():
    for ch in alts:  # an alternative belongs to a key of its own layout
        assert any(ch in r for r in rows) or ch in PUNCT, (loc, ch)
    data = alphabet(rows, alts)
    write("OpenVirtualKeyboard/qml/layouts/alphabet.json" if loc == "en_US" else f"layouts/{loc}/alphabet.json", data)
