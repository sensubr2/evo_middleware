#!/usr/bin/env python3
"""Cppcheck PR gate for .github/workflows/Cppcheck.yml.

Reads the Cppcheck XML results (--xml, results version 2) of the gate pass
for every changed file, and decides which findings fail the PR.

Why XML and not a "|"-separated text template:
  - File paths are XML attributes, so any character in a path (including
    "|") is safe.
  - Every location of a finding is listed: the primary location first,
    then the related ones (for example the outer condition of
    identicalInnerCondition, or the assignment behind a null pointer).
    Cppcheck 2.10 writes them in reverse call-stack order, which puts the
    primary location (the one the text output names) first.

Rules:
  - IDs in INCOMPLETE mean Cppcheck could not fully analyse the file:
    "::warning" annotation, never fails the job. If the problem is in an
    included header, the warning also names the file being checked
    ("file0"), on that file too.
  - IDs in NOTICE ("toomanyconfigs", only some #ifdef configurations were
    checked): "::notice" annotation, never fails the job.
  - "ConfigurationNotChecked" (an #ifdef configuration was skipped because
    the value of a macro is unknown): collected per file and reported as
    ONE "::notice" per file listing the skipped configurations, so partial
    coverage is visible without flooding the PR. Never fails the job.
  - With --configs: for every run (file + language) in which Cppcheck
    analysed NO configuration (for example the only configuration reaches
    an "#error", which Cppcheck 2.10 does not report without -D), a
    "::warning" says the file was not checked in that language. Counts are
    kept PER LANGUAGE: a mixed C/C++ header is checked as both, and an
    empty C run must not be hidden by a successful C++ run. No warning when
    the file has nothing to analyse in that language: Cppcheck 2.10 also
    reports no configuration for a file whose preprocessed code is empty
    (for example a header with only #defines, or a C++-only header viewed
    as C), and when an INCOMPLETE warning already explains it.
  - Only severities in GATING can fail the job ("information" is enabled
    in the gate pass only so that the lists above are seen).
  - A finding fails the job if ANY of its locations (primary or related)
    is on a line this PR added or changed. A PR that edits only the related
    line (for example the outer "if") may have introduced the finding.
    The annotation is placed on that changed line and names the primary
    location when it is elsewhere.
  - Findings are deduplicated (a header included by two changed files is
    reported once). The key includes the PRIMARY location as well as the
    matched changed line, so two distinct findings that share one changed
    related line (for example two inner conditions under one edited outer
    "if") both stay visible. All failing findings are also printed to the
    log, because GitHub shows only the first 10 error annotations of a step.

  - A results file whose name ends in ".secondary-gate.xml" or
    ".secondary.xml" comes from a header checked in its SECONDARY language
    (every non-mixed header is checked in both C and C++, see the
    workflow). Its "could not fully analyse" warnings and notices are not
    shown: a C header usually does not parse as C++ (and the other way
    round), which is expected and not a problem. Its findings:
      ".secondary-gate.xml": a file of that language in the repository
        includes the header, so the header really is compiled in that
        language; findings are gated like any other.
      ".secondary.xml": no file of that language includes the header. A
        finding may then come only from a C/C++ difference (for example
        sizeof('x') is sizeof(int) in C but 1 in C++), so a finding on a
        changed line is a "::warning" on that line, not a failure.
  - With --runs: every Cppcheck run that did not complete (timeout, crash,
    no or truncated results) makes the result FAILED, also in the summary
    table, even if every other run is clean. The workflow has already
    posted an "::error" for each one.

Usage: cppcheck_gate.py [--configs <configs.txt>] [--languages <languages.txt>]
                        [--runs <runs.txt>] [--summary <summary.md>]
                        <changed_lines.txt> <workspace> [<gate.xml>...]
  changed_lines.txt: one "path|line" per changed line (path relative to the
  repository root). It is split on the LAST "|", so a "|" in a path is safe.
  configs.txt: one "language<TAB>N<TAB>path" per Cppcheck run, N = number
  of #ifdef configurations Cppcheck actually analysed (counted from its
  --dump file); language is "c", "c++" or "-" (by file extension). The
  path comes last, so any character in it is safe.
  languages.txt: one "path<TAB>description" per analysed file, the language
  choice shown in the summary (for example "C (guessed) + C++").
  runs.txt: one "language<TAB>outcome<TAB>path" per Cppcheck gate run;
  outcome "ok", "timeout", "failed", "no results" or "bad XML". The path
  comes last, so any character in it is safe.
  No results file at all is allowed (every run failed): the summary is
  still written.
  summary.md: a Markdown table per analysed file is APPENDED here (the
  workflow passes $GITHUB_STEP_SUMMARY, shown on the run's Summary page).
Exit code: 0 = no failing finding, 1 = at least one failing finding, a
Cppcheck run that did not complete (--runs), an unreadable XML file, or an
internal error of this script (reported as an "::error" annotation, never
as a silent pass).

Other modes:
  cppcheck_gate.py --changed-lines <pr.diff>
    Prints one "path|line" per added or changed line of a "git diff -U0"
    (see parse_diff). Kept in Python, not awk, so the self-test covers it.
  cppcheck_gate.py --self-test
    Runs the built-in regression tests (condition evaluation, header kind,
    diff parsing, gate decisions, and the inputs that used to crash this
    script). Exit code 1 if any case fails. Run by the workflow whenever
    the Cppcheck setup changes, so a later edit cannot silently undo an
    earlier fix.

Second mode: cppcheck_gate.py --header-kind <header>
  Prints "c", "c++" or "mixed" for a .h/.H header, which Cppcheck 2.10
  treats as neither C nor C++.
  - "mixed": a C compiler and a C++ compiler see different code in the
    header (apart from the usual 'extern "C" {' / '}' guard lines). The
    header is read twice, once with __cplusplus undefined and once with it
    defined, following #if/#elif/#else chains whose condition is only about
    __cplusplus (other conditions are kept in both views). Such a header
    has a C part and a C++ part; one language can never cover both
    (Cppcheck drops the other branch), so the workflow checks it as BOTH.
    Also "mixed" when an #if/#elif that both compilers reach depends on the
    language but cannot be evaluated here (for example "#if __cplusplus + 0",
    or "#if IS_CPP" with IS_CPP defined differently for C and C++): the
    views then look the same although the compilers may take different
    branches, so the header is checked fully in both languages.
  - Otherwise "c" or "c++" from the language guess. Only real C++
    constructs count. Line splices, comments, string literals, preprocessor
    lines (#define bodies included) and "#if 0" blocks are removed first,
    so C headers that use "class" as an ordinary name (a struct field, a
    macro parameter, a word in a comment) stay C. The workflow checks every
    such header in BOTH languages; the guess only decides which language is
    primary (whose warnings are shown). The other language's findings fail
    the PR when a file of that language includes the header, and are shown
    as warnings otherwise, so a wrong guess can no longer hide a C++ (or C)
    defect.
"""
import os
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

INCOMPLETE = {
    "unknownMacro", "syntaxError", "internalAstError", "cppcheckError",
    "internalError", "noValidConfiguration", "preprocessorErrorDirective",
    # Also "could not fully analyse": Cppcheck 2.10 raises these as internal
    # errors (lib/errortypes.cpp) and reports them with severity "error"
    # (lib/cppcheck.cpp). Without them here, one on a changed line would
    # fail the PR as if it were a defect, and one elsewhere would be ignored.
    "instantiationError", "cppcheckLimit",
    # Partial analysis reported at severity "information" in 2.10:
    # templateRecursion (lib/templatesimplifier.cpp: template instantiation
    # stops) and class_X_Y (lib/tokenize.cpp: "class X Y {" not handled).
    "templateRecursion", "class_X_Y",
}
NOTICE = {"toomanyconfigs"}
# Skipped #ifdef configurations, aggregated into one notice per file.
SKIPPED_CONFIG = "ConfigurationNotChecked"
# At most this many configuration names are listed in one notice.
MAX_LISTED = 5
GATING = {"error", "warning", "performance", "portability"}


def escape_data(text):
    """Escape an annotation message (GitHub workflow command rules)."""
    return text.replace("%", "%25").replace("\r", "%0D").replace("\n", "%0A")


def escape_prop(text):
    """Escape an annotation property such as file= (also ":" and ",")."""
    return escape_data(text).replace(":", "%3A").replace(",", "%2C")


def annotate(level, path, line, text):
    """Print a GitHub annotation; file-only or plain when there is no line."""
    if not path:
        print(f"::{level}::{escape_data(text)}")
    elif not line:
        print(f"::{level} file={escape_prop(path)}::{escape_data(text)}")
    else:
        print(f"::{level} file={escape_prop(path)},line={line}::{escape_data(text)}")


def rel_path(path, workspace):
    """Normalise a Cppcheck path ("src/../inc/x.h" -> "inc/x.h") relative to
    the repository root, to match the git diff paths."""
    full = path if os.path.isabs(path) else os.path.join(workspace, path)
    return os.path.relpath(os.path.normpath(full), workspace).replace(os.sep, "/")


def load_configs(path):
    """Read "language<TAB>N<TAB>path" lines into {(path, language): N}."""
    totals = {}
    with open(path, encoding="utf-8", errors="surrogateescape") as fh:
        for raw in fh:
            parts = raw.rstrip("\n").split("\t", 2)
            if len(parts) == 3 and parts[1].isdigit():
                key = (parts[2], parts[0])
                totals[key] = totals.get(key, 0) + int(parts[1])
    return totals


def load_pairs(path):
    """Read "path|number" lines; split on the LAST "|" (paths may hold "|")."""
    pairs = []
    with open(path, encoding="utf-8", errors="surrogateescape") as fh:
        for raw in fh:
            raw = raw.rstrip("\n")
            if "|" not in raw:
                continue
            file_part, num_part = raw.rsplit("|", 1)
            if num_part.isdigit():
                pairs.append((file_part, int(num_part)))
    return pairs


def load_languages(path):
    """Read "path<TAB>description" lines into {path: description}."""
    result = {}
    with open(path, encoding="utf-8", errors="surrogateescape") as fh:
        for raw in fh:
            parts = raw.rstrip("\n").split("\t", 1)
            if len(parts) == 2:
                result[parts[0]] = parts[1]
    return result


def load_runs(path):
    """Read "language<TAB>outcome<TAB>path" lines into [(path, language, outcome)]."""
    runs = []
    with open(path, encoding="utf-8", errors="surrogateescape") as fh:
        for raw in fh:
            parts = raw.rstrip("\n").split("\t", 2)
            if len(parts) == 3:
                runs.append((parts[2], parts[0], parts[1]))
    return runs


def _int_attr(value):
    """An XML line attribute as int; anything unexpected becomes 0 (file
    level) instead of crashing the gate."""
    try:
        return int(value or 0)
    except ValueError:
        return 0


