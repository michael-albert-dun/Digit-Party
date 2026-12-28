#!/usr/bin/env python3
"""Builds Signed-Digit-Party-Advisor.html: template.html + engine.js with the 56 rule parameters embedded.
Usage: python3 build.py [params file (default ../params/p1.txt)] [output] [D=5]   (D must match the SG_D the parameters were tuned with)"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__))
par = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', 'params', 'p1.txt')
out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, 'Signed-Digit-Party-Advisor.html')
nums = [x for x in open(par).read().split()]
assert len(nums) in (56, 101)
nums += ['0'] * (101 - len(nums))   # 56-number files: the version-2 features get coefficient 0
D = sys.argv[3] if len(sys.argv) > 3 else '5'
e = open(os.path.join(here, 'engine.js')).read().replace('/*PARAMS*/', ','.join(nums)).replace('/*D*/5', D)
open(os.path.join(here, 'engine_built.js'), 'w').write(e)
t = open(os.path.join(here, 'template.html')).read()
assert '</script' not in e
open(out, 'w').write(t.replace('/*ENGINE*/', e))
print('wrote', out, os.path.getsize(out), 'bytes')
