#!/usr/bin/env python3
"""Builds Digit-Party-Advisor.user.js (a Tampermonkey/Violentmonkey userscript for https://digit.party/) from engine.js + userscript_glue.js.
Usage: python3 build_userscript.py [book_data.txt] [output]
Defaults: the opening book at ../experiments/03-opening-book/results/book_data.txt (pass another book file, or 'none', to change it)."""
import os, sys
here = os.path.dirname(os.path.abspath(__file__))
book = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', 'experiments', '03-opening-book', 'results', 'book_data.txt')
out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, 'Digit-Party-Advisor.user.js')
engine = open(os.path.join(here, 'engine.js')).read()
if book != 'none':
    data = open(book).read().strip()
    assert '"' not in data and '\n' not in data
    engine = engine.replace('/*BOOKDATA*/', data)
glue = open(os.path.join(here, 'userscript_glue.js')).read()
header = '''// ==UserScript==
// @name         Digit Party Advisor
// @namespace    digit-party-advisor
// @version      1.0
// @description  Shows the advisor's recommended cell on digit.party. Read-only: it never clicks for you. Press A to switch it off/on.
// @match        https://digit.party/*
// @run-at       document-idle
// @grant        none
// ==/UserScript==
'''
import json
handler = '\nself.onmessage = async function (ev) { const m = ev.data; await solve(m.board, m.cur, m.nxt, (p) => self.postMessage(p), () => false, m.opts); };\n'
worker_src = engine + handler
open(out, 'w').write(header + '(function () {\n"use strict";\nconst WORKER_SRC = ' + json.dumps(worker_src) + ';\n' + glue + '\n})();\n')
print('wrote', out, os.path.getsize(out), 'bytes', '(no opening book)' if book == 'none' else '(with opening book)')
