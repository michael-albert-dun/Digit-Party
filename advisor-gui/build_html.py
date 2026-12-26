#!/usr/bin/env python3
"""Builds Digit-Party-Advisor.html from template.html + engine.js + engine_survive.js + the opening book.
Usage: python3 build_html.py [book_data.txt] [output]   (default book: ../experiments/17-new-opening-book/results/book_data.txt)"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__))
book = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', 'experiments', '17-new-opening-book', 'results', 'book_data.txt')
out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, 'Digit-Party-Advisor.html')
t = open(os.path.join(here, 'template.html')).read()
e = open(os.path.join(here, 'engine.js')).read().replace('/*BOOKDATA*/', open(book).read().strip())
e += '\n' + open(os.path.join(here, 'engine_survive.js')).read()
assert '</script' not in e
open(out, 'w').write(t.replace('/*ENGINE*/', e))
print('wrote', out, os.path.getsize(out), 'bytes')
open(out.replace('Digit-Party-Advisor.html','engine_all.js') if False else os.path.join(here,'engine_all.js'),'w').write(open(os.path.join(here,'engine.js')).read()+'\n'+open(os.path.join(here,'engine_survive.js')).read())
