#!/usr/bin/env python3
"""bin2c.py <fichier.bin> <sortie.h> <nom> : transforme un binaire en tableau C."""
import sys

data = open(sys.argv[1], "rb").read()
with open(sys.argv[2], "w") as f:
    f.write(f"/* généré depuis {sys.argv[1]} par tools/bin2c.py */\n")
    f.write(f"static const unsigned char {sys.argv[3]}[{len(data)}] = {{{','.join(map(str, data))}}};\n")