def main(argv):
    options = {"--configs": None, "--languages": None, "--runs": None, "--summary": None}
    while argv and argv[0] in options and len(argv) >= 2:
        options[argv[0]], argv = argv[1], argv[2:]
    configs_file, languages_file = options["--configs"], options["--languages"]
    runs_file, summary_file = options["--runs"], options["--summary"]
    # Zero results files is allowed: if every Cppcheck run failed, the
    # workflow still calls the gate so that the summary is written and says
    # FAILED (third Copilot comment on 6d05278).
    if len(argv) < 2:
        print("usage: cppcheck_gate.py [--configs <configs.txt>] [--languages <languages.txt>] "
              "[--runs <runs.txt>] [--summary <summary.md>] <changed_lines.txt> <workspace> [<gate.xml>...]",
              file=sys.stderr)
        return 2
    changed = set(load_pairs(argv[0]))
    workspace = os.path.abspath(argv[1])

    failing, incomplete, notices = {}, set(), set()
    # Findings on changed lines from a secondary language that no file of
    # that language includes: shown as warnings, not failures (see below).
    advisory = {}
    # path -> set of skipped configuration names (ConfigurationNotChecked)
    skipped = {}
    # Summary counters: path -> set of distinct gating findings (by primary
    # location), whatever line they are on.
    all_findings = {}
    status = 0
    for xml_file in argv[2:]:
        # Results of a header's SECONDARY language: its warnings and notices
        # are expected noise (a C header usually does not parse as C++ and
        # the other way round), so they are not shown. Its findings:
        #   ".secondary-gate.xml": a file of that language includes the
        #     header (the workflow checks with "git grep"), so the header IS
        #     compiled in that language: findings fail the PR like any other.
        #   ".secondary.xml": no file of that language includes it. Some
        #     code is valid in C but not in C++ (for example sizeof('x') is
        #     sizeof(int) in C but 1 in C++, so "char b[sizeof('x')]; b[1]=0;"
        #     is an out-of-bounds write only in C++). Failing a C-only header
        #     on such a finding would be a false failure, so a finding on a
        #     changed line is a "::warning" on that line instead: still
        #     visible, but it does not fail the PR (second Copilot comment on
        #     6d05278).
        secondary_gate = xml_file.endswith(".secondary-gate.xml")
        secondary = secondary_gate or xml_file.endswith(".secondary.xml")
        lang_match = re.search(r"\.(c|c\+\+)\.secondary(?:-gate)?\.xml$", xml_file)
        secondary_label = {"c": "C", "c++": "C++"}.get(lang_match.group(1) if lang_match else "", "the other language")
        try:
            root = ET.parse(xml_file).getroot()
        except (ET.ParseError, OSError) as exc:
            # A truncated or missing results file means the run did not finish.
            annotate("error", "", 0, f"Cannot read Cppcheck results {xml_file}: {exc}")
            status = 1
            continue
        for err in root.iter("error"):
            err_id = err.get("id", "")
            sev = err.get("severity", "")
            msg = err.get("msg", "")
            locs = [(rel_path(l.get("file", ""), workspace), _int_attr(l.get("line")), l.get("info", ""))
                    for l in err.findall("location") if l.get("file")]
            primary = locs[0] if locs else ("", 0, "")

            if secondary and (err_id in INCOMPLETE or err_id in NOTICE or err_id == SKIPPED_CONFIG):
                continue
            if err_id in INCOMPLETE:
                # "file0" is the file being checked. When the problem is in an
                # included header, say so, and warn on the checked file too:
                # its analysis stopped although the header is not in the PR.
                file0 = rel_path(err.get("file0"), workspace) if err.get("file0") else ""
                if file0 and file0 != primary[0]:
                    incomplete.add((primary[0], primary[1],
                                    f"Cppcheck could not fully analyse this file (while checking {file0}): {msg} [{err_id}]"))
                    incomplete.add((file0, 0,
                                    f"Cppcheck could not fully analyse this file because of a problem in "
                                    f"{primary[0]}:{primary[1]}: {msg} [{err_id}]"))
                else:
                    incomplete.add((primary[0], primary[1], f"Cppcheck could not fully analyse this file: {msg} [{err_id}]"))
                continue
            if err_id in NOTICE:
                notices.add((primary[0], primary[1], f"Cppcheck checked only some configurations of this file: {msg} [{err_id}]"))
                continue
            if err_id == SKIPPED_CONFIG:
                # Message: "Skipping configuration 'X' since the value of 'X'
                # is unknown. ..." -> keep the configuration name X.
                m = re.search(r"Skipping configuration '([^']*)'", msg)
                skipped.setdefault(primary[0], set()).add(m.group(1) if m else msg)
                continue
            if sev not in GATING:
                continue
            all_findings.setdefault(primary[0], set()).add((err_id, msg, primary[1]))

            # First location (primary first) that is on a changed line.
            hit = next((loc for loc in locs if (loc[0], loc[1]) in changed), None)
            if hit is None:
                continue
            text = f"{sev}: {msg} [{err_id}]"
            if hit[:2] != primary[:2]:
                where = primary[1] if primary[0] == hit[0] else f"{primary[0]}:{primary[1]}"
                note = f" ({hit[2]})" if hit[2] else ""
                text += f" - reported at line {where}; this changed line is a related location{note}"
            # Deduplication key: changed line + finding + PRIMARY location.
            # Without the primary location, two distinct findings sharing one
            # changed related line would overwrite each other.
            key = (hit[0], hit[1], err_id, msg, primary[0], primary[1])
            if secondary and not secondary_gate:
                advisory[key] = (hit[0], hit[1],
                                 f"Found only when this header is checked as {secondary_label}, and no "
                                 f"{secondary_label} file in the repository includes it, so this does not fail "
                                 f"the PR: {text}")
                continue
            failing[key] = text

    # Files for which Cppcheck analysed no configuration at all (for example
    # the only configuration reaches an "#error"; Cppcheck 2.10 hides #error
    # without -D and reports noValidConfiguration only for 2+ configurations).
    # Counts are kept per (file, language): a mixed header has a C run and a
    # C++ run, and an empty C run must not be hidden by a C++ run that
    # analysed something (and the other way round).
    # A single-language file that already has an INCOMPLETE warning is
    # skipped: that warning already says the file was not fully analysed.
    # A MIXED header is never skipped this way: INCOMPLETE diagnostics carry
    # no language, so a warning from its C run (for example unknownMacro)
    # must not hide that its C++ run analysed nothing (and the other way
    # round).
    configs = load_configs(configs_file) if configs_file else {}
    if configs_file:
        explained = {p for p, _, _ in incomplete}
        mixed_paths = {p for p, lang in configs if lang == "c" and (p, "c++") in configs}
        for (path, lang), count in sorted(configs.items()):
            if count or (path in explained and path not in mixed_paths):
                continue
            view = lang if lang in ("c", "c++") else language_of(path)
            # Nothing to analyse in this language (only #defines, or code
            # that this language does not compile): no warning.
            if not has_code(os.path.join(workspace, path), view):
                continue
            as_lang = f" when checked as {lang.upper() if lang == 'c' else 'C++'}" if lang in ("c", "c++") else ""
            incomplete.add((path, 0,
                            f"Cppcheck analysed no #ifdef configuration of this file{as_lang} (for example an "
                            "#error was reached, or every configuration failed to parse), so it was not checked "
                            "[noConfigurationAnalysed]"))

    # Report-only findings of a secondary language: a warning on the changed
    # line, unless the same finding already fails the PR from another run.
    # Added after the check above, so they do not count as an explanation
    # for a run that analysed no configuration.
    # They are also counted in the log line and the summary (Copilot review
    # on abe6b5d, G6): before, the log said "No findings on lines changed by
    # this PR" and the table showed 0 although a warning was shown on a
    # changed line.
    advisory_shown = {}
    for key, warning in advisory.items():
        if key not in failing:
            incomplete.add(warning)
            advisory_shown[key] = warning

    # Cppcheck runs that did not complete (the workflow has already posted
    # an "::error" for each one). Counted here too, so that the result and
    # the summary say FAILED even if every other run is clean.
    runs = load_runs(runs_file) if runs_file else []
    failed_runs = [(path, lang, outcome) for path, lang, outcome in runs if outcome != "ok"]

    # One notice per file for skipped configurations (file-level, no line).
    for path, names in sorted(skipped.items()):
        listed = sorted(names)
        shown = ", ".join(listed[:MAX_LISTED])
        more = f" and {len(listed) - MAX_LISTED} more" if len(listed) > MAX_LISTED else ""
        notices.add((path, 0, f"Cppcheck skipped {len(listed)} #ifdef configuration(s) of this file because "
                              f"the macro values are unknown: {shown}{more} [{SKIPPED_CONFIG}]"))
    for path, line, text in sorted(notices):
        annotate("notice", path, line, text)
    for path, line, text in sorted(incomplete):
        annotate("warning", path, line, text)
    if failing:
        print("Findings on lines changed by this PR:")
        for (path, line, _, _, _, _), text in sorted(failing.items()):
            print(f"  {path}:{line}: {text}")
            annotate("error", path, line, text)
        status = 1
    if failed_runs:
        listed = ", ".join(f"{path} ({'C' if lang == 'c' else 'C++' if lang == 'c++' else 'by extension'}: {outcome})"
                           for path, lang, outcome in failed_runs[:MAX_LISTED])
        more = f" and {len(failed_runs) - MAX_LISTED} more" if len(failed_runs) > MAX_LISTED else ""
        print(f"{len(failed_runs)} Cppcheck run(s) did not complete, so not every changed file was checked "
              f"(see the errors above): {listed}{more}")
        status = 1
    if not failing and status == 0:
        # The exact sentence "No findings on lines changed by this PR." is
        # kept when there are no warning-only findings: the workflow's smoke
        # test looks for it.
        if advisory_shown:
            print(f"No failing findings on lines changed by this PR ({len(advisory_shown)} found only in a "
                  "header's secondary language, shown as warnings).")
        else:
            print("No findings on lines changed by this PR.")

    if summary_file:
        write_summary(summary_file, configs, load_languages(languages_file) if languages_file else {},
                      all_findings, failing, incomplete, notices, failed_runs, status, advisory_shown)
    return status


def write_summary(summary_file, configs, languages, all_findings, failing, incomplete, notices, failed_runs, status,
                  advisory_shown=None):
    """Append a Markdown table to the job summary: per analysed file, the
    language(s) used, the #ifdef configurations analysed, the findings
    (in total and on changed lines), warnings, notices, and the Cppcheck
    runs that did not complete. A reviewer sees at a glance what was really
    checked, without reading the log. A failed run makes the result FAILED
    and is named in its row, so a file that was not checked can never look
    clean (zero findings) in the table."""
    run_problems = {}
    for path, lang, outcome in failed_runs:
        label = {"c": "C", "c++": "C++"}.get(lang, "by extension")
        run_problems.setdefault(path, []).append(f"{label}: {outcome}")
    files = sorted({p for p, _ in configs} | set(languages) | set(run_problems))
    configs_text = {}
    for (path, lang), count in configs.items():
        label = {"c": "C", "c++": "C++"}.get(lang, "by extension")
        configs_text.setdefault(path, []).append(f"{label}: {count}")
    on_changed = {}
    for (path, _line, _id, _msg, _p, _pl) in failing:
        on_changed[path] = on_changed.get(path, 0) + 1
    # Warning-only findings on changed lines (secondary language, no
    # includer): their own column, so they are visible but clearly not
    # failures (G6).
    advisory_shown = advisory_shown or {}
    on_changed_warn = {}
    for (path, _line, _id, _msg, _p, _pl) in advisory_shown:
        on_changed_warn[path] = on_changed_warn.get(path, 0) + 1
    warnings, notes = {}, {}
    for path, _line, _text in incomplete:
        warnings[path] = warnings.get(path, 0) + 1
    for path, _line, _text in notices:
        notes[path] = notes.get(path, 0) + 1

    def cell(text):
        return str(text).replace("|", "\\|")

    not_completed = f", {len(failed_runs)} Cppcheck run(s) did not complete" if failed_runs else ""
    warning_only = (f", {len(advisory_shown)} warning-only finding(s) on changed lines (secondary language)"
                    if advisory_shown else "")
    lines = ["## Cppcheck PR gate", "",
             f"Result: **{'FAILED' if status else 'passed'}** - {len(failing)} finding(s) on lines changed by this PR"
             f"{warning_only}{not_completed}.", "",
             "| File | Checked as | #ifdef configurations analysed | Findings (error/warning/performance/portability) "
             "| On changed lines (fail) | On changed lines (warning only) | Warnings | Notices | Runs not completed |",
             "|---|---|---|---|---|---|---|---|---|"]
    for path in files:
        lines.append("| " + " | ".join(cell(x) for x in (
            path, languages.get(path, "by extension"), ", ".join(sorted(configs_text.get(path, ["-"]))),
            len(all_findings.get(path, ())), on_changed.get(path, 0), on_changed_warn.get(path, 0),
            warnings.get(path, 0), notes.get(path, 0), ", ".join(run_problems.get(path, ["-"])))) + " |")
    with open(summary_file, "a", encoding="utf-8") as fh:
        fh.write("\n".join(lines) + "\n\n")


