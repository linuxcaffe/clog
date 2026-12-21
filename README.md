# clog

A filter that colors text as it goes by: log files, and Taskwarrior reports.

    tail -f /var/log/something.log | clog something

`something` is a section in `~/.clogrc`, a set of rules: a pattern to look for, and what to do with it.

    something rule /severe/    --> bold line
    something rule "timed out" --> red match
    something rule /DEBUG/     --> suppress

clog was written by Paul Beckingham, author of Taskwarrior (Göteborg Bit Factory). This is a maintained fork.

## Rules

    <section> rule /<regex>/ --> <color> <action>
    <section> rule "<text>"  --> <color> <action>
    include ~/more-rules

| Action | |
|---|---|
| `match` | colors the text that matches |
| `line` | colors the whole line |
| `suppress` | hides the line |
| `blank` | puts an empty line before and after it |

Colors are Taskwarrior's: `bold red`, `underline on green`, `rgb200 on grey4`, `color245`. The regex is a POSIX
extended one. `#` starts a comment anywhere on a line.

Without a section on the command line, `default` is used. With several, their rules apply in the order given;
within a section, from top to bottom.

**Colors go on top of what's there.** `red` replaces only the foreground, `on blue` only the background, and
bold and underline add up. That holds for rules that overlap and for input that is already colored, so the
two can mean different things: a background from one rule, a foreground from another or from your theme.

A rule clog can't read is reported on stderr with its line number, and the others still apply. `man clog` has
the options.

## Taskwarrior reports, through tw

With [awesome-taskwarrior](https://github.com/linuxcaffe/awesome-taskwarrior) (tw 2.23.0 or later):

    tw -I clog

Reports run through `tw` are then colored on top of your theme, in the terminal and in
[vit](https://github.com/linuxcaffe/vit) 1.4 when you use it (vit gets its reports from `tw`). `tw next | grep …`
and scripts get plain output, as before. Taskwarrior's own `color.*` rules color whole rows; clog's can color
just the words that match, differently in each report.

| File in `~/.task/config/` | |
|---|---|
| `clog.rules` | the rules: section `default` for every report, then the section named after the report |
| `clog.rc` | which reports, and which sections |

    clog=on
    report.calendar.clog=off      # not this one
    report.list.clog=next         # default, then next's rules

`tw rc.clog=off next` leaves it out once. A station's own settings go in `~/.task/local.rc`.

If you share `~/.task` between machines, run `clog-build` once on each: it builds clog into `~/.local`. Where
clog isn't built, reports come through as they are.

## Building

    git clone --recursive https://github.com/linuxcaffe/clog.git
    cd clog && cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=~/.local
    make -C build install        # and: make -C build check (needs pytest)

Or `./clog-build`, which does that in a temporary folder. Needs git, cmake, make and a C++ compiler.

## License

MIT. Copyright 2010-2017 Paul Beckingham, Federico Hernandez; see `LICENSE`.
