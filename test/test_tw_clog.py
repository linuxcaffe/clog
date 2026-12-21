"""tw-clog: which sections run, and that a report always gets through. A fake clog prints its arguments."""
import json
import os
import subprocess
from pathlib import Path

import pytest

TW_CLOG = Path(__file__).resolve().parent.parent / 'tw-clog'


@pytest.fixture
def run(tmp_path):
    cfg = tmp_path / '.task' / 'config'
    cfg.mkdir(parents=True)
    (cfg / 'clog.rules').write_text('')
    (tmp_path / 'bin').mkdir()

    def go(rc='', local='', args=('next',), report='next', version='1.5.0'):
        (cfg / 'clog.rc').write_text(rc)
        (cfg.parent / 'local.rc').write_text(local)
        clog = tmp_path / 'bin' / 'clog'
        if version:
            clog.write_text(f'#!/bin/sh\n[ "$1" = --version ] && {{ echo; echo "clog {version} built for x"; exit; }}\n'
                            'shift 2; echo "$@"\n')
            clog.chmod(0o755)
        r = subprocess.run([str(TW_CLOG)], input='report\n', universal_newlines=True, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE,
                           env={'HOME': str(tmp_path), 'PATH': f'{tmp_path}/bin:/usr/bin:/bin',
                                'TW_REPORT': report, 'TW_TASK_ARGS': json.dumps(list(args))})
        go.err = r.stderr
        return r.stdout.strip()
    go.cfg = cfg
    return go


OFF = 'report'       # what came in


@pytest.mark.parametrize('rc,local,args,want', [
    ('', '', ['next'], 'default next'),
    ('clog=on\n', '', ['next'], 'default next'),
    ('clog=off\n', '', ['next'], OFF),
    ('clog=off\nreport.next.clog=on\n', '', ['next'], 'default next'),
    ('clog=on\nreport.next.clog=off   # busy enough\n', '', ['next'], OFF),
    ('#report.next.clog=off\nreport.list.clog=off\n', '', ['next'], 'default next'),
    ('report.next.clog = a, b\n', '', ['next'], 'default a b'),
    ('clog=on', 'clog=off', ['next'], OFF),                                  # the station's own wins
    ('clog=on', '', ['rc.clog=off', 'next'], OFF),
    ('clog=off', '', ['next', 'rc.clog:list'], 'default list'),
    ('clog=on', '', ['rc.color=off', 'next'], OFF),
])
def test_sections(run, rc, local, args, want):
    assert run(rc, local, args) == want
    assert run.err == ''


def test_report_passes_when_something_is_missing(run):
    assert run(version=None) == OFF
    run.cfg.joinpath('clog.rules').unlink()
    assert run() == OFF


@pytest.mark.parametrize('version', ['1.3.0', '1.4.0'])
def test_a_clog_that_crashes_on_color_is_not_used(run, version):
    assert run(version=version) == OFF and 'too old' in run.err


def test_later_versions(run):
    assert run(version='1.10.0') == run(version='2.0.0') == 'default next'