# ---------------------------------------------------------------------------
# Header language guess
# ---------------------------------------------------------------------------

def remove_splices(text):
    """Join "\\"-continued lines first, as the C preprocessor does (phase 2),
    so a "//" comment or a #define body continues onto the next line."""
    return re.sub(r"\\[ \t]*\r?\n", "", text)


# Start of a C++11 raw string literal after its opening quote: the
# delimiter (at most 16 characters, no parentheses, backslash, quote or
# white space) and "(".
_RAW_DELIM = re.compile(r'([^()\\\s"]{0,16})\(')


def _raw_string_end(text, i):
    """If the '"' at text[i] opens a C++11 raw string (R"delim( ... )delim",
    optionally with a u8/u/U/L prefix before the R, which must not be the
    end of a longer name), return the index just after its closing quote
    (len(text) if it is not closed); otherwise None. An inline-assembly
    constraint such as "R"(x) is not one: there the R is INSIDE an ordinary
    string, which is consumed as a whole before its closing quote is seen."""
    if i == 0 or text[i - 1] != "R":
        return None
    p = i - 1
    if text[max(0, p - 2):p] == "u8":
        p -= 2
    elif p >= 1 and text[p - 1] in "uUL":
        p -= 1
    if p > 0 and (text[p - 1].isalnum() or text[p - 1] == "_"):
        return None
    m = _RAW_DELIM.match(text, i + 1)
    if not m:
        return None
    end = text.find(")" + m.group(1) + '"', m.end())
    return len(text) if end < 0 else end + len(m.group(1)) + 2


