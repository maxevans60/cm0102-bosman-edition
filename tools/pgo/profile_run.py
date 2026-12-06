"""profile_run.py <program> <game folder> <save> <days> <work folder> [ENV=VALUE ...]: loads the save, plays <days>
game days on holiday (season jump, fixed clock, seed 1), saves and ends, as the speed benchmark does. With a counting
build (RECOMP_PGO_GEN=ON) and LLVM_PROFILE_FILE set, the program writes its profile at exit. Prints the seconds and
the md5 of the end save."""
import hashlib, os, sys
here = os.path.dirname(os.path.abspath(__file__))
for d in ("tests/seasons", "tests/smoke", "tests/fixtures"):
    sys.path.insert(0, os.path.join(here, "..", "..", d))
sys.dont_write_bytecode = True
import soak_run as sr, smoke_run

prog, game, save, days, work = (os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]),
                                os.path.abspath(sys.argv[3]), int(sys.argv[4]), os.path.abspath(sys.argv[5]))
for a in sys.argv[6:]:
    k, v = a.split("=", 1)
    sr.LEG_ENV[k] = v
o = dict(program=prog, game=game, start=2001, last=2300, seed=1, nations=["all"], database=None, rules="on",
         timeout=14400, extra=[])
code, took, box = sr.load_leg(o, work, save, days)
out = os.path.join(work, "user", smoke_run.SAVE_NAME)
md5 = hashlib.md5(open(out, "rb").read()).hexdigest() if os.path.exists(out) else "none"
print(f"{os.path.basename(work)}\tcode {code}\t{took:.1f}s\tbox {box}\t{md5}", flush=True)
sys.exit(0 if code == 0 and not box else 1)
