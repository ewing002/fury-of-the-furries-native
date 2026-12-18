"""The lists of texts the Android launcher saves for translators (the PC launcher makes its own with fury.exe --template /
--game-template): lang_template.txt (launcher) from the texts of the Java sources that have a Hungarian line, lang_template_game.txt
from lang/game/hu.txt (the game's own texts and the port's messages).
Usage: lang_templates.py <output folder>"""
import glob
import os
import re
import sys

R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = sys.argv[1]


def keys(path):
    return [l.split('=>')[0].strip() for l in open(path, encoding='utf-8') if '=>' in l and l[0] != '#']


def write(name, kind, ks, note=''):
    with open(os.path.join(out, name), 'w', encoding='utf-8', newline='\r\n') as f:
        f.write('# texts: %s\n# Write the translations after the arrows, save it as UTF-8, name it after the language (de-%s.txt, fr-%s.txt ...)\n'
                '# and load it with the launcher\'s button. A line without a translation stays English.%s\nlanguage => \n\n' % (kind, kind, kind, note))
        for k in dict.fromkeys(ks):
            if k != 'language':
                f.write(k + ' => \n')


translated = keys(os.path.join(R, 'lang', 'hu.txt'))
src = ''.join(open(f, encoding='utf-8').read() for f in glob.glob(os.path.join(R, 'android/app/src/main/java/org/**/*.java'), recursive=True))
used = [s for s in re.findall(r'"((?:[^"\\]|\\.)*)"', src) if s in translated or s in ('Scanlines', 'CRT', 'Start')]
write('lang_template.txt', 'launcher', used)
write('lang_template_game.txt', 'game', keys(os.path.join(R, 'lang', 'game', 'hu.txt')), ' Keep the ***x*** marks and the | (new line).')