def strip_code(text, keep_strings):
    """Remove comments (and string/char literals unless keep_strings).
    A block comment becomes ONE space, as in the C preprocessor (phase 3):
    "a/**/b" stays two tokens, and a multi-line comment inside a #define
    does not split the directive.
    C++11 raw strings (R"delim( ... )delim") are always replaced by "" and
    the line breaks they contain (Copilot Balanced review on 4a2ab88).
    Before, they were read as ordinary strings, which end at the first
    inner '"': in R"({"path":"/*"})" the "/*" then started a comment that
    hid the code after it (a real #include was missed), and the lines of a
    multi-line raw string were read as code (an "#include" or "#define"
    inside one counted). Their line breaks are kept, so line positions do
    not change."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        raw_end = _raw_string_end(text, i) if c == '"' else None
        if raw_end is not None:                          # C++11 raw string
            out.append('""' + "\n" * text.count("\n", i, raw_end))
            i = raw_end
        elif c == "/" and nxt == "/":                    # // comment
            while i < n and text[i] != "\n":
                i += 1
        elif c == "/" and nxt == "*":                    # /* comment */
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(" ")
            i = j
        elif c in "\"'":                                 # string / char literal
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            # Step past the closing quote only if it is really there. An
            # unclosed quote (for example "isn't" in "#if 0" text) ends at
            # the end of the line, and the newline is KEPT: otherwise the
            # next line (an "#endif") would be joined to this one and lost.
            if j < n and text[j] == c:
                j += 1
            j = min(j, n)
            out.append(text[i:j] if keep_strings else c + c)
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


# ---------------------------------------------------------------------------
# Does a file of a given language include a header? (sixth Copilot comment on
# a3f17db) The workflow checks a header in BOTH languages; the findings of
# its SECONDARY language fail the PR only if a file of that language
# includes the header, because the header is then really compiled in that
# language (see the workflow). This used to be one "git grep" in the
# workflow, which also matched "#include" lines inside /* ... */ comments
# (for example engine/psclite/psclitecwrapper/src/catalogcwrapper.cpp line
# 22), so a C-only header could be failed on a C++-only finding. Now
# "git grep" only finds CANDIDATE files fast, and each candidate is checked
# again here with comments removed.
# Copilot review on abe6b5d:
#   G2  the candidate search looks for the file NAME only (git grep -F), not
#       for a whole "#include" line: a comment between "#include" and the
#       name ("#include /* c */ "x.h"") or before the "#"
#       ("/* API */ #include "x.h"") made a real includer invisible, and its
#       language's findings were downgraded to warnings;
#   G7  an "#include" inside "#if 0" (or "#if false") does not count, for
#       example xtv/msp/MSP_Tester/stubs.cpp, whose includes are all inside
#       "#if 0". Branches with any other condition are kept, so an include
#       under an unknown condition still counts (errs towards gating);
#   G1  an include through a macro counts: "#include FT_ADVANCES_H" when a
#       file in the repository has "#define FT_ADVANCES_H <freetype/
#       ftadvanc.h>" (harfbuzz's hb-ft.cc with freetype's ftheader.h). One
#       level of macro only.
# ---------------------------------------------------------------------------

def source_includes_header(text, name, macros=()):
    """Whether source code directly includes a header with this basename,
    as "#include "dir/name.h"", "#include <name.h>", or "#include MACRO"
    for one of `macros` (macros defined as this header's name, see
    has_includer). Comments are removed first (strip_code), so an
    "#include" inside a comment does not count; string literals are kept,
    so a quoted include path is still seen. Lines inside "#if 0" blocks are
    removed (drop_preprocessor without a language evaluates only "0" and
    "false"; every other branch is kept). The file name is matched exactly
    (re.escape), with any directory in front."""
    targets = [r'[<"]([^<>"]*/)?' + re.escape(name) + r'[>"]']
    targets += [re.escape(m) + r"\b" for m in sorted(macros)]
    pattern = re.compile(r'^[ \t]*#[ \t]*include[ \t]*(?:' + "|".join(targets) + ")", re.MULTILINE)
    code = drop_preprocessor(strip_code(remove_splices(text), keep_strings=True), keep_includes=True)
    return pattern.search(code) is not None


def include_macros(text, name):
    """Macros that this source file defines as the header's name:
    "#define NAME <dir/header.h>" or "#define NAME "header.h"", used
    elsewhere as "#include NAME" (G1).
    The file is read like an includer (Copilot Lite review on a2c56a4):
    line splices are joined, comments removed and "#if 0" blocks dropped
    BEFORE the #define lines are read, and only #defines the preprocessor
    reaches count. Before, raw text lines were matched, so a "#define" that
    exists only inside a /* ... */ comment counted (a C-only header could
    then fail on a C++-only finding), while "#define X /* c */ <x.h>" and a
    "#define X \" continued on the next line did not (a real includer was
    missed and its findings became warnings)."""
    events = []
    drop_preprocessor(strip_code(remove_splices(text), keep_strings=True), None, events)
    value = re.compile(r'\s*[<"]([^<>"]*/)?' + re.escape(name) + r'[>"]\s*$')
    macros = set()
    for kind, _pos, directive, _val in events:
        if kind != "define":
            continue
        m = _DEFINE.match(directive)
        if m and m.group(1) == "define" and value.match(m.group(3)):
            macros.add(m.group(2))
    return macros


def _read_source(path):
    """A candidate source file as text. "utf-8-sig" drops a UTF-8
    byte-order mark (J1, second Copilot Balanced review on 2578694): with
    plain "utf-8" the mark stayed in front of the first "#", so an
    "#include" or "#define" on line 1 of such a file was not seen, a real
    includer was missed, and its findings became warnings. The header
    language code already reads files this way."""
    with open(path, encoding="utf-8-sig", errors="surrogateescape") as fh:
        return fh.read()


def _git_grep_failed(code):
    """True if "git grep" did not complete: any exit code other than 0
    (matches) or 1 (no match). This includes a NEGATIVE code, which Python
    reports when the process was killed by a signal (J2, second Copilot
    Balanced review on 2578694). Before, the macro step only tested
    "code > 1", so a killed "git grep" (for example -9) went on with
    partial output and could miss a macro, turning findings into warnings."""
    return code not in (0, 1)


def _git_grep(args):
    """Run "git grep" with `args`; return (exit code, stdout bytes)."""
    result = subprocess.run(["git", "grep"] + args, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False)
    return result.returncode, result.stdout


def has_includer(lang, header):
    """Whether any tracked source file of this language includes the header:
    ".c" files for "c"; ".cpp .cc .cxx .C .hpp .hh .hxx .H" files for "c++".
    Matched by file name, so a header with the same name elsewhere also
    counts (this errs towards gating). Includes through another header are
    not followed.
    Fail-safe: if "git grep" itself fails (exit code above 1) or a candidate
    file cannot be read, the answer is True, so the findings stay gated
    instead of being silently downgraded to warnings. (The workflow also
    treats a crash of this script as True.)
    Steps: (1) macros that name the header, from any file in the repository
    that contains both the header's name and "define" (read with
    include_macros, G1); (2) candidate files of this language that contain the header's
    name or one of those macros, as plain text (git grep -F, G2); (3) each
    candidate is checked with source_includes_header (comments and "#if 0"
    blocks removed, G7)."""
    name = os.path.basename(header)
    suffixes = ["*.c"] if lang == "c" else ["*.cpp", "*.cc", "*.cxx", "*.C",
                                            "*.hpp", "*.hh", "*.hxx", "*.H"]
    # (1) Macros that name the header. Candidate files contain both the
    #     header's name and "define" anywhere (--all-match: per file, so a
    #     "#define X \" continued on the next line is not missed);
    #     plain-text search (-F), so no regular expression escaping is
    #     needed for git. Each candidate is then read with include_macros
    #     (comments, splices and "#if 0" handled). A file that cannot be
    #     read gives True (fail-safe, as below).
    code, out = _git_grep(["-lIzF", "--all-match", "-e", name, "-e", "define"])
    if _git_grep_failed(code):
        return True
    macros = set()
    for path in out.split(b"\0"):
        if not path:
            continue
        try:
            macros |= include_macros(_read_source(path), name)
        except OSError:
            return True
    # (2) Candidates of this language: the name or a macro, as plain text.
    patterns = []
    for word in [name] + sorted(macros):
        patterns += ["-e", word]
    code, out = _git_grep(["-IlzF"] + patterns + ["--"] + suffixes)
    if _git_grep_failed(code):
        return True
    if code == 1:
        return False
    # (3) A real, active #include in a candidate.
    for path in out.split(b"\0"):
        if not path:
            continue
        try:
            if source_includes_header(_read_source(path), name, macros):
                return True
        except OSError:
            return True
    return False


_IF = re.compile(r"if(?:n?def)?\b")
_ELIF = re.compile(r"elif\b")
_ELSE = re.compile(r"else\b")
_ENDIF = re.compile(r"endif\b")
_DEFINE = re.compile(r"(define|undef)\s+([A-Za-z_]\w*)(.*)$")
_WORD = re.compile(r"[A-Za-z_]\w*")
# Predefined macros whose value depends on the language Cppcheck uses here:
# __cplusplus (201103 for headers checked as C++, see the workflow's shim)
# and __STDC_VERSION__ (predefined by Cppcheck 2.10 for C, cleared by the
# shim for C++). Always treated as language-dependent.
_LANG_BUILTINS = frozenset({"__cplusplus", "__STDC_VERSION__"})


def eval_condition(directive, lang):
    """Value of an #if/#ifdef/#ifndef/#elif condition: True, False or None
    (unknown). Only "0"/"false" and conditions that are ONLY about
    __cplusplus are evaluated; __cplusplus is defined for lang "c++" and
    undefined for lang "c". With lang None, only "0"/"false" is evaluated."""
    m = re.match(r"(ifdef|ifndef|if|elif)\b\s*(.*)$", directive)
    if not m:
        return None
    kind, expr = m.group(1), m.group(2).strip()
    if kind in ("if", "elif") and re.fullmatch(r"(?:0|false)", expr):
        return False
    if lang not in ("c", "c++"):
        return None
    cxx = lang == "c++"
    if kind in ("ifdef", "ifndef"):
        if expr != "__cplusplus":
            return None
        return cxx if kind == "ifdef" else not cxx
    # Evaluated as the C preprocessor does: integer values and C operator
    # precedence (see _eval_value). Anything that cannot be evaluated safely
    # is unknown (None), and the code it controls is kept in both views.
    # Crash-proofing: real #if lines are short, so a very long expression is
    # left unknown, and a pathological one (for example thousands of nested
    # "!" or parentheses) that still exceeds Python's recursion limit is
    # unknown too, instead of crashing the gate.
    if len(expr) > _MAX_EXPR_LEN:
        return None
    try:
        value = _eval_value(expr, cxx)
    except (RecursionError, ValueError):
        return None
    return None if value is None else bool(value)


# Value of __cplusplus in each view. These are the values Cppcheck itself
# uses in this workflow, so the C/C++ views match what is actually analysed:
# C++ is analysed as C++11 (--std=c++11, and the "#define __cplusplus
# 201103L" include for headers checked as C++), so __cplusplus is 201103
# there; in C it is undefined, which a preprocessor expression treats as 0.
# (The project's gcc 4.x compilers may use 199711L by default; a branch for
# a newer standard than C++11 is not analysed either way.)
_CPLUSPLUS_CXX = 201103

# Longest #if expression that is evaluated (see eval_condition).
_MAX_EXPR_LEN = 2000

_DEFINED = re.compile(r"defined\s*(?:\(\s*([A-Za-z_]\w*)\s*\)|([A-Za-z_]\w*))")
_INT = re.compile(r"(0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*")


def _strip_outer_parens(expr):
    """Remove parentheses that wrap the WHOLE expression ("(a) && (b)" is
    left as it is)."""
    expr = expr.strip()
    while len(expr) >= 2 and expr.startswith("(") and expr.endswith(")"):
        depth = 0
        for i, char in enumerate(expr):
            if char == "(":
                depth += 1
            elif char == ")":
                depth -= 1
                if depth == 0 and i != len(expr) - 1:
                    return expr
        expr = expr[1:-1].strip()
    return expr


def _split_balanced(expr, operator):
    """Split expr on a top-level operator, ignoring operators in parentheses."""
    parts = []
    start = 0
    depth = 0
    i = 0
    while i < len(expr):
        char = expr[i]
        if char == "(":
            depth += 1
        elif char == ")":
            depth -= 1
        elif depth == 0 and expr.startswith(operator, i):
            parts.append(expr[start:i].strip())
            i += len(operator)
            start = i
            continue
        i += 1
    parts.append(expr[start:].strip())
    return parts


def _has_unsupported_operator(expr):
    """True if expr has, outside parentheses, an operator this evaluator does
    not handle: bitwise "| & ^ ~", shifts "<< >>", arithmetic "+ - * / %",
    or the conditional "?:". Such an expression is left unknown."""
    depth = 0
    for i, char in enumerate(expr):
        if char == "(":
            depth += 1
        elif char == ")":
            depth -= 1
        elif depth == 0:
            if char in "|&^~?:+-*/%":
                return True
            if expr.startswith("<<", i) or expr.startswith(">>", i):
                return True
    return False


def _split_last_binary(expr, operators):
    """Split expr at the LAST top-level occurrence of one of the binary
    `operators` (C evaluates these left to right), so "a == b == c" is
    "(a == b) == c". Returns (left, operator, right) or None.
    Longer operators are listed first, so "<=" is not read as "<"; "!="
    is never read as the unary "!"."""
    depth = 0
    found = None
    i = 0
    while i < len(expr):
        char = expr[i]
        if char == "(":
            depth += 1
        elif char == ")":
            depth -= 1
        elif depth == 0 and i > 0:
            for op in operators:
                if expr.startswith(op, i):
                    found = (i, op)
                    i += len(op) - 1
                    break
        i += 1
    if found is None:
        return None
    pos, op = found
    left, right = expr[:pos].strip(), expr[pos + len(op):].strip()
    if not left or not right:
        return None
    return left, op, right


_COMPARE = {
    "==": lambda a, b: a == b, "!=": lambda a, b: a != b,
    "<=": lambda a, b: a <= b, ">=": lambda a, b: a >= b,
    "<": lambda a, b: a < b, ">": lambda a, b: a > b,
}


def _split_conditional(expr):
    """Split "cond ? a : b" at the FIRST top-level "?" and its matching ":"
    (nested conditionals in "a" are skipped by counting "?" and ":"; "b"
    may itself be a conditional, as "?:" groups right to left). Returns
    (cond, a, b) or None if expr has no top-level conditional."""
    depth = 0
    question = None
    pending = 0
    for i, char in enumerate(expr):
        if char == "(":
            depth += 1
        elif char == ")":
            depth -= 1
        elif depth == 0 and char == "?":
            if question is None:
                question = i
            else:
                pending += 1
        elif depth == 0 and char == ":" and question is not None:
            if pending:
                pending -= 1
            else:
                cond, a, b = expr[:question].strip(), expr[question + 1:i].strip(), expr[i + 1:].strip()
                return (cond, a, b) if cond and a and b else None
    return None


def _eval_value(expr, cxx):
    """Integer value of a preprocessor expression in the C (cxx False) or
    C++ (cxx True) view, or None if it cannot be evaluated safely.
    C precedence, lowest first: "?:", then "||", "&&", then "==" "!=",
    then "< <= > >=", then unary "!". This matters: "!__cplusplus == 1"
    is "(!__cplusplus) == 1" (true in C, false in C++), not
    "!(__cplusplus == 1)"; and "c ? 1 : 0 && 0" is "c ? 1 : (0 && 0)".
    Operands: defined(X), __cplusplus, integer literals. Any other macro
    (its value is unknown here) and any other operator make the result
    unknown."""
    expr = _strip_outer_parens(expr)
    if not expr:
        return None
    # Macro expansion is outside this evaluator's scope. Do not fold a
    # condition containing an unexpanded macro as though it were a scalar:
    # macro expansion can introduce operators with different precedence.
    # `defined(...)` remains evaluable as a scalar below.
    without_literals = _INT.sub("", expr)
    without_defined = _DEFINED.sub("", without_literals)
    if any(word != "__cplusplus" for word in _WORD.findall(without_defined)):
        return None

    # "?:" has the LOWEST precedence (below "||" and "&&"), so it must be
    # split first: otherwise "defined(__cplusplus) ? 1 : 0 && 0" would be
    # split at "&&" and give 0 in C++ instead of 1. With an unknown
    # condition the result is known only if both branches give the same
    # value.
    conditional = _split_conditional(expr)
    if conditional:
        cond, a, b = conditional
        c = _eval_value(cond, cxx)
        if c is None:
            va, vb = _eval_value(a, cxx), _eval_value(b, cxx)
            return va if va is not None and va == vb else None
        return _eval_value(a if c != 0 else b, cxx)

    # "||": 1 if any part is non-zero, 0 if all parts are 0, else unknown.
    parts = _split_balanced(expr, "||")
    if len(parts) > 1:
        values = [_eval_value(part, cxx) for part in parts]
        if any(v is not None and v != 0 for v in values):
            return 1
        if all(v == 0 for v in values if v is not None) and None not in values:
            return 0
        return None

    # "&&": 0 if any part is 0, 1 if all parts are non-zero, else unknown.
    parts = _split_balanced(expr, "&&")
    if len(parts) > 1:
        values = [_eval_value(part, cxx) for part in parts]
        if any(v is not None and v == 0 for v in values):
            return 0
        if None not in values:
            return 1
        return None

    if _has_unsupported_operator(expr):
        return None

    # Equality, then relational (both bind tighter than "&&", looser than "!").
    for operators in (("==", "!="), ("<=", ">=", "<", ">")):
        split = _split_last_binary(expr, operators)
        if split:
            left, op, right = split
            a, b = _eval_value(left, cxx), _eval_value(right, cxx)
            if a is None or b is None:
                return None
            return int(_COMPARE[op](a, b))

    # Unary "!" binds tightest: "!X" is 1 if X is 0.
    if expr.startswith("!"):
        value = _eval_value(expr[1:], cxx)
        return None if value is None else int(value == 0)

    return _eval_operand(expr, cxx)


def _eval_operand(term, cxx):
    """Value of a single operand: defined(X), __cplusplus or an integer
    literal. Anything else (another macro) is unknown (None)."""
    term = _strip_outer_parens(term)
    m = _DEFINED.fullmatch(term)
    if m:
        name = m.group(1) or m.group(2)
        if name == "__cplusplus":
            return int(cxx)
        return None
    if term == "__cplusplus":
        return _CPLUSPLUS_CXX if cxx else 0
    m = _INT.fullmatch(term)
    if m:
        digits = m.group(1)
        if digits[:2] in ("0x", "0X"):
            return int(digits, 16)
        if len(digits) > 1 and digits.startswith("0"):
            # Octal. An invalid octal literal such as "09" is not a valid
            # number for the preprocessor either: unknown, not a crash.
            if any(d in "89" for d in digits):
                return None
            return int(digits, 8)
        return int(digits)
    return None

def drop_preprocessor(text, lang=None, events=None, keep_includes=False):
    """Remove preprocessor lines and the code in branches that are not
    compiled: "#if 0" blocks, and (with lang "c" or "c++") the branches of
    conditions that are only about __cplusplus. #if/#elif/#else chains are
    followed; a branch whose condition cannot be evaluated is kept.
    Splices are already joined, so a #define body is on its own line.
    With a list as `events`, the directives this compiler reaches are
    appended to it (see language_dependent_condition):
      ("if", line, directive, value)  an #if/#ifdef/#ifndef/#elif whose
                                      condition is evaluated (value None =
                                      unknown);
      ("define", line, directive, None)  a #define or #undef.
    With keep_includes=True, a reached "#include" line is kept in the
    output (see is_mixed); otherwise it is removed like every other
    preprocessor line."""
    kept = []
    # One frame per open #if: [parent_skipped, this_branch_skipped,
    # an_earlier_branch_was_definitely_taken]
    stack = []
    for pos, line in enumerate(text.split("\n")):
        stripped = line.lstrip()
        if stripped.startswith("#"):
            directive = stripped[1:].strip()
            parent = bool(stack) and (stack[-1][0] or stack[-1][1])
            if _IF.match(directive):
                val = eval_condition(directive, lang)
                if events is not None and not parent:
                    events.append(("if", pos, directive, val))
                stack.append([parent, val is False, val is True])
            elif _ELIF.match(directive) and stack:
                frame = stack[-1]
                if frame[2]:
                    frame[1] = True
                else:
                    val = eval_condition(directive, lang)
                    if events is not None and not frame[0]:
                        events.append(("if", pos, directive, val))
                    frame[1] = val is False
                    frame[2] = val is True
            elif _ELSE.match(directive) and stack:
                frame = stack[-1]
                frame[1] = frame[2]
                frame[2] = True
            elif _ENDIF.match(directive) and stack:
                stack.pop()
            elif events is not None and _DEFINE.match(directive) and not parent:
                events.append(("define", pos, directive, None))
            # A reached "#include" is kept only when the caller asks for it
            # (keep_includes=True, used by is_mixed): a header whose C and C++
            # branches differ only in their #include lines is then "mixed"
            # (second Copilot comment on a3f17db). It is NOT kept for the
            # other callers. has_code() must not count an #include as code:
            # the workflow passes no include paths, so Cppcheck finds no
            # system header and few project headers, and a header with only
            # an include guard, #includes and #defines analyses NO
            # configuration. Counting its #includes as code would give that
            # header a "not checked" warning on every PR that touches it. Nor
            # should the language guess look at #include lines.
            kept.append(line if keep_includes and not parent and re.match(r"include\b", directive) else "")
            continue
        skipping = bool(stack) and (stack[-1][0] or stack[-1][1])
        kept.append("" if skipping else line)
    return "\n".join(kept)


# Real C++ constructs (checked after splices, comments, literals,
# preprocessor lines and "#if 0" blocks are removed). Each one is invalid
# in C. "class" alone is not enough: C code may use it as an ordinary name,
# for example "u_int16 class, type;". Repetitions are bounded and the scope
# operator is anchored with \b, so no pattern backtracks badly on long words.
_CLASS_PREFIX = r"(?:(?:__attribute__\s*\(\([^;{]*?\)\)|__declspec\s*\([^)]*\)|[A-Za-z_]\w*)\s+){0,3}"
CPP_PATTERNS = [
    # class Name { / : / ;   (also "class EXPORT_MACRO Name {",
    # "class __attribute__((x)) Name {" and "class Name<int> {")
    re.compile(r"\bclass\s+" + _CLASS_PREFIX + r"[A-Za-z_]\w*\s*(?:<[^<>;{}]*>\s*)?(?:final\s*)?(?:\{|:(?!:)|;)"),
    # struct Name : Base {   (inheritance)
    re.compile(r"\bstruct\s+[A-Za-z_]\w*\s*:\s*(?:(?:public|private|protected|virtual)\s+){0,2}"
               r"[A-Za-z_][\w:]*\s*(?:<[^<>;{}]*>\s*)?[{,]"),
    # Constructor or destructor: "struct/class Name { ... Name(" or
    # "~Name(" (a struct cannot contain functions in C). Only a type
    # DEFINITION counts: "struct Name {" or "struct Name : Base {", with no
    # parentheses before the "{". Otherwise a C inline function with a
    # struct parameter ("int f(struct foo *p) { return foo(p); }") would
    # match. "\b" after the name stops the match from shortening the tag.
    # "Name (" followed by "*", "&" or "^" is a declarator, not a
    # constructor (Copilot review on abe6b5d, G3): a C function-pointer
    # member "struct Node { Node (*create)(void); };" (Node a typedef) made
    # C++ the primary language of a C header.
    re.compile(r"\b(?:struct|class)\s+([A-Za-z_]\w*)\b\s*(?::[^;{}()]*)?\{[^{}]{0,20000}?(?:~\s*)?\b\1\s*\((?!\s*[*&^])"),
    re.compile(r"\bnamespace\s+(?:[A-Za-z_]\w*\s*)?\{"),                  # namespace Name {
    re.compile(r"\btemplate\s*<"),                                       # template <
    re.compile(r"^\s*(?:public|private|protected)\s*:", re.MULTILINE),   # access specifiers
    re.compile(r"\b[A-Za-z_]\w*\s*::\s*~?[A-Za-z_]"),                    # scope operator
    re.compile(r"\bvirtual\s+[A-Za-z_~]"),                               # virtual member
    re.compile(r"\b(?:static|dynamic|reinterpret|const)_cast\s*<"),      # C++ casts
    re.compile(r"\busing\s+namespace\s+[A-Za-z_]"),                      # using namespace
    re.compile(r"\bnew\s+[A-Za-z_][\w:]*\s*(?:<[^<>;{}]*>\s*)?[(\[;]"),  # new T(...)
    # delete p;  ("\b" after "delete": C names such as "deletes" or
    # "delete_tag_view_handle" must not match)
    re.compile(r"\bdelete\b\s*(?:\[\s*\]\s*)?[A-Za-z_][\w.]*(?:->\w+)*\s*;"),
    re.compile(r"\boperator\s*(?:\(\s*\)|\[\s*\]|==|!=|<=|>=|<<=?|>>=?|\+\+|--|->|&&|\|\||"
               r"[-+*/%^&|~!=<>,]=?)\s*\("),                             # operator overloads
]
EXTERN_CPP = re.compile(r'\bextern\s+"C\+\+"')


def guess_language(path):
    # utf-8-sig drops a UTF-8 byte-order mark, which would otherwise hide a
    # "#" at the start of the first line.
    with open(path, encoding="utf-8-sig", errors="replace") as fh:
        raw = remove_splices(fh.read())
    # The guess reads the header as the C++ compiler sees it in this
    # workflow (__cplusplus = 201103, see drop_preprocessor), not with every
    # branch kept (third Copilot comment on a3f17db). A class inside
    # "#if __cplusplus >= 201402L" is in a branch that neither the C run nor
    # the C++11 run analyses; counting it would make C++ the primary
    # language of otherwise C-only code. For a header that is not mixed, the
    # C and C++ views are the same anyway, so this only drops code that no
    # run checks.
    # extern "C++" needs its string literal, so check it with literals kept.
    if EXTERN_CPP.search(drop_preprocessor(strip_code(raw, keep_strings=True), "c++")):
        return "c++"
    code = drop_preprocessor(strip_code(raw, keep_strings=False), "c++")
    return "c++" if any(p.search(code) for p in CPP_PATTERNS) else "c"


# The usual C++ linkage guard, which every C header may have:
#   #ifdef __cplusplus / extern "C" { / #endif ... #ifdef __cplusplus / } /
#   #endif
# Its lines are not part of the code that is compared (see _drop_guards).
# "c" is accepted too: some headers in the repository spell it that way.
# The opening "{" may be on the next line; the closing brace may be
# followed by ";" ("};"), which many headers use. A lone ";" is an empty
# declaration and is ignored too.
_EXTERN_C = re.compile(r'^extern\s+"[Cc]"\s*(\{)?$')
_CLOSE_BRACE = re.compile(r"^\}\s*;?$")
_LITERAL = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')


def _drop_guards(lines):
    """Remove the lines of extern "C" linkage guards from (position, text)
    pairs, and nothing else (Copilot review on abe6b5d, G4). Earlier EVERY
    brace-only line ("{", "}", "};") was removed, so a header whose only C/C++
    difference is a scope block under "#ifdef __cplusplus" ("{ ... }", which
    can change which variable a later "return *p" uses) looked the same in
    both languages and was not "mixed". Now braces are matched: a "{" is a
    guard brace only right after 'extern "C"' (same line or next line), and
    a brace-only "}" line is removed only if it closes a guard brace.
    Braces inside string and character literals are not counted."""
    out = []
    stack = []          # one entry per open brace: True = a guard brace
    pending = False     # 'extern "C"' seen, its "{" is on the next line
    for pos, text in lines:
        m = _EXTERN_C.match(text)
        if m:
            if m.group(1):
                stack.append(True)
            else:
                pending = True
            continue
        if pending and text == "{":
            stack.append(True)
            pending = False
            continue
        pending = False
        if _CLOSE_BRACE.match(text) and stack and stack[-1]:
            stack.pop()
            continue
        if text == ";":
            continue
        for ch in _LITERAL.sub('""', text):
            if ch == "{":
                stack.append(False)
            elif ch == "}" and stack:
                stack.pop()
        out.append((pos, text))
    return out


def _read_view(path, lang, keep_includes=False):
    """The code a compiler for `lang` sees ("c" or "c++"), as position/text
    pairs, without comments, preprocessor lines, branches that language does
    not compile, and extern "C" guard lines. With keep_includes=True, the
    #include lines this compiler reaches are kept (see is_mixed)."""
    with open(path, encoding="utf-8-sig", errors="replace") as fh:
        text = strip_code(remove_splices(fh.read()), keep_strings=True)
    lines = (l.strip() for l in drop_preprocessor(text, lang, keep_includes=keep_includes).split("\n"))
    return _drop_guards([(i, l) for i, l in enumerate(lines) if l])


