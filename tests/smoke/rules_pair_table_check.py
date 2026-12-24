"""Item 257 (0.7.2): the new-game pair rules-on and history-q48-off of the same-save check is defined with no rules
table (RULES_ON_PARTS in smoke_run.py lists the parts that a new game with changing rules on and no Seasons/rules.tsv
changes). With a table, changing rules on applies the 2001/02 rows of the table at the new game (club moves, new
competitions, names, the .lng fit), so the pair differs in most parts by design. A set run with RECOMP_RULES_TABLE in
its environment (the build's own seasons/) therefore failed in about 118 parts.

The check: rules-on of a new game always runs with no table (RECOMP_RULES_TABLE set to NO_TABLE, a path that does
not exist, which the game reads as no table: season_rules_init and season_data_path; compare_runs fails the run when
its log does not say "rules table: none"), and history-q48-off keeps the environment of the set. So the pair stays
the comparison it was made for, and with a table set the pair also shows that the base game (changing rules off)
with the table equals the base game with none. A loaded save is not changed.

Run: python3 -I tests/smoke/rules_pair_table_check.py (ctest same_save_rules_pair_table)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import smoke_run  # noqa: E402


def main():
    failed = 0

    def expect(label, ok):
        nonlocal failed
        print(f"{'ok  ' if ok else 'FAIL'}  {label}")
        failed += not ok

    new = dict(smoke_run.q48_runs(smoke_run.new_game_runs(smoke_run.SAME_SAVE_RUNS), True))
    expect("new game: rules-on runs with no rules table",
           new["rules-on"].get("_env", {}).get("RECOMP_RULES_TABLE") == smoke_run.NO_TABLE)
    expect("new game: rules-on is compared with history-q48-off", new["rules-on"].get("_against") == "history-q48-off")
    expect("new game: history-q48-off keeps the table of the set",
           "RECOMP_RULES_TABLE" not in new["history-q48-off"].get("_env", {}))
    expect("new game: rules-on-q48 keeps the table of the set",
           "RECOMP_RULES_TABLE" not in new["rules-on-q48"].get("_env", {}))
    expect("NO_TABLE names no folder that exists", not os.path.exists(os.path.dirname(smoke_run.NO_TABLE)))
    loaded = dict(smoke_run.q48_runs(smoke_run.SAME_SAVE_RUNS, False))
    expect("loaded save: rules-on keeps the table of the set",
           "RECOMP_RULES_TABLE" not in loaded["rules-on"].get("_env", {}))
    # A data set with a format file (--custom-db, formats.tsv) needs the rules table of the build: the game refuses the
    # file with a box when it has none. rules-on-q48 then runs with that table, and so does its reference. rules-on is defined with no table, so it is not played.
    with_table = dict(smoke_run.q48_runs(smoke_run.new_game_runs(smoke_run.SAME_SAVE_RUNS), True, "/b/seasons/rules.tsv"))
    expect("format file: rules-on is not played, with the reason", "format file" in with_table["rules-on"].get("_na", ""))
    expect("no format file: rules-on is played", "_na" not in new["rules-on"])
    expect("format file: no other run is left out",
           [n for n, o in with_table.items() if o.get("_na")] == ["rules-on"])
    expect("format file: rules-on-q48 runs with the table of the build",
           with_table["rules-on-q48"]["_env"].get("RECOMP_RULES_TABLE") == "/b/seasons/rules.tsv")
    expect("format file: history-q48-off keeps the table of the set",
           "RECOMP_RULES_TABLE" not in with_table["history-q48-off"].get("_env", {}))
    smoke_run.REF_BUILD = "/ref/cm0102_recomp"
    try:
        ref = dict(smoke_run.q48_runs(smoke_run.new_game_runs(smoke_run.SAME_SAVE_RUNS), True, "/b/seasons/rules.tsv"))
    finally:
        smoke_run.REF_BUILD = None
    expect("format file: the reference of rules-on-q48 runs with the same table",
           ref["rules-on-q48-ref"]["_env"].get("RECOMP_RULES_TABLE") == "/b/seasons/rules.tsv")
    # format_table: only a --custom-db folder with a formats.tsv, and only when the build has the table.
    import tempfile
    with tempfile.TemporaryDirectory(prefix="cm0102-format-table-") as work:
        folder, build = os.path.join(work, "set"), os.path.join(work, "build")
        os.makedirs(folder)
        os.makedirs(os.path.join(build, "seasons"))
        program = os.path.join(build, "cm0102_recomp")
        smoke_run.CUSTOM_DB = None
        expect("format_table: no custom data set, no table", smoke_run.format_table(program) is None)
        smoke_run.CUSTOM_DB = folder
        expect("format_table: a folder with no format file, no table", smoke_run.format_table(program) is None)
        open(os.path.join(folder, "Formats.tsv"), "w").close()
        try:
            smoke_run.format_table(program)
            expect("format_table: a format file and a build with no table stops", False)
        except SystemExit:
            expect("format_table: a format file and a build with no table stops", True)
        open(os.path.join(build, "seasons", "rules.tsv"), "w").close()
        expect("format_table: a format file gives the table of the build",
               smoke_run.format_table(program) == os.path.join(build, "seasons", "rules.tsv"))
        # with_table: a season data set gives every run the table and the format mark (season-code-off no mark),
        # a base data set keeps its runs, a run that sets a table keeps it.
        table = os.path.join(build, "seasons", "rules.tsv")
        runs = [("normal", {}), ("season-code-off", {}), ("x", {"_env": {"RECOMP_RULES_TABLE": "mine"}})]
        smoke_run.expected_season = lambda folder: (2025, 0)
        got = dict(smoke_run.with_table(runs, table))
        expect("with_table: a season data set gives every run the table",
               got["normal"]["_env"]["RECOMP_RULES_TABLE"] == table and got["season-code-off"]["_env"]["RECOMP_RULES_TABLE"] == table)
        expect("with_table: every run but season-code-off must read the format file",
               got["normal"].get("_format") and not got["season-code-off"].get("_format"))
        expect("with_table: a run that sets a table keeps it", got["x"]["_env"]["RECOMP_RULES_TABLE"] == "mine")
        smoke_run.expected_season = lambda folder: (2001, 0)
        expect("with_table: a base data set keeps its runs", smoke_run.with_table(runs, table) == runs)
        expect("with_table: no table keeps the runs", smoke_run.with_table(runs, None) == runs)
        smoke_run.CUSTOM_DB = None
    print("FAIL" if failed else "PASS")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
