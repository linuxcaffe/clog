"""clog on plain and colored input. Run: CLOG=path/to/clog python3 -m pytest test/test_color_input.py"""
import os
import re
import subprocess
from pathlib import Path

import pytest

CLOG = os.environ.get('CLOG', str(Path(__file__).resolve().parent.parent / 'src' / 'clog'))
E = '\x1b['


@pytest.fixture
def clog(tmp_path):
    def run(rules, text, *sections):
        rc = tmp_path / 'clogrc'
        rc.write_text(rules + '\n')
        r = subprocess.run([CLOG, '-f', str(rc), *sections], input=text.encode(),
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        assert r.returncode == 0, r
        return r.stdout.decode()
    return run


def visible(s):
    return re.sub(r'\x1b\[[0-9;:]*m', '', s)


# One row as task 2.6 writes it: every cell and gap colored and reset on its own.
CELLS = [' 1', ' ', 'home', ' ', 'Buy milk  ', ' ', '10.3']
ROW = ''.join(f'{E}38;5;9;48;5;234m{c}{E}0m' for c in CELLS) + '\n'


def test_plain(clog):
    assert clog('default rule "foo" --> red line', 'a foo\nbar\n') == f'{E}31ma foo{E}0m\nbar\n'
    assert clog('default rule /foo/ --> red match', 'a foo b\n') == f'a {E}31mfoo{E}0m b\n'


@pytest.mark.parametrize('text', [ROW, ROW.replace('\n', '\r\n'), f'{E}3;38;2;1;2;3mx{E}23my{E}0m\n',
                                  f'\x1b]8;;http://x\x1b\\link\x1b]8;;\x1b\\\n', '\x1b(Bx\n', '\x1b\n', f'{E}\n', '\n'])
def test_untouched_is_byte_identical(clog, text):
    assert clog('default rule /nothing/ --> red match', text) == text


def test_foreground_keeps_background(clog):
    out = clog('default rule /milk/ --> blue match', ROW)
    assert f'{E}34;48;5;234mmilk{E}0m' in out
    assert visible(out) == visible(ROW)


def test_background_keeps_foreground(clog):
    assert f'{E}38;5;9;44mmilk{E}0m' in clog('default rule /milk/ --> on blue match', ROW)


def test_overlapping_rules_combine(clog):
    rules = 'default rule /milk/ --> on blue line\ndefault rule /milk/ --> bold green match'
    assert clog(rules, 'buy milk\n') == f'{E}44mbuy {E}0m{E}1;32;44mmilk{E}0m\n'


def test_later_section_on_top(clog):
    rules = 'next rule /x/ --> red match\ndefault rule /x/ --> blue match'
    assert clog(rules, 'x\n', 'default', 'next') == f'{E}31mx{E}0m\n'


def test_match_spans_cells(clog):
    out = clog('default rule /home Buy/ --> on blue match', ROW)
    assert f'{E}38;5;9;44mhome Buy{E}0m' in out


def test_utf8(clog):
    assert clog('default rule /urgent/ --> red match', 'Café – urgent x\n') == f'Café – {E}31murgent{E}0m x\n'
    assert clog('default rule /caf./ --> red match', 'café\n') == f'{E}31mcafé{E}0m\n'


def test_caret_only_at_start(clog):
    assert clog('default rule /^ *[0-9]+/ --> red match', ' 1 2\n') == f'{E}31m 1{E}0m 2\n'


def test_dollar_before_crlf(clog):
    assert clog('default rule /b$/ --> red match', 'a b\r\n') == f'a {E}31mb{E}0m\r\n'


def test_color_open_across_lines(clog):
    out = clog('default rule /b/ --> on blue match', f'{E}31ma\nb\nc{E}0m\nd\n')
    assert out == f'{E}31ma\n{E}0m{E}31;44mb{E}0m{E}31m\nc{E}0m\nd\n'


def test_suppress(clog):
    rules = 'default rule /hide/ --> suppress\ndefault rule /hide/ --> red line'
    assert clog(rules, 'a\nhide\nb\n') == 'a\nb\n'
    # A color opened on a hidden line still applies after it.
    assert clog(rules, f'{E}31mhide\nb{E}0m\n') == f'{E}31mb{E}0m\n'


def test_blank(clog):
    assert clog('default rule /b/ --> blank', 'a\nb\n') == 'a\n\nb\n\n'


@pytest.mark.parametrize('bad', ['default rule /b/ --> bld red line', 'default rule /(b/ --> red line', 'include /nope'])
def test_a_bad_rule_costs_only_itself(tmp_path, bad):
    rc = tmp_path / 'rc'
    rc.write_text(f'default rule /a/ --> red match\n{bad}\ndefault rule /b/ --> blue match\n')
    r = subprocess.run([CLOG, '-f', str(rc)], input='a b\n', stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       universal_newlines=True)
    assert r.returncode == 0 and r.stdout == f'{E}31ma{E}0m {E}34mb{E}0m\n'
    assert f'{rc}:2: ' in r.stderr


def test_missing_rc_file_passes_input_through(tmp_path):
    r = subprocess.run([CLOG, '-f', str(tmp_path / 'no')], input='a\nb\n', stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, universal_newlines=True)
    assert r.stdout == 'a\nb\n' and 'cannot open' in r.stderr and r.returncode != 0