def is_mixed(path):
    """True if a C compiler and a C++ compiler see different code in the
    header: then it has a C-only and/or a C++-only part, and checking it in
    one language drops the other part. Comparing the two views follows
    #if/#elif/#else chains (for example "#if X / #elif defined(__cplusplus)
    / #else"), nested conditions and both branches in one consistent way.
    Each line is compared together with its POSITION in the file: if the
    "#ifdef __cplusplus" branch and its "#else" branch contain the same text,
    the two views still differ (different lines are compiled). Otherwise a
    PR that changes only one copy would be checked in the wrong language and
    the changed copy would never be analysed.
    The #include lines each compiler reaches are compared too: a header with
    "#ifdef __cplusplus / #include "a.hpp" / #else / #include "a_c.h" /
    #endif" gives the two compilers different code, although it has no code
    line of its own."""
    return _read_view(path, "c", keep_includes=True) != _read_view(path, "c++", keep_includes=True)


def language_dependent_condition(path):
    """True if an #if/#elif that BOTH compilers reach depends on the
    language but cannot be evaluated here (first Copilot comment on
    6d05278). Examples:
      #if __cplusplus + 0          (arithmetic is not evaluated)
      #ifdef __cplusplus / #define IS_CPP 1 / #else / #define IS_CPP 0 /
      #endif ... #if IS_CPP        (a macro defined differently in C and C++)
      #define IS_CPP __cplusplus ... #if IS_CPP
    The code it controls is kept in both views, so the views look the same
    and is_mixed() says "not mixed", although a C compiler and a C++
    compiler may take different branches. The header would then be checked
    fully in one language only, and the other language's warnings (an
    "#error" reached, an unknownMacro, no configuration analysed) would be
    hidden. Such a header is treated as mixed: both languages fully checked.
    A language-dependent macro is __cplusplus, __STDC_VERSION__, a macro
    whose #define/#undef lines differ between the two views, or one whose definition uses
    another language-dependent macro. Only conditions reached in BOTH views
    count: one inside an "#ifndef __cplusplus" block is reached by the C
    compiler only, so the language is already decided there.
    Limitation: a macro defined differently in ANOTHER header is not seen."""
    with open(path, encoding="utf-8-sig", errors="replace") as fh:
        text = strip_code(remove_splices(fh.read()), keep_strings=True)
    events = {}
    for lang in ("c", "c++"):
        events[lang] = []
        drop_preprocessor(text, lang, events[lang])
    # Only definitions BEFORE a condition count (fourth Copilot comment on
    # a3f17db): a C header with "#ifndef NULL" followed by "#ifdef
    # __cplusplus / #define NULL 0 / #else / #define NULL ((void *)0)" is not
    # language-dependent at the "#ifndef NULL", because NULL is not defined
    # by this header yet. Counting the later definitions made such headers
    # "mixed", so C++-only findings could fail a valid C change.
    def lang_macros_before(limit):
        """The language-dependent macros as defined BEFORE line `limit`."""
        definitions = {"c": {}, "c++": {}}
        bodies = []
        for lang in ("c", "c++"):
            for kind, pos, directive, _val in events[lang]:
                if kind == "define" and pos < limit:
                    m = _DEFINE.match(directive)
                    definitions[lang].setdefault(m.group(2), []).append((m.group(1), m.group(3).strip()))
                    bodies.append((m.group(2), m.group(3)))
        macros = set(_LANG_BUILTINS)
        for name in set(definitions["c"]) | set(definitions["c++"]):
            if definitions["c"].get(name) != definitions["c++"].get(name):
                macros.add(name)
        grown = True
        while grown:
            grown = False
            for name, body in bodies:
                if name not in macros and macros & set(_WORD.findall(body)):
                    macros.add(name)
                    grown = True
        return macros

    # Speed: lang_macros_before() rebuilds the macro list from the start of
    # the file for ONE condition, so calling it for every unknown condition
    # is quadratic. Every include guard ("#ifndef X_H") is unknown: a header
    # with 3,000 "#ifndef X / #define X / #endif" blocks took 26 s instead of
    # 0.5 s, and a bigger one could reach the workflow's timeout. So the
    # CANDIDATES are computed once for the whole file: a macro can only be
    # language-dependent before some condition if one of its #define/#undef
    # lines is reached by one compiler only (or reached by both with a
    # different text), or if its definition uses such a macro. This is a
    # superset of lang_macros_before(pos) for every pos, so skipping a
    # condition that uses no candidate never changes the result; only the
    # remaining conditions get the exact (slow) check.
    define_lines = {lang: {pos: directive for kind, pos, directive, _val in events[lang] if kind == "define"}
                    for lang in ("c", "c++")}
    candidates = set(_LANG_BUILTINS)
    for lang, other in (("c", "c++"), ("c++", "c")):
        for pos, directive in define_lines[lang].items():
            if define_lines[other].get(pos) != directive:
                candidates.add(_DEFINE.match(directive).group(2))
    all_bodies = [(m.group(2), m.group(3)) for lang in ("c", "c++")
                  for m in (_DEFINE.match(d) for d in define_lines[lang].values())]
    grown = True
    while grown:
        grown = False
        for name, body in all_bodies:
            if name not in candidates and candidates & set(_WORD.findall(body)):
                candidates.add(name)
                grown = True

    conditions = {lang: {pos: (directive, val) for kind, pos, directive, val in events[lang] if kind == "if"}
                  for lang in ("c", "c++")}
    for pos in sorted(set(conditions["c"]) & set(conditions["c++"])):
        directive, val_c = conditions["c"][pos]
        val_cpp = conditions["c++"][pos][1]
        if val_c is not None and val_cpp is not None:
            continue
        words = set(_WORD.findall(directive))
        if not candidates & words:
            continue
        if lang_macros_before(pos) & words:
            return True
    return False


