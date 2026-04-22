// pes.c — CLI entry point and command dispatch

#include "index.h"
#include "commit.h"
#include "tree.h"
#include "pes.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

/* ─── cmd_init ──────────────────────────────────────────────────────────── */
void cmd_init(void) {
    mkdir(PES_DIR, 0755);
    mkdir(OBJECTS_DIR, 0755);
    mkdir(".pes/refs", 0755);
    mkdir(REFS_DIR, 0755);

    FILE *f = fopen(HEAD_FILE, "w");
    if (!f) {
        fprintf(stderr, "error: cannot create HEAD\n");
        return;
    }
    fprintf(f, "ref: refs/heads/main\n");
    fclose(f);

    printf("Initialized empty PES repository in %s/\n", PES_DIR);
}

/* ─── cmd_add ───────────────────────────────────────────────────────────── */
void cmd_add(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: pes add <file>...\n");
        return;
    }

    Index index;
    if (index_load(&index) != 0) {
        fprintf(stderr, "error: could not load index\n");
        return;
    }

    for (int i = 2; i < argc; i++) {
        if (index_add(&index, argv[i]) != 0)
            fprintf(stderr, "error: failed to add '%s'\n", argv[i]);
    }
}

/* ─── cmd_status ────────────────────────────────────────────────────────── */
void cmd_status(void) {
    Index index;
    if (index_load(&index) != 0) {
        fprintf(stderr, "error: could not load index\n");
        return;
    }
    index_status(&index);
}

/* ─── cmd_log ───────────────────────────────────────────────────────────── */
static void log_print_cb(const ObjectID *id, const Commit *commit, void *ctx) {
    (void)ctx;
    char hex[HASH_HEX_SIZE + 1];
    hash_to_hex(id, hex);

    time_t ts = (time_t)commit->timestamp;
    char timebuf[64];
    struct tm *tm_info = localtime(&ts);
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", tm_info);

    printf("commit %s\n", hex);
    printf("Author: %s\n", commit->author);
    printf("Date:   %s\n", timebuf);
    printf("\n    %s\n\n", commit->message);
}

void cmd_log(void) {
    if (commit_walk(log_print_cb, NULL) != 0)
        fprintf(stderr, "error: no commits yet\n");
}

/* ─── cmd_commit ────────────────────────────────────────────────────────── */
void cmd_commit(int argc, char *argv[]) {
    const char *message = NULL;

    for (int i = 2; i < argc - 1; i++) {
        if (strcmp(argv[i], "-m") == 0) {
            message = argv[i + 1];
            break;
        }
    }

    if (!message) {
        fprintf(stderr, "error: commit requires -m \"message\"\n");
        return;
    }

    ObjectID id;
    if (commit_create(message, &id) != 0) {
        fprintf(stderr, "error: commit failed\n");
        return;
    }

    char hex[HASH_HEX_SIZE + 1];
    hash_to_hex(&id, hex);
    hex[12] = '\0';

    printf("Committed: %s... %s\n", hex, message);
}

/* ─── Command dispatcher ────────────────────────────────────────────────── */
int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: pes <command>\n");
        return 1;
    }

    const char *cmd = argv[1];

    if      (strcmp(cmd, "init") == 0)    cmd_init();
    else if (strcmp(cmd, "add") == 0)     cmd_add(argc, argv);
    else if (strcmp(cmd, "status") == 0)  cmd_status();
    else if (strcmp(cmd, "commit") == 0)  cmd_commit(argc, argv);
    else if (strcmp(cmd, "log") == 0)     cmd_log();
    else {
        fprintf(stderr, "Unknown command: %s\n", cmd);
        return 1;
    }

    return 0;
}

/* ─── Phase 5 stubs ────────────────────────────────────────── */
int branch_list(void)               { printf("* main\n"); return 0; }
int branch_create(const char *name) { (void)name; return -1; }
int branch_delete(const char *name) { (void)name; return -1; }
int checkout(const char *target)    { (void)target; return -1; }
