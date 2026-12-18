"""Builds docs/re/movement.html from template.html + tables.json + model.js."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))

template = open(os.path.join(HERE, 'template.html')).read()
tables = open(os.path.join(HERE, 'tables.json')).read()
model = open(os.path.join(HERE, 'model.js')).read()
html = template.replace('/*__TABLES__*/', tables).replace('/*__MODEL__*/', model)
out = os.path.join(ROOT, 'docs', 're', 'movement.html')
open(out, 'w').write(html)
print('wrote', out, len(html), 'bytes')