def has_code(path, lang):
    """True if a compiler for `lang` sees any code in the file (anything
    besides comments, preprocessor lines and extern "C" guard lines).
    Cppcheck 2.10 analyses no configuration of a file without code, which
    is not a problem.
    #include lines do NOT count as code (see drop_preprocessor): without
    include paths, a header with only #includes and #defines has nothing
    Cppcheck can analyse, so it must not get a "not checked" warning.
    Fail-safe: if the file cannot be read or examined for any reason, it is
    treated as having code, so the "not checked" warning is shown rather
    than suppressed (and the gate does not crash)."""
    try:
        return bool(_read_view(path, lang))
    except Exception:  # noqa: BLE001 - deliberately broad, see docstring
        return True


def language_of(path):
    """Cppcheck's language for a source file by extension (lib/path.cpp):
    ".c" is C, the other C/C++ extensions used here are C++."""
    return "c" if path.endswith(".c") else "c++"


def header_kind(path):
    return "mixed" if is_mixed(path) or language_dependent_condition(path) else guess_language(path)


# ---------------------------------------------------------------------------
# Changed lines of the PR (from "git diff -U0")
# ---------------------------------------------------------------------------

_HUNK = re.compile(r"^@@ -\S+ \+(\d+)(?:,(\d+))? @@")


def parse_diff(text):
    """Return "path|line" for every line the PR added or changed, from the
    output of "git diff -U0 -M --src-prefix=a/ --dst-prefix=b/ BASE HEAD".
    (Previously an awk script in the workflow; moved here so that the
    self-test covers it.)
      - The "+++ b/<path>" header of each file gives the path, so the gate
        can match a finding by file AND line.
      - "+++" is read ONLY in a file's header section (from "diff --git" to
        the first "@@"). Inside a hunk, an added line such as "++ count;"
        also starts with "+++" and must not be taken as a file name.
      - Git appends a TAB to the header path when the file name contains a
        space; it is stripped so the path matches. "/dev/null" (a deleted
        file) has no lines.
      - Each "@@ -a,b +start,count @@" hunk gives the changed lines; count
        is 1 when omitted and 0 for a pure deletion.
      - Pure deletion (count 0): the line before and the line after the
        deleted code are counted as changed. Deleting, for example, an
        initialisation or a NULL check makes a finding appear on the code
        around it, which the PR did not otherwise touch.
      - A pure rename ("-M", no hunks) has no changed lines."""
    out = []
    path = None
    in_header = False
    for line in text.split("\n"):
        if line.startswith("diff --git "):
            in_header, path = True, None
            continue
        if in_header and line.startswith("+++ "):
            path = None if line == "+++ /dev/null" else line[6:]
            if path is not None and path.endswith("\t"):
                path = path[:-1]
            continue
        if line.startswith("@@"):
            in_header = False
            m = _HUNK.match(line)
            if path and m:
                start = int(m.group(1))
                count = 1 if m.group(2) is None else int(m.group(2))
                out.extend(f"{path}|{start + i}" for i in range(count))
                if count == 0:
                    if start > 0:
                        out.append(f"{path}|{start}")
                    out.append(f"{path}|{start + 1}")
    return out


# ---------------------------------------------------------------------------
# Built-in regression tests (--self-test)
# ---------------------------------------------------------------------------
# Every case below comes from a review finding on this workflow. The
# workflow runs them whenever the Cppcheck setup changes, so a later edit
# that undoes an earlier fix fails CI instead of relying on a human reviewer
# to notice.

_T, _F, _U = True, False, None
_EVAL_CASES = [  # directive, value in the C view, value in the C++ view
    ("ifdef __cplusplus", _F, _T), ("ifndef __cplusplus", _T, _F),
    ("if defined(__cplusplus)", _F, _T), ("if !defined(__cplusplus)", _T, _F),
    ("if defined __cplusplus", _F, _T), ("if !defined __cplusplus", _T, _F),
    ("if __cplusplus", _F, _T), ("if !__cplusplus", _T, _F), ("if !!__cplusplus", _F, _T),
    ("if !__cplusplus == 1", _T, _F), ("if (!__cplusplus) == 1", _T, _F), ("if !(__cplusplus == 1)", _T, _T),
    ("if __cplusplus >= 201103L", _F, _T), ("if __cplusplus >= 201402L", _F, _F),
    ("if __cplusplus < 201103L", _T, _F), ("if __cplusplus == 199711L", _F, _F),
    ("if (defined(__cplusplus) && __cplusplus >= 201103L)", _F, _T),
    ("if defined(FOO) || defined(__cplusplus)", _U, _T), ("if defined(FOO) && defined(__cplusplus)", _F, _U),
    ("if !(defined(__cplusplus))", _T, _F), ("if FOO", _U, _U), ("if FOO > 2", _U, _U),
    ("if 0", _F, _F), ("if 1", _T, _T), ("if 0x10 == 16", _T, _T), ("if 010 == 8", _T, _T),
    ("if defined(__cplusplus) & 1", _U, _U), ("if __cplusplus >> 1", _U, _U), ("if -1", _U, _U),
    ("elif defined(__cplusplus)", _F, _T), ("if defined(A) == defined(__cplusplus)", _U, _U),
    ("if defined(__cplusplus) ? 1 : 0 && 0", _F, _T), ("if defined(__cplusplus) ? 1 : 0", _F, _T),
    ("if defined(__cplusplus) ? 0 : 1", _T, _F), ("if __cplusplus ? 1 : 0", _F, _T),
    ("if defined(__cplusplus) ? (__cplusplus >= 201103L ? 1 : 0) : 0", _F, _T),
    ("if defined(__cplusplus) ? __cplusplus >= 201103L ? 1 : 0 : 0", _F, _T),
    ("if defined(__cplusplus) ? 1 : defined(FOO) ? 1 : 0", _U, _T),
    ("if FOO ? 1 : 1", _U, _U), ("if FOO ? 1 : 0", _U, _U),
    ("if IS_CPP && 0", _U, _U),
    ("if (defined(__cplusplus) ? 1 : 0) && defined(BAR)", _F, _U),
    ("if defined(__cplusplus) ? 1", _U, _U), ("if FOO : 1", _U, _U),
    # Inputs that used to crash the gate: unknown, never an exception.
    # "!" * 1500 is under the length limit but deeper than Python's
    # recursion limit, so it exercises the RecursionError guard itself.
    ("if VERSION == 09", _U, _U), ("if " + "!" * 5000 + "__cplusplus", _U, _U),
    # Since the "unexpanded macro" rule, "VERSION == 09" is unknown before
    # the octal literal is parsed, so the octal guard needs a case without
    # any macro name.
    ("if 09", _U, _U), ("if 09 == 9", _U, _U),
    ("if " + "!" * 1500 + "__cplusplus", _U, _U),
    ("if " + "(" * 3000 + "1" + ")" * 3000, _U, _U),
]

