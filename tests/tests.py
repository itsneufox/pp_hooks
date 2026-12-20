"""Run with pp_kit_tests."""


def tests(run):
    run("hooks", "hooks")
    # -d3 also sets -O0, so -O1 has to come after it
    for flags in ("-O0", "-d0"), ("-O0", "-d3"), ("-O1", "-d0"), ("-d3", "-O1"):
        run(f"function hooks {' '.join(flags)}", "functions", flags=flags)
    # crashdetect crashes the server with any -O2 script
    run("function hooks -O2", "functions", flags=("-O2", "-d0"), plugins=("PawnPlus",))
    # pp_va spreads need a bigger stack
    run("function hooks with pp_va", "functions", flags=("-S16384",), defines={"WITH_PP_VA": 1})
