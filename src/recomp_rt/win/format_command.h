/* The command line of the format check (Bosman Editor slice G4): format_command.c, docs/format-file.md. */
#ifndef RECOMP_FORMAT_COMMAND_H
#define RECOMP_FORMAT_COMMAND_H

/* argv[0] is the first argument after --game <folder>. For --check-formats: runs the check and returns the exit code
 * (0, 1 or 2). */
int format_command(int argc, char **argv, const char *game_dir);

/* The program stops before format_command (no game folder): for a format command, writes the error report with text
 * and returns 2; for any other argument -1. */
int format_command_refuse(int argc, char **argv, const char *text);

/* The click scripts of the test season (RECOMP_SCRIPT), for the test that compares them with the smoke tools. */
extern const char *const format_play_steps_all;
extern const char *const format_play_steps_england;

#endif