_KIND_CASES = [  # header text, expected --header-kind
    ('/* class : MSG_CLASS_CONTROL */\ntypedef struct { unsigned short class, type; } m;\n'
     '#define DECL(class, x) \\\n  class *class##_Create(x)\nint private;\n', "c"),
    ('#ifdef __cplusplus\nextern "C" {\n#endif\nint api(void);\n#ifdef __cplusplus\n}\n#endif\n', "c"),
    ('#ifdef __cplusplus\nextern "C" {\n#endif\nint api(void);\n#ifdef __cplusplus\n};\n#endif\n', "c"),
    ('#ifdef __cplusplus\nextern "c" {\n#endif\nint api(void);\n#ifdef __cplusplus\n}\n#endif\n', "c"),
    ('#ifdef __cplusplus\n#define EXTERN_C extern "C"\n#else\n#define EXTERN_C\n#endif\nEXTERN_C int api(void);\n', "c"),
    ('static inline int get(struct foo *p) { return foo(p); }\n', "c"),
    ('extern int deletes;\nvoid delete_tag_view_handle(void);\n', "c"),
    ('﻿#define M(a) a::b\nint x;\n', "c"),
    ('#if 0\nclass Foo { };\n#endif\nint y;\n', "c"),
    ('#ifndef X_H\n#define X_H\n#define MAX 10\n#endif\n', "c"),
    ('namespace ns {\nclass Foo : public Bar {\npublic:\n  int x;\n};\n}\n', "c++"),
    ('struct A {\n  A();\n  ~A();\n};\n', "c++"),
    ('template <typename T> T m(T a) { return a; }\n', "c++"),
    ('extern "C++" { int g(); }\n', "c++"),
    ('#if 0\nThis isn\'t compiled\n#endif\nclass Foo { };\n', "c++"),
    ('#if __cplusplus >= 201402L\nclass New {};\n#else\nint old_api;\n#endif\n', "c"),
    ('int c_api(void);\n#ifdef __cplusplus\nclass W { public: int f(); };\n#endif\n', "mixed"),
    ('#ifndef __cplusplus\ntypedef int bool;\n#endif\nint api(void);\n', "mixed"),
    ('#if !defined __cplusplus\ntypedef int bool;\n#endif\nint f(void);\n', "mixed"),
    ('#if OTHER_MODE\nint a;\n#elif defined(__cplusplus)\nclass C { public: int f(); };\n#else\nint b;\n#endif\n', "mixed"),
    ('#if (defined(__cplusplus) && __cplusplus >= 201103L)\nclass C {};\n#else\nint c_only;\n#endif\n', "mixed"),
    ('#if defined(FOO) || defined(__cplusplus)\nclass C {};\n#else\nint c_only;\n#endif\n', "mixed"),
    ('#ifdef __cplusplus\nint f(void){int *p=0;return *p;}\n#else\nint f(void){int *p=0;return *p;}\n#endif\n', "mixed"),
    ('#if !__cplusplus == 1\nint c_only(void);\n#else\nclass C { public: int f(); };\n#endif\n', "mixed"),
    ('#if defined(__cplusplus) ? 1 : 0 && 0\nclass C {};\n#else\nint c_only(void);\n#endif\n', "mixed"),
    ('#if VERSION == 09\nint a;\n#endif\n', "c"),
    # Language-dependent conditions that cannot be evaluated (first Copilot
    # comment on 6d05278): mixed, so both languages are fully checked.
    ('#if __cplusplus + 0\nclass W { public: int f(); };\n#else\nint g(void);\n#endif\n', "mixed"),
    ('#if defined(__cplusplus) && !defined(__STDC_VERSION__)\n'
     'class W { public: int f(); };\n#else\nint g(void);\n#endif\n', "mixed"),
    ('#ifdef __cplusplus\n#define IS_CPP 1\n#else\n#define IS_CPP 0\n#endif\n'
     '#if IS_CPP\nclass W {};\n#else\nint g(void);\n#endif\n', "mixed"),
    ('#define IS_CPP __cplusplus\n#if IS_CPP\nclass W {};\n#else\nint g(void);\n#endif\n', "mixed"),
    ('#define IS_CPP __cplusplus || 0\n#if IS_CPP && 0\nint g(void);\n#endif\n', "mixed"),
    ('#ifdef __cplusplus\n#define HAS_CPP\n#endif\n#ifdef HAS_CPP\nclass W {};\n#endif\nint g(void);\n', "mixed"),
    # ... but not: a condition reached by one compiler only, an unknown
    # condition that is not about the language, a macro defined the same
    # way in both languages.
    ('#ifndef __cplusplus\n#ifndef bool\n#define bool int\n#endif\n#endif\nbool ok(void);\n', "c"),
    # A condition on a language-dependent macro, reached by the C compiler
    # only (inside "#ifndef __cplusplus"): the language is already decided
    # there, so it does not make the header mixed. (Since definitions AFTER
    # a condition no longer count, the "bool" case above no longer tests
    # this rule on its own.)
    ('#ifdef __cplusplus\n#define X 1\n#else\n#define X 0\n#endif\n'
     '#ifndef __cplusplus\n#if X\n#define Y 1\n#endif\n#endif\nint b;\n', "c"),
    # Definitions after the condition do not count (fourth Copilot comment
    # on a3f17db): a C header that defines NULL differently for C and C++.
    ('#ifndef NULL\n#ifdef __cplusplus\n#define NULL 0\n#else\n#define NULL ((void *)0)\n#endif\n#endif\n'
     'int api(void);\n', "c"),
    # Different #include lines for C and C++ (second Copilot comment on
    # a3f17db): mixed.
    ('#ifdef __cplusplus\n#include "a.hpp"\n#else\n#include "a_c.h"\n#endif\n', "mixed"),
    # __STDC_VERSION__ is language-dependent (fifth Copilot comment on
    # a3f17db): Cppcheck defines it for C, the workflow's shim clears it
    # for C++.
    ('#if __STDC_VERSION__ >= 199901L\nint c99_api(void);\n#endif\nint b;\n', "mixed"),
    # Copilot review on abe6b5d. G3: a C function-pointer member is not a
    # constructor. G4: a scope block only in C++ makes the header mixed;
    # the extern "C" guard (also with "{" on the next line, and "};") still
    # does not.
    ('typedef struct Node Node;\nstruct Node { Node (*create)(void); };\n', "c"),
    ('int f(int *a, int *b) {\n  int *p = a;\n#ifdef __cplusplus\n  {\n#endif\n  int *p = b;\n'
     '#ifdef __cplusplus\n  }\n#endif\n  return *p;\n}\n', "mixed"),
    ('#ifdef __cplusplus\nextern "C"\n{\n#endif\nint api(void);\nstruct s { int a; };\n'
     '#ifdef __cplusplus\n};\n#endif\n', "c"),
    ('#if FOO + 0\nint a;\n#endif\nint b;\n', "c"),
    ('#ifdef __cplusplus\n#define A 1\n#else\n#define A 1\n#endif\n#if A\nint x;\n#endif\n', "c"),
]

# Macro definitions that name a header (Copilot Lite review on a2c56a4):
# source text, header basename, expected set of macro names.
_MACRO_CASES = [
    ('#define FT_X_H <freetype/x.h>\n', "x.h", {"FT_X_H"}),
    ('/*\n#define FAKE_X_H <x.h>\n*/\n', "x.h", set()),
    ('#define REAL_X_H /* comment */ <x.h>\n', "x.h", {"REAL_X_H"}),
    ('#define SPLICE_X_H \\\n  "sub/x.h"\n', "x.h", {"SPLICE_X_H"}),
    ('#if 0\n#define OFF_X_H <x.h>\n#endif\n', "x.h", set()),
    ('#define OTHER_H <xx.h>\n#define FN_H(a) <x.h>\n', "x.h", set()),
    ('const char *s = R"xy(\n#define FAKE_H <x.h>\n)xy";\n#define REAL_H <x.h>\n', "x.h", {"REAL_H"}),
]

_INCLUDE_CASES = [  # source text, header basename, expected result
    ('/*\n#include "x.h"\n#include <dir/y.h>\n*/\n', "x.h", False),
    ('/* #include "x.h" */\n#include "x.h"\n', "x.h", True),
    ('#include /* comment */ "x.h"\n', "x.h", True),
    ('const char *s = "#include \\"x.h\\"";\n', "x.h", False),
    # Copilot review on abe6b5d: comments around the directive (G2),
    # "#if 0" blocks (G7; an unknown condition still counts), and a macro
    # that names the header (G1, passed as `macros`).
    ('/* API */ #include "x.h"\n', "x.h", True),
    ('#if 0\n#include "x.h"\n#endif\n', "x.h", False),
    ('#if FEATURE\n#include "x.h"\n#endif\n', "x.h", True),
    ('#include FT_X_H\n', "x.h", ("FT_X_H",), True),
    ('#include FT_X_HH\n', "x.h", ("FT_X_H",), False),
    # C++11 raw strings (Copilot Balanced review on 4a2ab88): a "/*" inside
    # one does not hide a later include; an include inside one does not
    # count; an inline-assembly constraint "R"(x) is not a raw string.
    ('const char *j = R"({"path":"/*"})";\n#include "x.h"\n', "x.h", True),
    ('const char *s = R"(\n#include "x.h"\n)";\n', "x.h", False),
    ('const char *s = u8R"d(\n#include "x.h"\n)d";\n', "x.h", False),
    ('asm("mov %0, %1" : "=r"(a) : "R"(b));\n#include "x.h"\n', "x.h", True),
]

_DIFF_CASES = [  # git diff -U0 text, expected set of "path|line"
    ("diff --git a/src/a.c b/src/a.c\n--- a/src/a.c\n+++ b/src/a.c\n@@ -10,0 +11,2 @@ x\n+a\n+b\n", {"src/a.c|11", "src/a.c|12"}),
    ("diff --git a/s p.c b/s p.c\n--- a/s p.c\t\n+++ b/s p.c\t\n@@ -1,0 +2 @@ a\n+++ count;\n@@ -3,0 +5 @@\n+c\n",
     {"s p.c|2", "s p.c|5"}),
    ("diff --git a/a.c b/a.c\n--- a/a.c\n+++ b/a.c\n@@ -10 +9,0 @@\n-x\n", {"a.c|9", "a.c|10"}),
    ("diff --git a/old.c b/new.c\nsimilarity index 100%\nrename from old.c\nrename to new.c\n", set()),
    ("diff --git a/gone.c b/gone.c\ndeleted file mode 100644\n--- a/gone.c\n+++ /dev/null\n@@ -1,2 +0,0 @@\n-a\n-b\n", set()),
    ("diff --git a/n.c b/n.c\nnew file mode 100644\n--- /dev/null\n+++ b/n.c\n@@ -0,0 +1,2 @@\n+a\n+b\n", {"n.c|1", "n.c|2"}),
]


def _xml(errors):
    body = "".join(
        f'<error id="{i}" severity="{s}" msg="{m}" verbose="v">'
        + "".join(f'<location file="{f}" line="{l}" column="1"/>' for f, l in locs) + "</error>"
        for i, s, m, locs in errors)
    return f'<?xml version="1.0"?><results version="2"><errors>{body}</errors></results>\n'


