#!/usr/bin/env python3
"""Builds Difference-Digit-Party-Advisor.html from template.html + engine.js.   Usage: python3 build.py [output]"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__))
out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, 'Difference-Digit-Party-Advisor.html')
e = open(os.path.join(here, 'engine.js')).read()
assert '</script' not in e
t = open(os.path.join(here, 'template.html')).read()
open(out, 'w').write(t.replace('/*ENGINE*/', e))
print('wrote', out, os.path.getsize(out), 'bytes')
