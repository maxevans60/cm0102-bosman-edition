#!/usr/bin/env python3
"""fanout_run.py on a rented Linux server (speed track E). It is fanout_run.py with the limits of one Mac lifted and
the paths of the Mac replaced; nothing else changes, so the checks, the legs and the report are those of fanout_run.py.

    python3 tests/seasons/fanout_server.py <program> <game folder> --checkpoints <folder> --keep <folder> [fanout_run.py options]
        [--server-games N] [--databases <folder>] [--min-free-gb 20]

--server-games N   the most games at once (fanout_run.py allows 3 on the lead's Mac). Default: the number of CPU cores.
                   One game uses one core and about 240 MB, so a 32 core server with 64 GB takes 32.
--databases        the folder of the season databases (October 2016 and so on). Default: <program>/../../databases.
--min-free-gb      a game starts only while this much disk is free (default 20; a leg's user folder is 300 MB).

The gate of fanout_run.py (HOLD file of the Mac, 15 games, load 24, 100 GB disk) is replaced by: free disk, 1.5 GB of
free memory, and one game start every 3 seconds. The number of games at once is --server-games (the pool of fanout_run.py). The script stops with the same exit code
as fanout_run.py. tests/seasons/fanout_run.py must be in the same folder.
"""
import os
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


def take(argv, name, default=None):
    """The value of --name in argv, and argv without the option."""
    if name in argv:
        i = argv.index(name)
        return argv[i + 1], argv[:i] + argv[i + 2:]
    return default, argv


def mem_available_gb():
    try:
        with open("/proc/meminfo") as f:
            for line in f:
                if line.startswith("MemAvailable:"):
                    return int(line.split()[1]) / 1e6
    except OSError:
        pass
    return 1e9


def main(argv):
    games, argv = take(argv, "--server-games", str(os.cpu_count() or 1))
    databases, argv = take(argv, "--databases", None)
    min_free, argv = take(argv, "--min-free-gb", "20")
    import fanout_run as fr
    import rules_report_check as rrc
    if databases is None and len(argv) > 1:
        databases = os.path.join(os.path.dirname(os.path.abspath(argv[1])), "..", "..", "databases")
    if databases:
        rrc.DATABASES = os.path.abspath(databases)
    fr.MAX_GAMES = int(games)

    lock = threading.Lock()

    def gate(keep):
        """The pool of fanout_run.py already holds --games legs at once. The gate checks disk and memory, and starts
        one game every 3 seconds so that the memory of the games before it shows in MemAvailable."""
        while True:
            with lock:
                if fr.free_gb(keep) < float(min_free):
                    raise SystemExit("fanout_server.py: under %s GB of free disk" % min_free)
                if mem_available_gb() > 1.5:
                    time.sleep(3)
                    return
            time.sleep(10)

    fr.gate = gate
    if "--games" not in argv:
        argv = argv + ["--games", str(fr.MAX_GAMES)]
    return fr.main(argv)


if __name__ == "__main__":
    sys.exit(main(sys.argv))