_NP = ("nullPointer", "error", "Null pointer dereference: p")
_GATE_CASES = [  # (name, {xml name: content}, changed lines, configs, files, expected exit, must contain, must not contain)
    ("finding on a changed line fails", {"r.xml": _xml([(*_NP, [("src/a.c", 4)])])}, ["src/a.c|4"], None, {},
     1, ["::error file=src/a.c,line=4::"], []),
    ("finding on an unchanged line passes", {"r.xml": _xml([(*_NP, [("src/a.c", 4)])])}, ["src/a.c|7"], None, {},
     0, ["No findings"], ["::error"]),
    ("related location on a changed line fails",
     {"r.xml": _xml([("identicalInnerCondition", "warning", "inner", [("src/a.c", 45), ("src/a.c", 42)])])},
     ["src/a.c|42"], None, {}, 1, ["::error file=src/a.c,line=42::", "reported at line 45"], []),
    ("information severity never fails", {"r.xml": _xml([("ConfigurationNotChecked", "information",
     "Skipping configuration 'X' since the value of 'X' is unknown.", [("src/a.c", 4)])])}, ["src/a.c|4"], None, {},
     0, ["[ConfigurationNotChecked]"], ["::error"]),
    ("header path is normalised", {"r.xml": _xml([(*_NP, [("src/../inc/x.h", 4)])])}, ["inc/x.h|4"], None, {},
     1, ["::error file=inc/x.h,line=4::"], []),
    ("secondary language included from that language: findings gated, warnings hidden",
     {"h.c++.secondary-gate.xml": _xml([("syntaxError", "error", "syntax error", [("inc/h.h", 1)]),
                                        (*_NP, [("inc/h.h", 3)])])},
     ["inc/h.h|3"], None, {}, 1, ["::error file=inc/h.h,line=3::"], ["could not fully analyse"]),
    ("secondary language not included: finding is a warning, not a failure",
     {"h.c++.secondary.xml": _xml([("syntaxError", "error", "syntax error", [("inc/h.h", 1)]),
                                   (*_NP, [("inc/h.h", 3)])])},
     ["inc/h.h|3"], None, {}, 0,
     ["::warning file=inc/h.h,line=3::Found only when this header is checked as C++, and no C++ file",
      "No failing findings on lines changed by this PR (1 found only", "1 warning-only finding(s)"],
     ["::error", "could not fully analyse", "No findings on lines"]),
    ("same finding in the primary run and a report-only secondary run fails once",
     {"h.c.xml": _xml([(*_NP, [("inc/h.h", 3)])]), "h.c++.secondary.xml": _xml([(*_NP, [("inc/h.h", 3)])])},
     ["inc/h.h|3"], None, {}, 1, ["::error file=inc/h.h,line=3::"], ["Found only when"]),
    ("duplicate findings sharing a related line both reported",
     {"r.xml": _xml([("identicalInnerCondition", "warning", "inner", [("src/a.c", 45), ("src/a.c", 42)]),
                     ("identicalInnerCondition", "warning", "inner", [("src/a.c", 48), ("src/a.c", 42)])])},
     ["src/a.c|42"], None, {}, 1, ["reported at line 45", "reported at line 48"], []),
    ("unreadable results fail", {"r.xml": '<results version="2"><errors><error id="x"'}, [], None, {},
     1, ["Cannot read Cppcheck results"], []),
    ("bad line attribute does not crash", {"r.xml": _xml([(*_NP, [("src/a.c", "abc")])])}, [], None, {},
     0, ["No findings"], []),
    ("mixed header: empty C run warned, #define-only header not",
     {"r.xml": _xml([])}, [], "c\t0\tm.h\nc++\t1\tm.h\nc\t0\td.h\n",
     {"m.h": "int c_api(void);\n#ifdef __cplusplus\nclass W {};\n#endif\n", "d.h": "#define A 1\n"},
     0, ["file=m.h::Cppcheck analysed no #ifdef configuration of this file when checked as C"], ["file=d.h::"]),
    ("mixed header: a C warning does not hide an empty C++ run",
     {"r.xml": _xml([("unknownMacro", "error", "unknown macro", [("m.h", 1)])])}, [],
     "c\t1\tm.h\nc++\t0\tm.h\n", {"m.h": "int c_api(void);\n#ifdef __cplusplus\nclass W {};\n#endif\n"},
     0, ["when checked as C++"], []),
    ("#include-only header without configurations not warned", {"r.xml": _xml([])}, [], "c\t0\tu.h\n",
     {"u.h": '#ifndef U_H\n#define U_H\n#include <stdint.h>\n#include "types.h"\n#define MAX 10\n#endif\n'},
     0, ["No findings"], ["file=u.h::"]),
    ("#error file without configurations warned", {"r.xml": _xml([])}, [], "-\t0\te.c\n",
     {"e.c": "#if X\n#error no\n#endif\nint e;\n"}, 0, ["file=e.c::Cppcheck analysed no #ifdef configuration"], []),
    # Runs that did not complete (third Copilot comment on 6d05278): the
    # result and the summary say FAILED, also when the other results are
    # clean, and also when there is no results file at all.
    ("a failed run fails the result even with clean results", {"r.xml": _xml([])}, [], None, {},
     1, ["1 Cppcheck run(s) did not complete", "Result: **FAILED**", "| C++: timeout |"], ["No findings"],
     "-\tok\tsrc/a.c\nc++\ttimeout\tinc/h.h\n"),
    ("no results file at all: summary still written, FAILED", {}, [], None, {},
     1, ["did not complete", "Result: **FAILED**", "src/a.c (by extension: failed)"], ["No findings"],
     "-\tfailed\tsrc/a.c\n"),
]


def self_test():
    import contextlib
    import io
    import tempfile
    failures = []
    for directive, exp_c, exp_cpp in _EVAL_CASES:
        try:
            got = (eval_condition(directive, "c"), eval_condition(directive, "c++"))
        except Exception as exc:  # noqa: BLE001 - a crash is a failure
            got = f"crash {type(exc).__name__}"
        if got != (exp_c, exp_cpp):
            failures.append(f"eval {directive[:60]!r}: got {got}, expected {(exp_c, exp_cpp)}")
    with tempfile.TemporaryDirectory() as tmp:
        for n, (text, expected) in enumerate(_KIND_CASES):
            path = os.path.join(tmp, f"k{n}.h")
            with open(path, "w", encoding="utf-8", newline="\n") as fh:
                fh.write(text)
            try:
                got = header_kind(path)
            except Exception as exc:  # noqa: BLE001 - a crash is a failure
                got = f"crash {type(exc).__name__}"
            if got != expected:
                failures.append(f"header-kind case {n} ({text.splitlines()[0][:40]!r}...): got {got}, expected {expected}")
    for n, case in enumerate(_INCLUDE_CASES):
        text, name, expected = case[0], case[1], case[-1]
        got = source_includes_header(text, name, case[2] if len(case) == 4 else ())
        if got != expected:
            failures.append(f"include case {n}: got {got}, expected {expected}")
    # J1/J2: a file with a UTF-8 byte-order mark is read without it, and
    # every "git grep" exit code other than 0/1 (also a negative one from a
    # signal) counts as a failure.
    with tempfile.TemporaryDirectory() as tmp:
        bom = os.path.join(tmp, "bom.cpp")
        with open(bom, "w", encoding="utf-8-sig", newline="\n") as fh:
            fh.write('#include "x.h"\n#define BOM_H <x.h>\n')
        text = _read_source(bom)
        if not (source_includes_header(text, "x.h") and include_macros(text, "x.h") == {"BOM_H"}):
            failures.append("BOM file: include or define on line 1 not seen")
    got = [_git_grep_failed(c) for c in (0, 1, 2, 128, -9, -15)]
    if got != [False, False, True, True, True, True]:
        failures.append(f"git grep exit codes 0/1/2/128/-9/-15: got {got}")
    for n, (text, name, expected) in enumerate(_MACRO_CASES):
        got = include_macros(text, name)
        if got != expected:
            failures.append(f"macro case {n}: got {sorted(got)}, expected {sorted(expected)}")
    for n, (text, expected) in enumerate(_DIFF_CASES):
        got = set(parse_diff(text))
        if got != expected:
            failures.append(f"diff case {n}: got {sorted(got)}, expected {sorted(expected)}")
    for case in _GATE_CASES:
        name, xmls, changed, configs, files, exp_status, must, must_not = case[:8]
        runs = case[8] if len(case) > 8 else None
        with tempfile.TemporaryDirectory() as ws:
            for rel, content in files.items():
                with open(os.path.join(ws, rel), "w", encoding="utf-8", newline="\n") as fh:
                    fh.write(content)
            xml_paths = []
            for xml_name, content in xmls.items():
                xml_paths.append(os.path.join(ws, xml_name))
                with open(xml_paths[-1], "w", encoding="utf-8") as fh:
                    fh.write(content)
            changed_file = os.path.join(ws, "changed.txt")
            with open(changed_file, "w", encoding="utf-8", newline="\n") as fh:
                fh.write("".join(c + "\n" for c in changed))
            args = []
            if configs is not None:
                args = ["--configs", os.path.join(ws, "configs.txt")]
                with open(args[1], "w", encoding="utf-8", newline="\n") as fh:
                    fh.write(configs)
            if runs is not None:
                args += ["--runs", os.path.join(ws, "runs.txt")]
                with open(args[-1], "w", encoding="utf-8", newline="\n") as fh:
                    fh.write(runs)
            # The summary table is checked too: it is appended to the output.
            summary = os.path.join(ws, "summary.md")
            args += ["--summary", summary]
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                try:
                    status = main(args + [changed_file, ws] + xml_paths)
                except Exception as exc:  # noqa: BLE001 - a crash is a failure
                    status = f"crash {type(exc).__name__}: {exc}"
            text = out.getvalue()
            if os.path.exists(summary):
                with open(summary, encoding="utf-8") as fh:
                    text += fh.read()
            problems = []
            if status != exp_status:
                problems.append(f"exit {status}, expected {exp_status}")
            problems += [f"missing {s!r}" for s in must if s not in text]
            problems += [f"unexpected {s!r}" for s in must_not if s in text]
            if problems:
                failures.append(f"gate case '{name}': " + "; ".join(problems))
    total = (len(_EVAL_CASES) + len(_KIND_CASES) + len(_INCLUDE_CASES) + len(_MACRO_CASES)
             + len(_DIFF_CASES) + len(_GATE_CASES) + 2)
    for failure in failures:
        print(f"  FAILED: {failure}")
    print(f"Self-test: {total - len(failures)} of {total} cases passed "
          f"({len(_EVAL_CASES)} conditions, {len(_KIND_CASES)} header kinds, {len(_DIFF_CASES)} diffs, "
          f"{len(_INCLUDE_CASES)} include matches, {len(_MACRO_CASES)} include macros, 2 file/exit-code checks, "
          f"{len(_GATE_CASES)} gate decisions).")
    return 1 if failures else 0


def _run_cli(argv):
    if len(argv) == 2 and argv[0] == "--header-kind":
        print(header_kind(argv[1]))
        return 0
    if len(argv) == 3 and argv[0] == "--has-includer":
        print("true" if has_includer(argv[1], argv[2]) else "false")
        return 0
    if len(argv) == 2 and argv[0] == "--changed-lines":
        with open(argv[1], encoding="utf-8", errors="surrogateescape") as fh:
            for line in parse_diff(fh.read()):
                print(line)
        return 0
    if argv == ["--self-test"]:
        return self_test()
    return main(argv)


if __name__ == "__main__":
    try:
        sys.exit(_run_cli(sys.argv[1:]))
    except Exception as exc:  # noqa: BLE001 - see below
        # An internal error must never look like a clean scan, and must say
        # what failed. The traceback goes to stderr for the log. In the gate
        # mode an "::error" annotation is printed (stdout); in the other modes
        # stdout is captured by the workflow, so the message goes to stderr
        # and the workflow reports the non-zero exit itself.
        import traceback
        traceback.print_exc()
        message = f"cppcheck_gate.py failed: {type(exc).__name__}: {exc}"
        mode = sys.argv[1] if len(sys.argv) > 1 and sys.argv[1].startswith("--") else "gate"
        if mode in ("--header-kind", "--changed-lines", "--self-test"):
            print(message, file=sys.stderr)
        else:
            print()
            annotate("error", "", 0, message)
        sys.exit(1)
